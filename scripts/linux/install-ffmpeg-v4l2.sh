#!/usr/bin/env bash
# Installs the patched FFmpeg 9 (v4l2request) into the NxNow Linux dependency
# prefix, replacing the software-only FFmpeg 8 headers and libraries.
set -euo pipefail
SRC=/mnt/r/Opencode/NxNowHWx/build/linux/ffmpeg-v4l2
DST=/mnt/r/Opencode/NxNowHWx/build/linux/prefix

[ -f "$SRC/lib/libavcodec.a" ] || { echo "missing $SRC/lib/libavcodec.a" >&2; exit 1; }

# FFmpeg headers: replace the whole libav* include trees.
rm -rf "$DST/include/libavcodec" "$DST/include/libavutil" "$DST/include/libswresample"
cp -a "$SRC/include/." "$DST/include/"
cp -a "$SRC/lib/libavcodec.a" "$SRC/lib/libavutil.a" "$SRC/lib/libswresample.a" "$DST/lib/"
for lib in libdrm libudev; do
    [ -e "$SRC/lib/$lib.so" ] && cp -a "$SRC/lib/$lib.so" "$DST/lib/$lib.so"
done
ls -l "$DST/lib/libavcodec.a" "$DST/lib/libavutil.a" "$DST/lib/libswresample.a" "$DST/lib/libdrm.so" "$DST/lib/libudev.so"
grep -m1 'LIBAVCODEC_VERSION_MAJOR' "$DST/include/libavcodec/version_major.h" || true
echo "FFmpeg 9 (v4l2request) installed into $DST"