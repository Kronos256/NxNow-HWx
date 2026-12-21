# Building NxNow for iPhone, iPad, Android and Knulli

The iPhone, iPad and Android versions share the Switch application code.
Borealis runs on SDL3 and OpenGL ES 3, video is drawn by `GLVideoRenderer`,
audio and the microphone go through SDL3, and the RomFS resources are embedded
with libromfs. The CMake entry points are `cmake/mobile-toolchain.cmake` and
`cmake/mobile.cmake`.

- On iPhone and iPad, FFmpeg 8.0.4 decodes through VideoToolbox: AV1, H.265 or
  H.264, as the **Video codec** setting and the device's video chip allow
  (`app/src/stream/video_codec_choice.hpp`). H.264 can also be decoded in
  software, as a last resort. `GLVideoRenderer` reads VideoToolbox's pictures
  without a copy (`app/src/platform/ios_video_textures.*`).
- On Android, MediaCodec decodes H.264 on the video chip and its pictures are
  drawn without a copy (`app/src/stream/android/MediaCodecVideo.*`). FFmpeg
  7.1.2 decodes in software when the chip shows no picture.

The touch controller (`app/src/input/touch_gamepad.*`, `touch_pad_paint.hpp`)
comes from LunaONE under GPL-3.0-only, so these builds are distributed under
GPL-3.0 (see [NOTICE.md](../NOTICE.md)).

Dependency sources are vendored in `third_party/mobile/` (FFmpeg 8.0.4 for iOS,
FFmpeg 7.1.2 for Android, curl 8.16.0, opus 1.6.1, jansson 2.14, XITRIX's SDL3
fork) and `extern/libpeer/third_party/` (mbedtls, libsrtp, usrsctp, cJSON).
Work and prefix directories must not contain spaces.

## libromfs generator

The build embeds the resources with Borealis's libromfs. Build its generator
for the computer once and pass it as `LIBROMFS_PREBUILT_GENERATOR`:

```sh
cmake -S extern/borealis/library/lib/extern/libromfs/generator -B /tmp/romfs-gen -G Ninja
cmake --build /tmp/romfs-gen
```

## iPhone and iPad (macOS, Xcode)

```sh
scripts/mobile/build-deps-ios.sh iphoneos /tmp/nxnow-ios /tmp/nxnow-ios/prefix
cmake -S . -B /tmp/nxnow-ios/app -G Xcode -DPLATFORM_IOS=ON -DPLATFORM=OS64 \
    -DNXNOW_MOBILE_DEPS=/tmp/nxnow-ios/prefix \
    -DLIBROMFS_PREBUILT_GENERATOR=/tmp/romfs-gen/libromfs-generator
xcodebuild -project /tmp/nxnow-ios/app/NxNow.xcodeproj -scheme NxNow -configuration Release \
    -sdk iphoneos CODE_SIGNING_ALLOWED=NO build
```

The app is built unsigned; AltStore or Sideloadly sign it with the player's
Apple ID. To make an IPA, put `NxNow.app` in a `Payload` folder and zip it.
Use `iphonesimulator` and `-DPLATFORM=SIMULATORARM64` for the Simulator.

## Android phones, tablets and Google TV (macOS or Linux)

You need JDK 17, the Android SDK (`build-tools;35.0.0`, `platforms;android-35`)
and NDK r28 or later. Build the libraries once per ABI, then the APK:

```sh
export ANDROID_HOME=~/Library/Android/sdk ANDROID_NDK_HOME=$ANDROID_HOME/ndk/28.2.13676358
export JAVA_HOME=/path/to/jdk-17
scripts/mobile/build-deps-android.sh /tmp/nxnow-android/arm64 /tmp/nxnow-android/arm64/prefix
ANDROID_ABI=armeabi-v7a scripts/mobile/build-deps-android.sh /tmp/nxnow-android/armv7 /tmp/nxnow-android/armv7/prefix
scripts/mobile/build-android-apk.sh /tmp/nxnow-android/apk /tmp/nxnow-android/NxNow-Android.apk \
    arm64-v8a=/tmp/nxnow-android/arm64/prefix armeabi-v7a=/tmp/nxnow-android/armv7/prefix
```

One APK holds both ABIs: arm64-v8a for phones and tablets, armeabi-v7a for the
32-bit Android of many TVs. It has a leanback launcher entry and a banner for
Google TV. On a TV (`mobile::IsTelevision`), the touch controller and the notch
setting are hidden, and the remote's Back key goes back a screen.

Without `NXNOW_ANDROID_KEYSTORE` (and `NXNOW_ANDROID_KEYSTORE_PASS`, a file
holding its password), the APK is signed with a debug key made for this
computer. Android installs an update only over an app signed with the same
key, so the published APK is always signed with the NxNow release key, which
is never committed.

## Knulli: Anbernic H700 handhelds (macOS or Linux, experimental)

Knulli runs Linux on 64-bit ARM (Cortex-A53) with glibc and no DRM: its own
SDL2 draws through the Mali framebuffer driver. NxNow therefore uses that SDL2
(`PLATFORM_KNULLI`, `NXNOW_SDL2`) with Borealis's desktop platform and OpenGL
ES 3, the same mobile code paths otherwise (`app/src/platform/knulli_platform.cpp`),
and FFmpeg 7.1.2 decoding H.264 in software. The `Handheld` profile (540p,
30 FPS) is the default there; an RG35XX Plus decodes it at 30 FPS.

Knulli specifics, all under `PLATFORM_KNULLI`:

- The card's `userdata` partition is exFAT, which refuses `:` in names: the
  data lives in `~/.config/nxnow/sdmc`, reached through a `/tmp/nxnow/sdmc:`
  symlink (`EnterDataDirectory`).
- The handheld's own controller line in `SDL_GAMECONTROLLERCONFIG` is
  positional; `input/builtin_pad_labels.hpp` swaps it so A is the printed A.
- The Wi-Fi signal is read over nl80211 netlink (`platform/linux_wifi.hpp`):
  Knulli has no `/proc/net/wireless`.
- Interface size (Borealis `setInterfaceZoom`) is a setting shown on Knulli
  only. The picture format (`video_picture_fit.hpp`, also used by Android's
  MediaCodec renderer and the touch mapping) is shown on every `NXNOW_MOBILE`
  build, and the Select combinations (`input/select_combos.hpp`) on every
  platform.

The Android NDK's clang and LLD build against a Debian 12 arm64 sysroot
(`scripts/knulli/debian-sysroot.py` downloads the packages from Debian and
checks their SHA-256), so the program needs glibc 2.36 at most; libstdc++ and
libgcc are linked statically, and only glibc, zlib and Knulli's libSDL2 come
from the handheld.

```sh
export ANDROID_NDK_HOME=~/Library/Android/sdk/ndk/28.2.13676358
export LIBROMFS_GENERATOR=/tmp/romfs-gen/libromfs-generator
scripts/knulli/build-knulli.sh /tmp/nxnow-knulli /tmp/nxnow-knulli/NxNow-Knulli.zip
```

The zip is a port for `roms/ports` (and PortMaster): `NxNow.sh`, the `nxnow`
folder (program, `port.json`, `gameinfo.xml`, pictures, README) and `images/`.
On its first start, `NxNow.sh` adds NxNow's picture and description to the
Ports `gamelist.xml` (`app/knulli/register-gamelist.py`), filling only empty
fields and replacing a description written by an earlier NxNow.
