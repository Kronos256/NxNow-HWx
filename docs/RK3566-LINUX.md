# NxNow on RK3566 / KNULLI — port notes

Living document for adapting NxNow to the RK3566 handheld build (KNULLI /
ROCKNIX), with hardware H.264 decode planned after the app runs in software.
Work happens on the fork `Kronos256/NxNow-HWx`, branch `rk3566-hwdec`.

## Target

- Device: POWKIDDY RGB10MAX3 class, **ROCKNIX** (KNULLI compatible), Rockchip
  RK3566, aarch64, Mali-G52, kernel 7.3.5, Wayland.
- Video: Hantro VPU `/dev/video0` (`rockchip,rk3568-vpu-dec`), V4L2 Request API,
  S264 only (no HEVC in hardware — same limitation as the LunaONE build).
- Runtime on the device: SDL2 2.32.10 and **SDL3 3.4.10**, EGL / GLESv2
  (Mesa), GBM, DRM, FFmpeg 9 shared libs (avcodec 63), libcurl.

## Decisions

1. **UI/windowing path: the existing mobile path.** NxNow already builds for
   iOS and Android with Borealis on **SDL3 + OpenGL ES** (`cmake/mobile.cmake`,
   `NXNOW_MOBILE`, `USE_GL_RENDERER`). That is the closest thing to a Linux
   desktop/handheld target and reuses the most code. A new `PLATFORM_LINUX`
   target mirrors `mobile.cmake` instead of porting the Deko3D/libnx path.
2. **Software decode first.** Get the app building, running and streaming with
   FFmpeg's software H.264 decoder, then add the RK3566 hardware path
   (FFmpeg `v4l2request` hwaccel + drm_prime, or a direct V4L2 Request decoder
   — decided later; see the LunaONE work).
3. **Branding and paths.** Port directory `/storage/roms/ports/NxNow-HWx`
   with `NxNow-HWx.sh`; private data under `/storage/roms/ports/NxNow-HWx/data`
   (analogous to `Luna-HWx`). Upstream data names are kept where possible.
4. **SDL3: link the device's library.** The target ships `libSDL3.so.0.4.10`.
   Building SDL3's Wayland/KMSDRM backends for aarch64 needs target Wayland dev
   libraries we do not have here, so we link against the device's `libSDL3.so`
   with the vendored SDL3 headers. The vendored SDL3 is 3.4.20 (same 3.4
   series). Risk: a 3.4.20 symbol missing from 3.4.10 at link time; if that
   happens, build the vendored SDL3 for aarch64 instead.

## Repository layout (what this port adds)

- `scripts/linux/build-deps.sh` — builds NxNow's C libraries for Linux aarch64
  from the vendored sources (`third_party/mobile`, `extern/libpeer/third_party`),
  adapted from `scripts/mobile/build-deps-android.sh`. Static libraries:
  mbedtls, cJSON, libsrtp2, usrsctp, opus, jansson, curl, FFmpeg 8.0.4.
- `cmake/linux.cmake` — the Linux target, modeled on `cmake/mobile.cmake`
  (planned; see status).
- `PLATFORM_LINUX` option in `CMakeLists.txt`.

Build products and the dependency prefix live outside the repository, under
`R:\Opencode\NxNowHWx\build\linux` on the workstation.

## Dependencies

- Cross compiler: `aarch64-linux-gnu-gcc/g++` (Ubuntu 24.04, GCC 13.3),
  the same toolchain used by the LunaONE build.
- mbedtls's code generators need Python `jsonschema` and `jinja2` in the build
  environment (installed with `apt` on the build host).
- SDL3: vendored 3.4.20 headers + the device's `libSDL3.so.0.4.10` copied into
  the dependency prefix so CMake can link.

## Build and run

1. **Dependencies (once).** In WSL, run the dep build; it installs the static
   libraries into the prefix:

   ```sh
   scripts/linux/build-deps.sh /path/to/work /path/to/prefix
   ```

   Then copy SDL3 in: the vendored 3.4.20 headers and the device's
   `libSDL3.so.0.4.10` (see `prepare_sdl3.sh` used on the build host).

   For the RK3566 hardware decoder, also build and install the patched FFmpeg:

   ```sh
   scripts/linux/build-ffmpeg-v4l2.sh
   scripts/linux/install-ffmpeg-v4l2.sh
   ```

   It replaces the software-only FFmpeg with FFmpeg 9.0 + ROCKNIX's V4L2
   Request patch (`h264_v4l2request`) and installs the libdrm/libudev it needs.

2. **The app.**

   ```sh
   NXNOW_LINUX_DEPS=/path/to/prefix scripts/linux/build.sh
   ```

   `build.sh` passes `scripts/linux/toolchain.cmake`, `-DPLATFORM_LINUX=ON` and
   the dependency prefix; the build lands in `build/linux/build/`.

3. **Deploy layout** on the SD card:

   ```
   /storage/roms/ports/NxNow-HWx.sh          the launcher
   /storage/roms/ports/NxNow-HWx/NxNow       the binary
   /storage/roms/ports/NxNow-HWx/resources/  fonts, i18n, certs, images
   /storage/roms/ports/NxNow-HWx/data/       account, settings, logs (first run)
   ```

   The launcher (`scripts/linux/NxNow-HWx.sh`) sets `NXNOW_DATA_DIR`, applies
   the system controller mapping like the LunaONE launcher, and defaults the
   Wayland/SDL environment.

### On-device testing

```sh
NXNOW_DEVICE=root@192.168.1.177 scripts/linux/stage_device.sh  # deploy binary, resources, launcher
NXNOW_DEVICE=root@192.168.1.177 scripts/linux/test_device.sh   # headless run, fetch the log
```

## Status

The Linux build compiles and runs on the Powkiddy RGB10MAX3: Borealis comes up on
SDL3 and OpenGL ES 3.2 (Mali-G52), the DualSense is found, the bundled
resources load, and the library/sign-in screen renders.

![NxNow on the RK3566](images/nxnow-rk3566.png)

**QR sign-in works**: the app writes its device id, requests a device code over
HTTPS, shows the QR and the user code, and polls for approval. Completing it
needs a GeForce NOW account.

![QR sign-in on the RK3566](images/nxnow-qr.png)

Not done yet: streaming (needs an account) and the hardware H.264 decoder. See
[HW-DECODE-PLAN.md](HW-DECODE-PLAN.md).

## Parity notes (mobile behaviour kept on Linux)

- **Data layout.** The app enters `NXNOW_DATA_DIR` (default
  `/storage/roms/ports/NxNow-HWx/data`) and keeps the phones' relative
  `sdmc:/switch/NXNow/...` layout, because parts of the upstream code hardcode
  those paths. Borealis resources are compiled as `../resources/` and
  `BundledFile` uses `SDL_GetBasePath()`, so both still resolve from the data
  folder.
- **CA bundle.** The mobile build injects Mozilla's list as
  `resources/certs/cacert.pem`; `cmake/linux.cmake` copies
  `third_party/mobile/cacert-*.pem` there and `stage_device.sh` deploys it.
  Without it `ConfigureHttpTls` refuses every request (sign-in included).

## Hardware H.264 and zero-copy

- `scripts/linux/build-ffmpeg-v4l2.sh` builds FFmpeg 9.0 with ROCKNIX's V4L2
  Request patch (`h264_v4l2request`, `--enable-v4l2-request`) plus swresample
  and the H.264/HEVC/AV1 software fallbacks; `install-ffmpeg-v4l2.sh` swaps it
  into the dependency prefix.
- `FFmpegVideoDecoder` selects `AV_HWDEVICE_TYPE_V4L2REQUEST` for H.264 when a
  `/dev/media*` node exists (one thread, four extra frames).
- **Zero-copy**: the decoder keeps the Hantro's DRM PRIME frames and
  `GLVideoRenderer` imports the NV12 dma-buf into an EGL external texture
  (plane fd/offset/pitch + modifiers, BT.601/narrow-range hints) and draws it
  with an external-OES shader. No pixel is copied on the CPU. Confirmed on the
  RGB10MAX3 (`GL: dma-buf zero-copy available (modifiers=true)`,
  `GL: dma-buf zero-copy frame 1920x1080`) at close to 60 fps. If an import
  fails, zero-copy is disabled for the session and the decoder copies frames
  again.
- **Honest decode state.** The port never uses the Switch **NVDEC crash marker**
  (it could otherwise be left behind by an unclean exit and silently force
  software decoding with zero-copy off). When no hardware decoder is available
  (no media node, or an FFmpeg without `v4l2request`), the software fallback
  uses its slice threads and reports the real backend.
- **Settings › Streaming** has three rows, applied when a game starts:
  **Hardware decoding** (on = Hantro VPU, off = software), **Zero-copy**
  (on = import the dma-buf, off = copy the frames) and **Smooth frame pacing**.
  Hardware decoding and zero-copy default to on; smooth pacing defaults to off.
- **Frame pacing**: with zero-copy the app-side frame is ~2.4 ms and the rest of
  the ~16.5 ms is the compositor's vblank wait, so the remaining judder is the
  ready-picture queue dropping a decoded picture every ~100 ms to trim a
  backlog (Moonlight has the same symptom and its own pacing options). **Smooth
  frame pacing** holds the extra pictures instead, so every picture is shown
  once — but on the device the queue then sits at its full depth (3-4 pictures,
  ~35-50 ms), and because the source still arrives in bursts it keeps
  overflow-dropping at a similar rate. The trade was not worth it, so it is off
  by default; the stats overlay now shows the queue depth next to PING (PING is
  only the network round trip and does not include this). The EGL import is
  *not* cached (see the revert note below): the Hantro rotates its capture
  buffers, so a per-buffer image cache both misses and risks sampling a freed
  buffer.

## Direct scanout (KMSDRM)

The remaining judder is the compositor's extra vblank, so the planned bypass is
a direct scanout mode (`NxNow (Direct)`, a separate port entry that stops
`kwin.service`/`essway.service`, takes DRM master, and restores them on exit).

Two routes were checked on the device:

- **Plane rotation (rejected).** The DSI panel is portrait 720x1280 rotated 90°
  (`panel orientation = Left Side Up`). Only plane 47 advertises `rotate-90/270`,
  but its `IN_FORMATS` lists **AFBC modifiers only** (0 LINEAR entries); the
  linear primary planes (35/41) cannot rotate. A linear dumb-buffer commit on
  plane 47 returns `EINVAL`, so rotating on the plane would require AFBC
  scanout buffers (libmali/GBM), which is why ROCKNIX leaves
  `DEVICE_PLANE_ROTATION` unset for RK3566.
- **Pre-rotate + primary plane (chosen).** Render the landscape scene at
  1280x720, rotate it **90° counter-clockwise** into a 720x1280 linear buffer
  (validated on the device 2026-12-12: the CCW variant is upright), and scan it
  out on the primary plane (linear RGB, accepted).

SDL3's `kmsdrm` video backend does the GBM/EGL/DRM plumbing (verified on the
device: `video driver: kmsdrm`, `renderer: opengles2`, window 720x1280 through
the same libmali GLES stack KWin uses), so no custom DRM/atomic code is needed.

Implemented as **NxNow-KMS**:

- `extern/borealis/.../sdl_video.cpp` gains an `NXNOW_KMS_ROTATE=1` path that
  draws straight into the portrait 720x1280 backbuffer (no offscreen buffer):
  NanoVG's root transform (`Application::frame`) and the video vertex shaders
  rotate the landscape 1280x720 space **90° counter-clockwise** as they draw.
  This removes the extra full-screen FBO + blit pass (~0.55 ms/frame on the
  Mali-G52) and the depth/stencil buffer it needed.
- `scripts/linux/NxNow-KMS.sh` starts a detached transient unit
  (`NxNow-KMS.worker.sh`) that stops `essway`/`kwin`, runs the app with
  `SDL_VIDEODRIVER=kmsdrm`, and always restarts them on exit. The launcher runs
  the worker with bash, the worker installs the restore trap and traps
  TERM/INT/HUP **before** stopping the kiosk, and the unit carries an
  `ExecStopPost` restore, so the compositor returns on every exit path
  (including a forced kill).
- `L1+Select+Start` quits in-app (the kiosk's exit hotkey is gone under KMS);
  this also works in Wayland mode.
- Not done, deliberately: touch/mouse coordinate mapping through the inverse
  rotation — the RGB10MAX3 has no touchscreen, so it is a mouse-only gap kept
  for any touch-capable panel (gamepad/SDL evdev is unaffected).

Measured (stream, 60 fps): KMS tightened the frame interval (`drm_timing`
intervalMax **18-19 ms** vs **19-22.6 ms** under KWin) and removed the >20 ms
"slow" frames the compositor introduced. The remaining skip judder is app-side
(the ready queue dropping to keep up); it was removed by **frame-driven
presentation** (see below) — drops fell from ~6/s to **~0.83/s** with `out fps`
**~59**. `present_swap` is a vblank-wait counter, not a latency metric. A real
flip timestamp would need the DRM flip taken away from SDL (custom GBM/atomic),
so it was not added; pacing is judged by `catchUp` and `in/out fps`.

The direct mode used to render into a 1280x720 FBO and then blit it rotated
(~0.55 ms of a full-screen textured quad per frame). That blit is gone: the
interface and the video rotate their own draw, so `slow_frame` no longer reports
`blit_us` and the frame has that ~0.55 ms more headroom before the 16.68 ms
vblank (which is where the occasional >1-vblank hold came from).

### Normal play and diagnostics

The per-frame instrumentation added while tuning (`ui_frame`, `present_swap`,
`slow_frame`, `drm_timing`, `slow_present`, the `STREAM diag` line and the
stream trace) is tied to the existing **Settings › Diagnostics** toggle
(default Disabled). With it off the log level is WARNING, so those INFO lines
and `AppendStreamLog` are silent: normal play does no per-frame SD-card
writing, and the diagnostic writer's bounded in-memory queue stays idle. Turn
Diagnostics on for the verbose logs. The on-screen stats overlay is separate
and only draws while it is switched on.

### What could still be done

- **Remove the rotate blit.** The KMS path renders into a 1280x720 FBO and
  blits it 90° CCW into the 720x1280 backbuffer (`blit_us` ~0.55 ms/frame,
  unchanged by nearest sampling — it is submit overhead). Rendering the scene
  pre-rotated directly into the backbuffer (rotate the Borealis projection and
  the video quad) would remove that cost and should bring the frame inside a
  vblank, likely removing most of the ~12-16% late frames. It is a riskier
  render-path change; it was not done yet.
- **Frame pacing** is a 5-way setting: Off, Balanced, Smooth, **Lowest
  latency** (newest-frame mailbox, the Luna model; now the default) and
  **Lazy mailbox** (drops a picture only when it is stale). Measured Off vs
  Lowest latency: frame age p95 22 ms -> 16 ms, but drops ~1.4/s -> ~5.9/s,
  because the mailbox skips the normal 1-ahead buffer while our loop is
  clock-driven, not frame-driven.
- **Frame-driven presentation (done).** A Borealis frame gate (`Application::setFrameGate`) skips the draw+swap while a stream runs and no new picture is ready, holding the last frame instead of showing a repeat or dropping one. It never skips before the first frame is presented (so the preparing screen draws and the session starts) and still calls `session_->poll()` while holding (so WebRTC never stalls). The hold is bounded (500 ms), so an ended or stalled stream is still detected and auto-exits instead of holding the last frame forever. The gate, the frame-pacing setting and the quit chord are applied only on `NXNOW_LINUX`; other platforms keep the upstream presentation loop. Measured (clean link): `out fps` 55 -> ~59, `catchUp` drops ~6/s -> ~0.83/s, `reuse` (repeats) ~1082 -> 0, `frameAge` p95 14-15 ms -> ~14 ms (about unchanged). Late frames become brief holds (`intervalMax` up to ~38 ms) rather than drops — the Luna behavior.
- Residual judder is the frame running ~0.3-0.8 ms over the 16.68 ms vblank;
  the swap/flip wait is SDL/driver-owned.

## Face buttons

The RK3566 handhelds' face buttons need the **Xbox** mapping (A/B and X/Y swapped) on this port,
so the printed labels match the game. The **Button mapping** setting (`Settings > Controller`)
drives **both** the interface (Borealis's own A/B dispatch) and the input sent to the game, and
defaults to Xbox here (`Switch` elsewhere).

The launchers (`NxNow-HWx.sh`, `NxNow-KMS.worker.sh`) give SDL the system controller mapping
(PortMaster / EmulationStation) so the controller is labelled correctly; the mapping is built in a
subshell, because sourcing `control.txt` also rewrites `LD_LIBRARY_PATH` and `SDL_VIDEODRIVER` (a
leaked `SDL_VIDEODRIVER=wayland` would black-screen the KMS launch).

## Progress log

- [x] Clone `Kronos256/NxNow-HWx`, add `upstream`, create branch `rk3566-hwdec`.
- [x] Survey the codebase and the mobile path; decide SDL3 + OpenGL ES.
- [x] Check the device runtime (SDL3 3.4.10, GLES, FFmpeg 9, Hantro VPU).
- [x] Add `scripts/linux/build-deps.sh` and build the aarch64 dependency
      prefix (mbedtls, cJSON, libsrtp2, usrsctp, opus, jansson, curl, FFmpeg)
      against the device's SDL3/EGL/GLES libraries.
- [x] `cmake/linux.cmake` + `PLATFORM_LINUX` and the first cross-build.
- [x] Linux platform shims: mobile data layout, resources from disk, CA bundle,
      network status, no hardware decode yet.
- [x] Runs on the device: the library/sign-in screen renders (screenshot above).
- [x] QR sign-in flow works (QR + device code; polling for approval).
- [x] Stream with the software decoder works (user test: ~4-7 fps at 1080p60).
- [x] Hardware H.264 first pass: patched FFmpeg 9 `v4l2request` on the Hantro
      VPU; decoded frames transferred to NV12 for the existing GL upload.
- [x] Zero-copy: the VPU's dma-buf is imported into an EGL external texture
      (confirmed in the device log) and the stream runs close to 60 fps.
- [x] Settings › Streaming toggles for **Hardware decoding** and
      **Zero-copy**, applied when a game starts.
- [x] Added a **Smooth frame pacing** toggle (holds a picture instead of
      dropping one to catch up). Tested on the device: it keeps the queue full
      (3-4 pictures, ~35-50 ms) and still overflow-drops at a similar rate, so
      it defaults to **off**. The stats overlay now shows the queue depth.
- [x] Direct scanout prototype (`NxNow-KMS`): `scripts/linux/NxNow-KMS.sh` runs
      a detached transient unit (`NxNow-KMS.worker.sh`) that stops
      `essway`/`kwin`, runs NxNow with `SDL_VIDEODRIVER=kmsdrm` and
      `NXNOW_KMS_ROTATE=1`, then always restarts them (trap on exit). The SDL
      backend draws straight into the portrait backbuffer and rotates the
      landscape UI 90 CCW as it draws. Verified on the device: library menu
      upright, kiosk restored after exit. Remaining: touch/mouse coordinate
      mapping and an audio check under KMS; gamepad works through SDL's evdev
      layer.
- [x] **Pre-rotate render** (replaces the FBO + blit): the interface rotates in
      NanoVG's root transform and the video rotates in its vertex shaders, so
      there is no extra full-screen pass — the ~0.55 ms/frame blit is gone and
      the frame has more headroom before the vblank. Verified on the device
      (direct mode, 720p60): upright, zero-copy, ~59.4 fps
      (`intervalAvg` 16.83-16.96 ms) and `slow33=0` in steady play. The only
      rough stretch in the test coincided with a burst of RTP sequence gaps in
      the incoming stream (source-side packet loss), not the render path.
- [x] **Frame pacing** expanded to a 5-way setting (Off / Balanced / Smooth /
      **Lowest latency** / **Lazy mailbox**), default **Lowest latency**.
- [x] **Frame-driven presentation**: the Borealis loop skips draw+swap while a
      stream runs and no picture is ready (holding the last frame) but keeps
      polling the WebRTC session, so late frames become holds, not drops.
      Measured: `out fps` ~59, drops ~0.83/s, repeats 0, frame age p95 ~14 ms.
- [x] Normal play is quiet: the per-frame diagnostics and stream trace follow
      **Settings › Diagnostics** (off by default), and the NxNow-KMS worker was
      moved inside the app folder so EmulationStation does not list it.
- [ ] The per-buffer EGL image cache was tried and reverted: the Hantro
      rotates its buffers, so it missed almost every frame.
- [ ] Remaining judder: with the queue trimmed to ~1 picture and the app-side
      frame at ~2.4 ms, the late frames are the compositor taking an extra
      vblank (KWin assumes eglSwapBuffers blocks until vblank, but with Mesa
      it does not, so compositing is not vblank-synced). That is outside the
      app.

## Build gotchas

- **CRLF checkout vs `sed`.** The workstation clones with CRLF, so `sed`
  patterns anchored with `$` (mbedtls config `#define`s, usrsctp's
  `#define __SWITCH__ 1`) silently miss. The dep script normalises line
  endings (`s/\r$//`) before patching. Missing the usrsctp one leaves
  `__SWITCH__` defined and the build stops; missing the mbedtls one leaves
  session tickets on, which curl 8.16 expects to be off (mbedtls 3.4 here).
- **CMake resolved a stale cross tool path.** Passing bare `aarch64-linux-gnu-ar`
  made CMake cache a path under the LunaONE tree; the dep script now resolves
  every tool to an absolute path with `command -v`.
- **No aarch64 zlib in the cross sysroot.** curl is built with `-DCURL_ZLIB=OFF`.
  NxNow sets `CURLOPT_ACCEPT_ENCODING` to `""` (`app/src/http_client.cpp`), so
  libcurl advertises only the encodings it has; with none built in it sends no
  `Accept-Encoding` and the server replies uncompressed. If gzip ever becomes
  required, add zlib to the prefix.
- **SDL3 target.** Borealis builds its bundled SDL3 unless `SDL3::SDL3` already
  exists, so the Linux CMake must define that imported target from the device
  library before `add_subdirectory(extern/borealis/library)`.

## Notes / open questions

- `libromfs` needs a host `libromfs-generator` that is not in the tree. The
  mobile path embeds resources; for Linux we plan to read `resources/` from
  disk in `mobile::BundledFile` instead (used only for the CA bundle and the
  UI fonts).
- `app_paths` uses `sdmc:/switch/NXNow`; the mobile path `chdir`s into a private
  folder so those become relative. Linux needs its own data directory
  (`/storage/roms/ports/NxNow-HWx/data`) and a clean layout.
- Platform macros to add: `PLATFORM_LINUX` / `NXNOW_LINUX`, branching beside
  `NXNOW_MOBILE` where the SDL3 code assumes iOS/Android.