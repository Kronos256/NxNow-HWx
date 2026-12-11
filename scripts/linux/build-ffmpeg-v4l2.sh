#!/usr/bin/env bash
# Static aarch64 FFmpeg 9.0 with ROCKNIX's V4L2 Request patch, for the NxNow
# RK3566 port: H.264 hardware decode on the Hantro VPU, H.264/HEVC/AV1 software
# fallback, and swresample for audio.
#
#   scripts/linux/build-ffmpeg-v4l2.sh
#
# Reuses the LunaONE fork's FFmpeg 9.0 source and v4l2-request patch and its
# aarch64 libdrm/libudev.
set -euo pipefail

ROOT=/mnt/r/Opencode/NxNowHWx
LUNA=/mnt/r/Opencode/LunaHWx
BUILD="$ROOT/build/linux/ffmpeg-v4l2-build"
PREFIX="$ROOT/build/linux/ffmpeg-v4l2"
DEVLIB="$LUNA/build/rk3566/prefix"
TARBALL="$LUNA/build/ffmpeg-9.0.tar.xz"
PATCH="$LUNA/build/v4l2-request-pinned.patch"
SRC="$BUILD/ffmpeg-9.0"
PC="$BUILD/pc"
JOBS=${NXNOW_BUILD_JOBS:-$(nproc)}

CC=aarch64-linux-gnu-gcc
CXX=aarch64-linux-gnu-g++
AR=aarch64-linux-gnu-ar
NM=aarch64-linux-gnu-nm
RANLIB=aarch64-linux-gnu-ranlib
STRIP=aarch64-linux-gnu-strip

mkdir -p "$BUILD" "$PREFIX" "$PC"
if [ ! -d "$SRC" ]; then
    echo "== extracting FFmpeg 9.0 =="
    tar -xJf "$TARBALL" -C "$BUILD"
fi

# Cross pkg-config: host (arch-independent) headers, aarch64 libdrm/libudev.
cat > "$PC/libdrm.pc" <<EOF
prefix=/usr
includedir=/usr/include
libdir=$DEVLIB/lib

Name: libdrm
Description: Userspace interface to kernel DRM services
Version: 2.4.125
Libs: -L\${libdir} -ldrm
Cflags: -I\${includedir} -I\${includedir}/libdrm
EOF
cat > "$PC/libudev.pc" <<EOF
prefix=/usr
includedir=/usr/include
libdir=$DEVLIB/lib

Name: libudev
Description: Library to access udev device information
Version: 255
Libs: -L\${libdir} -ludev
Cflags: -I\${includedir}
EOF

cd "$SRC"
if [ ! -f .v4l2request-applied ]; then
    echo "== applying the V4L2 Request patch series =="
    git apply -C1 "$PATCH"
    touch .v4l2request-applied
fi

export PKG_CONFIG_LIBDIR="$PC"
export PKG_CONFIG_PATH=""

echo "== configure =="
./configure \
    --prefix="$PREFIX" \
    --enable-cross-compile --arch=aarch64 --target-os=linux \
    --cc="$CC" --cxx="$CXX" --ar="$AR" --nm="$NM" --ranlib="$RANLIB" --strip="$STRIP" \
    --extra-cflags="-fPIC" \
    --enable-static --disable-shared --enable-pic \
    --disable-programs --disable-doc --disable-debug --disable-everything \
    --disable-avformat --disable-avdevice --disable-avfilter --disable-swscale \
    --enable-swresample \
    --enable-decoder=h264,hevc,av1 --enable-parser=h264,hevc,av1 \
    --enable-hwaccel=h264_v4l2request --enable-v4l2-request --enable-libdrm --enable-libudev \
    --disable-network --disable-iconv --disable-zlib --disable-bzlib --disable-lzma \
    --disable-sdl2 --disable-xlib --disable-libxcb --disable-vulkan --disable-mediacodec

echo "== checking configure output =="
for symbol in CONFIG_V4L2_REQUEST CONFIG_LIBDRM CONFIG_LIBUDEV CONFIG_SWRESAMPLE; do
    grep -q "^#define $symbol 1$" config.h || { echo "error: $symbol is disabled" >&2; exit 1; }
    echo "  config.h: $symbol 1"
done
for symbol in CONFIG_H264_DECODER CONFIG_H264_PARSER CONFIG_H264_V4L2REQUEST_HWACCEL; do
    grep -q "^#define $symbol 1$" config_components.h || { echo "error: $symbol is disabled" >&2; exit 1; }
    echo "  config_components.h: $symbol 1"
done

echo "== make =="
make -j"$JOBS"
echo "== make install =="
make install

# The aarch64 libdrm/libudev the static FFmpeg references at link time.
for lib in libdrm libudev; do
    if [ -e "$DEVLIB/lib/$lib.so" ]; then
        cp -L "$DEVLIB/lib/$lib.so" "$PREFIX/lib/$lib.so"
    fi
done

echo "== installed =="
ls -la "$PREFIX/lib"/*.a "$PREFIX/lib"/libdrm.so "$PREFIX/lib"/libudev.so 2>/dev/null || true
echo "FFmpeg 9.0 static (v4l2request) installed in $PREFIX"