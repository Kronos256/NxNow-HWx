# Hardware H.264 decode on the RK3566 — NxNow plan

Plan for adding RK3566 hardware H.264 decode (Hantro VPU, V4L2 Request API,
drm_prime) to the NxNow Linux/KNULLI port on branch `rk3566-hwdec`. Analysis
only: the code changes are listed, not made. Reference implementation and
measurements live in the LunaONE fork (`app/knulli/player.cpp`,
`docs/HWDEC.md`).

---

## 1. How NxNow decodes and renders today

**Decode (software by default on Linux).** `FFmpegVideoDecoder` wraps one
`AVCodecContext`:

- `FFmpegVideoDecoder::setup` (`app/src/stream/ffmpeg/FFmpegVideoDecoder.cpp:70`)
  picks the codec with `avcodec_find_decoder` (`:159`, `:165`), sets
  `m_uses_hardware_frames` from the `VIDEO_DECODER_*` flags (`:74-76`), configures
  low-latency/slice threads (`:196-211`), then selects a `hwType`
  (`:216-228`) and, when it is not `AV_HWDEVICE_TYPE_NONE`, creates the device
  context with `av_hwdevice_ctx_create` and attaches it
  (`:231-241`).
- `FFmpegVideoDecoder::submit_decode_unit` (`:324`) copies an access unit into
  `m_packet`, then `decode()` (`:426`) calls `avcodec_send_packet` and drains
  `avcodec_receive_frame` through `get_frame()` (`:453`).
- On the current Linux path `hwType == AV_HWDEVICE_TYPE_NONE` (`:227`), so
  frames stay software `YUV420P`. `uses_hardware_frames()` returns
  `m_uses_hardware_frames` (`FFmpegVideoDecoder.hpp:23`).
- Decoded frames are handed to the shared `AVFrameHolder`
  (`AVFrameHolder.hpp:99`, `AVFrameHolder.cpp:33`), which deep-copies each frame
  with `av_frame_clone` into a small presentation queue.

**Render (OpenGL ES upload).** The UI thread pulls the newest frame and draws
it:

- `StreamView::draw` (`app/src/StreamView.cpp:257`) calls
  `AVFrameHolder::instance().get(...)` (`:573`) and forwards to
  `WebRtcSession::draw` (`app/src/webrtc/media.cpp:240`).
- `WebRtcSession::draw` calls `renderer_->drawLatest(...)`
  (`media.cpp:246`); the renderer is chosen in the `WebRtcSession` constructor
  (`app/src/webrtc/session.cpp:111-119`) — on non-Switch2/non-Deko3D builds that
  is `GLVideoRenderer` (`:118`).
- `GLVideoRenderer::drawLatest` (`app/src/stream/OpenGL/GLVideoRenderer.cpp:598`)
  initialises per pixel format in `initialize()` (`:368`, NV12 at `:401`,
  P010 at `:410`), creates plane textures in `bindTexture()` (`:477`), and
  uploads the planes with `glTexSubImage2D` each new generation
  (`:687-701`). Colour is a YCbCr→RGB matrix with offset
  (`getFrameColorspace` `:788`, `isFrameFullRange` `:804`,
  `gl_color_matrix` `:256`).

**Where the platform hardware paths hook in.** The design already has three
hardware examples; the Linux path should mirror the simplest one:

- **Android / MediaCodec** — `MediaCodecDecoder` + `VideoSurface`
  (`app/src/stream/android/MediaCodecVideo.cpp`). The renderer's pictures are
  `GL_TEXTURE_EXTERNAL_OES` textures bound to an `AHardwareBuffer` through
  `eglCreateImageKHR` + `glEGLImageTargetTexture2DOES`
  (`MediaCodecVideo.cpp:360-396`). `FFmpegVideoDecoder::setup` short-circuits
  into it (`FFmpegVideoDecoder.cpp:77-92`), and drawing bypasses
  `AVFrameHolder` via `WebRtcSession::draw_android_video`
  (`media.cpp:261`) called from `StreamView::draw` (`StreamView.cpp:566-572`).
- **iOS / VideoToolbox** — `nxnow::ios::PictureTextures`
  (`app/src/platform/ios_video_textures.cpp`) wraps each `CVPixelBuffer` into
  two GL textures; `GLVideoRenderer` has an iOS-only zero-copy branch
  (`GLVideoRenderer.cpp:552-563`, `:670-686`) and `last_frame_source()`
  (`FFmpegVideoDecoder.hpp:28-31`). Frames fall back to the HW→SW transfer in
  `get_frame` (`FFmpegVideoDecoder.cpp:486-524`).
- **Switch / NVDEC** — `NXNOW_ENABLE_NVDEC`, `AV_PIX_FMT_NVTEGRA`, Deko3D
  zero-copy; a crash marker guards the path (`session.cpp:49-74`,
  `:177-190`).

Codec selection: `nxnow::video::ResolveVideoCodec`
(`app/src/stream/video_codec_choice.hpp:70-78`) walks AV1→H265→H264 using a
`DecodesInHardware` callback. `nxnow::mobile::DecodesInHardware`
(`app/src/platform/mobile_platform.cpp:360`) returns, for `NXNOW_LINUX`,
**false** for every codec (`:378-381`, "Software-first on the handheld"). It is
only consulted on iOS today (`session.cpp:136-142`, `StreamView.cpp:84-90`).

---

## 2. The RK3566 target

- **Hantro VPU**, mainline `hantro_vpu` (`CONFIG_VIDEO_HANTRO_ROCKCHIP`),
  H.264 up to 1080p. Stateless decoder behind the **V4L2 Request API** and the
  media controller (`/dev/media0`), output `V4L2_PIX_FMT_H264_SLICE`, capture
  linear `V4L2_PIX_FMT_NV12`. `docs/RK3566-LINUX.md:11-12` records
  `/dev/video0` (`rockchip,rk3568-vpu-dec`), S264 only.
- **H.264 only.** The Hantro here does not decode HEVC/AV1 in hardware; keep
  those on the software decoder. 10-bit and >1080p are not guaranteed on this
  VPU (`HWDEC.md:30-34`).
- **drm_prime.** The patched FFmpeg advertises `AV_PIX_FMT_DRM_PRIME`; decoded
  frames stay in the VPU's buffers and are described by `AVDRMFrameDescriptor`
  (`HWDEC.md:21-26`). Zero-copy imports the dma-buf into EGL for the GPU.

---

## 3. Recommended approach

Drive the FFmpeg **`v4l2request` hwaccel** from `FFmpegVideoDecoder`, keep its
`AV_PIX_FMT_DRM_PRIME` frames, and import the dma-buf into `GLVideoRenderer` as
an **EGL external texture**.

1. In `FFmpegVideoDecoder::setup`, for `NXNOW_LINUX` + H.264 and when
   `VIDEO_DECODER_FORCE_SOFTWARE` is clear:
   - `av_hwdevice_find_type_by_name("v4l2request")`; if
     `AV_HWDEVICE_TYPE_NONE`, log and fall back to software.
   - `av_hwdevice_ctx_create(&hw_device_ctx, type, nullptr, nullptr, 0)`, then
     `m_decoder_context->hw_device_ctx = av_buffer_ref(hw_device_ctx)` (same
     shape as the generic block at `:231-241`).
   - Set `thread_count = 1`, `thread_type = 0`, `extra_hw_frames = 4` (the
     stateless decoder keeps its own CAPTURE queue; frame threads add latency).
   - Keep `m_uses_hardware_frames = true`.
   - As in the reference `Decoder::OpenHardware` (`player.cpp:593-648`), only
     try when a `/dev/media*` node exists; a missing media controller means no
     stateless decoder.
2. In `get_frame`, do **not** run the HW→SW `av_hwframe_transfer_data` branch
   (`:463-469`, `:514-524`) for Linux. Keep the `AV_PIX_FMT_DRM_PRIME` frame by
   reference — the same shape as the Android/Deko3D branch at `:487-489`
   (`resultFrame = decodeFrame;`). `AVFrameHolder`'s `av_frame_clone`
   (`AVFrameHolder.cpp:33`) refcounts the frame, so the dma-buf stays alive while
   queued.
3. In `GLVideoRenderer`, add a `AV_PIX_FMT_DRM_PRIME` path that, on the render
   thread:
   - reads the `AVDRMFrameDescriptor` from `frame->data[0]`
     (`#include <libavutil/hwcontext_drm.h>`), requires
     `layer.format == DRM_FORMAT_NV12` and `nb_planes >= 2`;
   - creates the image with `eglCreateImageKHR(display, EGL_NO_CONTEXT,
     EGL_LINUX_DMA_BUF_EXT, ...)` using the plane FDs/offsets/pitches, the
     `EGL_DMA_BUF_PLANE0/1_MODIFIER_LO/HI_EXT` pair when
     `EGL_EXT_image_dma_buf_import_modifiers` is advertised, and the colour
     hints `EGL_YUV_COLOR_SPACE_HINT_EXT = EGL_ITU_REC601_EXT` and
     `EGL_SAMPLE_RANGE_HINT_EXT = EGL_YUV_NARROW_RANGE_EXT`
     (`player.cpp:180-195`, `:278-301`);
   - attaches it to a `GL_TEXTURE_EXTERNAL_OES` texture with
     `glEGLImageTargetTexture2DOES`, then destroys the `EGLImageKHR` (the GL
     texture holds its own reference; the buffer is kept by the `AVFrame`), and
   - renders with the external-OES fragment shader (reuse
     `MediaCodecVideo.cpp:161-186`) and a source rectangle that crops the
     **coded** size to the **visible** size.

**Why not a direct V4L2 Request decoder.** `FFmpegVideoDecoder`, the frame
holder, and the renderer are already structured around `AVFrame`; the patched
FFmpeg does the stateless control submission and hands back DRM PRIME frames.
Keeping the decoder inside FFmpeg means one fallback policy and no new
media-controller plumbing. A hand-written V4L2 decoder is the fallback design
only if a usable patched FFmpeg cannot be produced (see §6).

**Build dependency.** The Linux dependency build currently enables software
H.264/HEVC only: `scripts/linux/build-deps.sh:175-185` configures FFmpeg 8.0.4
with `--disable-everything --enable-decoder=h264,hevc --enable-parser=h264,hevc`
and no hwaccel. The `v4l2request` hwaccel and `AV_HWDEVICE_TYPE_V4L2REQUEST` do
**not** exist upstream in 8.0.4. The build must use an FFmpeg carrying the
ROCKNIX 13-patch series (their FFmpeg 9 line) and enable
`--enable-hwaccel=h264_v4l2request` (with `libdrm` and `libudev` present, since
configure silently drops the hwaccel when they are missing — `HWDEC.md:28`).

---

## 4. Exact integration points and minimal changes

| # | File / function | Change |
|---|---|---|
| 1 | `app/src/stream/ffmpeg/FFmpegVideoDecoder.cpp` `setup` (`:70`) | Add an `#elif defined(NXNOW_LINUX)` branch to the `hwType` selection (`:216-228`) that returns `AV_HWDEVICE_TYPE_V4L2REQUEST` only for H.264 with hardware preferred and a `/dev/media*` node present. Set `extra_hw_frames = 4`. |
| 2 | `FFmpegVideoDecoder.cpp` `get_frame` (`:453`) | Extend the "keep native frames" condition (`:463`, `:487`) to `NXNOW_LINUX` so DRM PRIME frames are not transferred to system memory. |
| 3 | `FFmpegVideoDecoder.hpp` (`:64-67`) | Optional flag/name (`m_drm_prime`) and a `uses_v4l2request()`/`last_frame_source()` extension mirroring the iOS fields. |
| 4 | `app/src/stream/OpenGL/GLVideoRenderer.hpp` | Add the external-OES state (GLuint external texture, `EGLImageKHR` handle, coded/visible size, a "dma-buf ready" flag) beside the iOS `m_shared_pictures` block (`:87-91`). |
| 5 | `GLVideoRenderer.cpp` `initialize` (`:368`) | Add an `AV_PIX_FMT_DRM_PRIME` case that compiles the external-OES fragment shader; query EGL extensions once. |
| 6 | `GLVideoRenderer.cpp` `checkAndUpdateScale` / `drawLatest` (`:517`, `:598`) | For DRM PRIME, create/bind the external texture (no `glTexSubImage2D`), set the crop uniform from coded vs visible size, then draw. Reuse the iOS "shared pictures" control flow (`sharedPictures()` `GLVideoRenderer.hpp:45-52`) as the template. |
| 7 | `app/src/platform/mobile_platform.cpp` `DecodesInHardware` (`:360`) | Return `true` for `H264` under `NXNOW_LINUX` (`:378-381`) once the hardware path is wired, and have codec resolution run on Linux too. |
| 8 | `app/src/webrtc/session.cpp` | Extend the iOS-only `ResolveVideoCodec` block (`:136-142`) to `NXNOW_LINUX`; add a `#elif defined(NXNOW_LINUX)` branch to `video_backend_name_` (`:156-190`), e.g. `V4L2Request-DRMPRIME/GL-zero-copy` vs `FFmpeg-SW-3T/GL-upload(auto-fallback)`; extend the `expectedFormat` log (`:300-302`). |
| 9 | `scripts/linux/build-deps.sh` (`:166-191`) | Build the patched FFmpeg and add `--enable-hwaccel=h264_v4l2request`; make configure tolerate/require `libdrm`+`libudev`; verify `CONFIG_V4L2_REQUEST`, `CONFIG_H264_V4L2REQUEST_HWACCEL`, h264 decoder+parser in `config.h` (fail loudly otherwise), as `HWDEC.md:28` does. |
| 10 | (new) `cmake/linux.cmake` (planned) | Compile `USE_GL_RENDERER` (as `mobile.cmake:141`) and, if needed, link `libEGL`/`libGLESv2` for the import entry points. |

No change is needed to `AVFrameHolder` for liveness if the external texture is
recreated per frame; the queue clone already keeps the buffer alive.

**Renderer shader / colour.** The external sampler does the YUV→RGB conversion
in the driver; the renderer cannot apply `gl_color_matrix` to it. Pass the
BT.601/narrow-range hints at import so the picture matches the upload path
(`HWDEC.md:46-48`: mean error 7.23 → 0.01 with the hints).

---

## 5. Fallback policy, keyframes, logging

**Fallback (software on failure).** Adopt the reference policy
(`player.cpp:671-699`, `:892-942`):

- Hardware is only attempted when a media node exists and
  `av_hwdevice_find_type_by_name("v4l2request")` resolves.
- A failure **before the first decoded picture** is fatal for the hardware
  path: reopen the software decoder immediately.
- After pictures have flowed, tolerate up to three failures, then reopen
  software for the rest of the session.
- Detect FFmpeg's silent software retry: if the hwaccel was requested but a
  received frame is not `AV_PIX_FMT_DRM_PRIME` (`player.cpp:917-922`), mark
  software and reopen at the next key frame so pictures never stop.
- A failed dma-buf import on the render thread disables zero-copy permanently
  and lets the decoder fall back to a CPU copy (keep the HW→SW transfer branch
  as that fallback).

NxNow already has the scaffolding: `WebRtcSession::setup_video_decoder` and the
`decoder_fallback_used_`/force-software retry (`session.cpp:143-154`, `:193-215`),
and `fall_back_to_h264` (`:217-230`).

**Keyframes.** Mid-stream decoder swaps must wait for an IDR. Reuse
`nxnow::webrtc::ClassifyH264AccessUnit` / `Picture::Idr`
(`app/src/webrtc/h264_access_unit.hpp:83-119`) and the existing keyframe
request path (`session.cpp:465-471`, `request_keyframe` `media.cpp:376`,
`DecodeRecoveryState::take_keyframe_request`
`app/src/webrtc/decode_recovery_state.hpp:106`). libpeer already prefixes every
access unit with a start code and caches SPS/PPS, so the stateless decoder gets
parameter sets with each IDR.

**Logging.** Route FFmpeg's own output through the existing callback
`ffmpegLog` (`FFmpegVideoDecoder.cpp:55`, currently disabled at `:126`) at
`AV_LOG_INFO`, capped like `player.cpp:402-424`. This captures FFmpeg's
`Using V4L2 media driver <driver>` line — the proof the VPU, not a software
retry, is behind the decoder. Keep the `VIDEO backend=...` line
(`session.cpp:292-302`) as the session summary and extend its
`expectedFormat` to `DRM_PRIME` on Linux.

---

## 6. Risks

1. **FFmpeg version/build flags.** FFmpeg 8.0.4 (pinned in
   `build-deps.sh:166-168`) has no `v4l2request`; upstream FFmpeg 9 still does
   not. A patched FFmpeg (ROCKNIX series) is required. `--disable-everything`
   also disables hwaccels: `--enable-hwaccel=h264_v4l2request` must be added,
   and `libdrm`/`libudev` must be found or configure drops the hwaccel without
   error. If no usable patch can be maintained, the fallback is a hand-written
   V4L2 Request decoder outside FFmpeg.
2. **EGL modifier support.** `EGL_EXT_image_dma_buf_import_modifiers` may be
   missing on the device's Mesa/Mali stack. On this chip the capture buffer is
   linear (`DRM_FORMAT_MOD_LINEAR`), so the modifier is 0 and import without the
   modifier attributes should work; it must be checked at runtime and treated as
   a zero-copy-disabling failure, not a crash.
3. **Coded vs visible size.** The VPU pads 1080p to 1088 lines and the coded
   buffer can be larger than the picture. The external texture covers the coded
   size, so the draw must crop to the codec's visible size (`player.cpp:764-769`,
   `:1660-1662`). A mismatch shows green/rolling bars or a stretched image.
4. **Colour.** The external sampler does not convert like the
   `gl_color_matrix` path by default; without `EGL_ITU_REC601_EXT` +
   `EGL_YUV_NARROW_RANGE_EXT` the picture is visibly shifted (`HWDEC.md:46-48`).
   10-bit/odd sizes or a different `color_range` from the host would need
   further handling.
5. **Texture / buffer lifetime.** The Hantro recycles capture buffers, so
   caching an `EGLImageKHR` across frames can sample a refilled buffer. Create
   and destroy the image per frame, hold the `AVFrame` reference until the
   texture is no longer sampled, and only import on the UI/render thread that
   owns the GL context (`StreamView::draw`). Teardown order matters: release
   renderer mappings before `decoder_->cleanup()` frees the hw frame pool, as the
   Deko3D path already does (`session.cpp:543-550`).
6. **`DecodesInHardware` returns false on Linux** (`mobile_platform.cpp:378-381`).
   Codec resolution is iOS-only today, so this is not yet hit, but it must be
   corrected and the Linux branch enabled before H.264 is allowed to negotiate
   the hardware path.

---

## 7. Step-by-step checklist (once the Linux build runs)

1. **Confirm the kernel/runtime.** `dmesg | grep -i -E 'hantro|vpu'`,
   `ls -l /dev/media* /dev/video*`, `v4l2-ctl --list-devices`,
   `v4l2-ctl -d /dev/videoN --list-formats-out` (expect `H264_SLICE`) and
   `--list-formats` (expect NV12). Record the node.
2. **Build the patched FFmpeg** in `scripts/linux/build-deps.sh` with
   `--enable-hwaccel=h264_v4l2request`; assert
   `CONFIG_V4L2_REQUEST`, `CONFIG_H264_V4L2REQUEST_HWACCEL`, h264 decoder+parser
   in `config.h`/`config_components.h`; link `libdrm`/`libudev`.
3. **Decoder probe.** In `FFmpegVideoDecoder::setup`, add the Linux
   `hwType = AV_HWDEVICE_TYPE_V4L2REQUEST` branch (media-node check,
   `extra_hw_frames = 4`, `thread_count = 1`). Verify `av_hwdevice_ctx_create`
   succeeds and log it.
4. **Keep native frames.** Extend `get_frame` so DRM PRIME frames are kept by
   reference (no `av_hwframe_transfer_data`); log the first frame's
   `format`/`width`/`height`.
5. **Renderer import.** Add the `AV_PIX_FMT_DRM_PRIME` case to
   `GLVideoRenderer`: EGL dma-buf import, external-OES texture, colour hints,
   per-frame image recreation, coded→visible crop. Reuse the Android
   external-OES shader.
6. **Wire selection and logging.** Make `DecodesInHardware(H264)` true on Linux,
   resolve the codec on Linux, and add the `video_backend_name_` Linux branch.
7. **Fallback.** Implement the first-frame-fatal / three-strike /
   non-DRM-PRIME-detected policy; keep the HW→SW transfer as the zero-copy
   fallback; wait for the next IDR when reopening software.
8. **Validate colours** against the software path (a colour test like
   `build/colortest.c` in LunaONE); compare a captured frame.
9. **Validate performance and stability.** Confirm `backend=v4l2request` with
   growing `decoded`, `zero_copy=1`, and the decode thread near idle at
   720p60/1080p60; force software (`force_software`) and confirm the app still
   streams. Watch for `hwdec_fallback`/`hwaccel_init_failed` and buffer-lifetime
   artifacts under rapid scene changes.
