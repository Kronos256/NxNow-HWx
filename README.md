# NxNow-HWx — GeForce NOW for ROCKNIX (Rockchip RK3566)

A fork of **[NxNow](https://github.com/kazar-root/NxNow)** (by **KazaR-RooT**, currently **V0.3c**) for **ROCKNIX** handhelds (also works on **KNULLI**) with a **Rockchip RK3566** SoC, under aarch64 Linux, with **hardware H.264 decoding on the Hantro VPU** and a **direct-KMS mode that bypasses the compositor**. This fork is by **Kronos256** and tracks upstream **V0.3c**.

Tested on a **Powkiddy RGB10MAX3** running **ROCKNIX** (RK3566, Mali-G52, Hantro `rockchip,rk3568-vpu-dec`, 720×1280 DSI panel; same SoC as the RGB30).

## What was done

- **A Linux target.** A new `PLATFORM_LINUX` / `NXNOW_LINUX` build (aarch64) reuses the **mobile UI path** (Borealis on **SDL3 + OpenGL ES**) instead of the homebrew toolchain, linking the device's SDL3/EGL/GLES libraries directly.
- **Mobile parity.** The app keeps its data in the port folder (`NXNOW_DATA_DIR`, the `sdmc:` tree) and injects `third_party/mobile/cacert-*.pem` as `resources/certs/cacert.pem`, so **QR sign-in works as on the console**.
- **Hardware H.264.** FFmpeg 9.0 with ROCKNIX's `v4l2-request-pinned.patch` decodes H.264 on the **Hantro VPU** (`h264_v4l2request`, `AV_HWDEVICE_TYPE_V4L2REQUEST`), returning `AV_PIX_FMT_DRM_PRIME` NV12 frames.
- **Zero-copy.** The VPU's dma-buf is imported straight into the GPU as an **EGL external texture** (BT.601 / narrow-range hints); no picture is copied on the CPU, with a CPU transfer as the fallback.
- **NxNow-KMS (direct scanout).** A second Ports entry runs the app with SDL's **`kmsdrm`** backend (no KWin), presenting the 1280×720 UI rotated **90° CCW** into the 720×1280 panel, removing the compositor's GPU pass and its extra-vblank jitter.
- **Frame pacing + frame-driven presentation.** A **Frame pacing** setting (Off / Balanced / Smooth / Lowest latency / Lazy mailbox) and a **frame-driven loop**: the app draws and swaps only when a new decoded picture is ready, holding the last frame otherwise, so late frames become brief holds instead of dropped frames.
- **Quiet by default.** The per-frame diagnostics and the stream trace follow the existing **Diagnostics** setting (off), so normal play writes nothing per frame.
- **Launcher safety.** `NxNow-KMS` stops the kiosk, runs the app, and **always** restores it on exit or crash; its worker is kept inside the app folder so it never shows up as a pressable Ports entry.

## How it works

- **Decoder** (`app/src/stream/ffmpeg/FFmpegVideoDecoder.*`): selects `v4l2request` for H.264 when a `/dev/media*` node exists; the Hantro keeps the DRM PRIME frame.
- **Zero-copy / renderer** (`app/src/stream/OpenGL/GLVideoRenderer.*`): imports the dma-buf with `EGL_LINUX_DMA_BUF_EXT` (plane fds/offsets/pitches + modifiers, BT.601 narrow range) into a `GL_TEXTURE_EXTERNAL_OES` and draws it with an external-OES shader.
- **KMS rotate** (`extern/borealis/library/lib/platforms/sdl/sdl_video.cpp`): with `NXNOW_KMS_ROTATE=1`, the app draws straight into the portrait 720×1280 backbuffer and rotates as it draws — NanoVG's root transform (`Application::frame`) and the video vertex shaders map the landscape 1280×720 space 90° CCW. No offscreen FBO or full-screen blit pass.
- **Frame-driven gate** (`Application::setFrameGate`): while a stream runs and no new picture is ready, the loop skips the draw+swap (holding the last frame) but still calls `session_->poll()` so WebRTC never stalls; it never skips before the first frame.
- **Pacing** (`app/src/stream/ffmpeg/AVFrameHolder.*`): the ready-picture queue implements the five pacing levels.
- Details: **[docs/RK3566-LINUX.md](docs/RK3566-LINUX.md)**.

## Measurements (RGB10MAX3, 720×1280 @ 59.94 Hz)

- **Hardware + zero-copy**, KMS mode, 720p60 stream: `in / dec / out` ≈ 59.9 / 59.9 / 59 fps, 0 decode errors.
- **KMS vs KWin (Wayland)**: KMS tightened the frame interval (`drm_timing intervalMax` **18–19 ms** vs **19–22.6 ms**) and removed the >20 ms "slow" frames the compositor introduced.
- **Frame-driven presentation** (clean link): `out fps` 55 → **~59**, ready-queue **drops ~6/s → ~0.8/s**, repeats (`reuse`) **~1082 → 0**, frame age p95 **~14 ms**. Late frames become brief holds (`intervalMax` up to ~38 ms) rather than drops — the Luna client's behavior.

| Frame-driven presentation (720p60, clean link) | Before (r5) | After (r6) |
| --- | --- | --- |
| Output fps (`out fps`) | ~55 | **~59** |
| Dropped pictures (`catchUp`) | ~6 /s | **~0.83 /s** |
| Repeated frames (`reuse`) | ~1082 | **0** |
| Frame age p95 (`frameAge`) | 14–15 ms | **~14 ms** |
| Late frames | dropped | held one vblank (`intervalMax` up to ~38 ms) |

## Diagnostics

Adds `drm_timing`, `present_swap`, `ui_frame`, `slow_present` / `slow_frame` and per-period `frameAge` / `queueDepthAvg`, all gated by **Settings › Diagnostics** (off by default). The stats overlay shows FPS / bitrate / ping / queue depth.

## Releases / Builds (ROCKNIX)

These builds are **for ROCKNIX** (RK3566 handhelds; KNULLI is compatible). Every release is published on the **[Releases](https://github.com/Kronos256/NxNow-HWx/releases)** page as **`V0.3c-HWx-rN-ROCKNIX.zip`** (upstream **NxNow V0.3c** plus the RK3566 work). Unzip at the root of the Ports folder: you get `NxNow-HWx.sh` (Wayland/KWin) and `NxNow-KMS.sh` (direct scanout) next to an `NxNow-HWx/` app folder, then refresh the games list. Each row below lists only what changed since the previous build.

| Build | Base | Summary |
| --- | --- | --- |
| **[V0.3c-HWx-r12-ROCKNIX](https://github.com/Kronos256/NxNow-HWx/releases/tag/V0.3c-HWx-r12)** (current) | NxNow V0.3c | **Upstream V0.3c (app 0.3.2).** New controller shortcuts and the purple keyboard in the menus, Select combos for controllers without sticks (D-pad as left stick, Select + L/R, Select + face buttons), **Picture format** (fit / stretched / zoomed), face-button swap in the menus upstream too, and sign-in by verification link with a copyable code. The RK3566 work (hardware H.264, zero-copy, NxNow-KMS, frame pacing, clock caps) is unchanged. |
| [V0.2j-HWx-r11-ROCKNIX](https://github.com/Kronos256/NxNow-HWx/releases/tag/V0.2j-HWx-r11) | NxNow V0.2j | **CPU/GPU clock caps**: Settings › Maximum CPU frequency / Maximum GPU frequency (System = no cap, the default) caps the RK3566 CPU and GPU while a game runs, to save power and heat. The system's values come back on game end, app close, or after a crash; staged in RAM (no SD writes). |
| [V0.2j-HWx-r10-ROCKNIX](https://github.com/Kronos256/NxNow-HWx/releases/tag/V0.2j-HWx-r10) | NxNow V0.2j | **Face buttons match the labels.** The **Button mapping** setting now swaps the interface buttons too (not just the game input), and the RK3566 default is the **Xbox** mapping (A/B and X/Y swapped), so A confirms in the menus instead of B. The launchers (including `NxNow-KMS`) also hand SDL the system controller mapping. |
| [V0.2j-HWx-r9-ROCKNIX](https://github.com/Kronos256/NxNow-HWx/releases/tag/V0.2j-HWx-r9) | NxNow V0.2j | **Correctness pass 2**: the bundled-file cache is locked (removes a race reached from the HTTP threads); the frame-driven gate, the frame-pacing setting and the in-app quit chord are now Linux-only, so Switch/iOS/Android keep the upstream presentation; the frame gate's bounded hold widens to 500 ms. |
| [V0.2j-HWx-r8-ROCKNIX](https://github.com/Kronos256/NxNow-HWx/releases/tag/V0.2j-HWx-r8) | NxNow V0.2j | **Safe and honest**: `NxNow-KMS` always restores the kiosk (bash worker, signal traps, and an `ExecStopPost` restore even after a forced kill); the port drops the inherited Switch NVDEC crash marker and reports a software fallback truthfully; the frame-driven gate is bounded (250 ms) so an ended or stalled stream is detected and auto-exits instead of freezing on the last frame. |
| [V0.2j-HWx-r7-ROCKNIX](https://github.com/Kronos256/NxNow-HWx/releases/tag/V0.2j-HWx-r7) | NxNow V0.2j | **Pre-rotate render** in direct (KMS) mode — the UI rotates in NanoVG's root transform and the video in its vertex shaders, so there is no offscreen FBO + full-screen blit. Removes the ~0.55 ms/frame pass and the longest holds: ~59.4 fps, `slow33 = 0` (no frame over 2 vblanks) in steady play. |
| [V0.2j-HWx-r6-ROCKNIX](https://github.com/Kronos256/NxNow-HWx/releases/tag/V0.2j-HWx-r6) | NxNow V0.2j | **Frame-driven presentation** — present once per arriving picture, hold instead of drop: `out fps` ~59, drops ~0.8/s, no repeats, frame age p95 ~14 ms. Adds a **Lazy mailbox** pacing level; **Frame pacing** now defaults to **Lowest latency**. |
| V0.2j-HWx-r5 | NxNow V0.2j | **Quiet by default**: per-frame diagnostics and the stream trace follow the **Diagnostics** setting (off), so nothing is written per frame; the NxNow-KMS worker moves inside the app folder (no stray Ports entry); trims render-thread work while streaming (cache `ready_for_input` once a frame, throttle the network sample, rebuild the peer-state string only on change). |
| V0.2j-HWx-r4 | NxNow V0.2j | **NxNow-KMS** — a second Ports entry running SDL's `kmsdrm` backend (no compositor), 90° CCW rotate blit into the portrait panel; **L1 + Select + Start** quits in-app. |
| V0.2j-HWx-r3 | NxNow V0.2j | **Frame pacing** setting (Off / Balanced / Smooth); the stats overlay shows the queue depth. |
| V0.2j-HWx-r2 | NxNow V0.2j | **Hardware H.264** on the Hantro VPU (`v4l2request`) and **zero-copy** dma-buf import; Settings rows **Hardware decoding** and **Zero-copy**. |
| V0.2j-HWx-r1 | NxNow V0.2j | **First RK3566 port** — aarch64 Linux build (SDL3 + OpenGL ES via Borealis), mobile data layout and CA bundle so **QR sign-in** works; software decoding. |

## Build and install

Build with `scripts/linux/build-deps.sh` then `scripts/linux/build.sh` (aarch64 cross toolchain + the device's libraries); stage with `scripts/linux/stage_device.sh`. The Ports launcher is `NxNow-HWx.sh` (Wayland/KWin) and the direct-scanout entry is `NxNow-KMS.sh`. Full details, device staging and the launcher are in [docs/RK3566-LINUX.md](docs/RK3566-LINUX.md).

## A project made with passion

NxNow is an independent community project, created by **[KazaR-RooT](https://github.com/kazar-root)**. This is an early release, and your feedback can help make it even better. If you enjoy the app, consider leaving a ⭐ on GitHub or sharing your experience!

Found a bug or have a suggestion? [Open an issue](https://github.com/kazar-root/NxNow/issues). Please include your NxNow version, game, storefront, and steps to reproduce, but never share passwords, access tokens, session files, or console keys.

## Another project: LunaNX 🌙

If you like NxNow, you might also enjoy **[LunaNX](https://github.com/kazar-root/LunaNX)** — my other Nintendo Switch cloud gaming homebrew project, focused on **Amazon Luna**.

**Two different cloud gaming experiences, one shared ambition:** bringing more of the games you love to Nintendo Switch, with interfaces designed specifically for the console.

[**Explore LunaNX on GitHub**](https://github.com/kazar-root/LunaNX)

---

## Acknowledgements & credits

A very special thank-you to **[Blade-Punisher and SwitchNOW](https://github.com/Blade-Punisher/SwitchNOW)**. Without that project, I might never have been inspired to build NxNow.

Thank you to **[XITRIX](https://github.com/XITRIX)**, whose Moonlight-Switch and Borealis work brought Switch 2 support (Vulkan rendering, SDL3 window, Switch 2 input), and to **Zak Thompson**, whose Switch 2 port of LunaNX is the basis of the NxNow Switch 2 build.

My thanks also go to the developers of **OpenNOW / OpenCloudGaming** and the open-source communities and maintainers behind **devkitPro, libnx, Deko3D, Borealis, SDL, FFmpeg, and libpeer**. Their work and contributions make projects like this possible. All applicable original authorship and copyright notices must be preserved.

And of course, thank you to everyone who tests NxNow, shares feedback, reports bugs, and helps the project grow.

**— KazaR-RooT**

## Licenses & legal notices

NxNow is an **unofficial, independent homebrew application**. It is not affiliated with, endorsed by, or supported by **NVIDIA** or **Nintendo**. GeForce NOW, NVIDIA, Nintendo Switch, and all game titles, logos, and artwork are trademarks or property of their respective owners.

NxNow **does not include or grant games, game licenses, or GeForce NOW subscriptions**. A valid NVIDIA account and applicable service access, game entitlements, storefront accounts, and regional availability are required. Service behavior, queue times, and supported titles may change.

The application's MIT-licensed source code retains the [repository's MIT license](LICENSE), including the original copyright notices and notices for NxNow modifications. The iPhone, iPad and Android versions include the touch controller of my LunaONE project (`app/src/input/touch_gamepad.*`, `touch_pad_paint.hpp`), licensed under GPL-3.0-only: **those versions are distributed under GPL-3.0**. Third-party components remain subject to their respective licenses. The bundled FFmpeg build uses `--enable-gpl`; distribution of the combined NRO is subject to the corresponding GPL obligations. **Do not remove original third-party notices or assume the MIT license alone covers every distributed binary.**

Before redistribution, consult [NOTICE.md](NOTICE.md), the [third-party licenses](licenses/), [dependency documentation](docs/DEPENDENCIES.md), and any separate notices for the HOME shortcut installer at `tools/nxnow-forwarder-installer/`. Building the iPhone, iPad and Android versions is described in [docs/MOBILE.md](docs/MOBILE.md).
