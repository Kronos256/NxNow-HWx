#!/usr/bin/env bash
# Builds NxNow for Knulli (Anbernic H700 handhelds) and packs it as a port:
#
#   ANDROID_NDK_HOME=<ndk> scripts/knulli/build-knulli.sh <work dir> <output.zip>
#
# <work dir> is the one given to build-deps-knulli.sh: its sysroot, and the
# libraries in <work dir>/prefix (built first if missing). The zip holds
# NxNow.sh, the nxnow/ folder (program, port.json, gameinfo.xml, pictures)
# and images/ (EmulationStation's pictures), to unpack in roms/ports, or to
# install with PortMaster. Environment:
#   LIBROMFS_GENERATOR  libromfs-generator built for this computer (required:
#                       borealis/build_libromfs_generator.sh makes one)
#   NXNOW_BUILD_JOBS    parallel compile jobs (default: every core)
set -euo pipefail

WORK=${1:?work directory}
OUTPUT=${2:?output zip}
mkdir -p "$(dirname "$OUTPUT")"
OUTPUT="$(cd "$(dirname "$OUTPUT")" && pwd)/$(basename "$OUTPUT")"
NDK=${ANDROID_NDK_HOME:?set ANDROID_NDK_HOME to the Android NDK (its clang and lld)}
JOBS=${NXNOW_BUILD_JOBS:-$(sysctl -n hw.ncpu 2>/dev/null || nproc)}
[[ "$WORK" != *" "* ]] || { echo "work dir must not contain spaces: $WORK" >&2; exit 2; }

ROOT=$(cd "$(dirname "$0")/../.." && pwd)
case "$(uname -s)" in
    Darwin) HOST_TAG=darwin-x86_64 ;;
    *) HOST_TAG=linux-x86_64 ;;
esac
LLVM="$NDK/toolchains/llvm/prebuilt/$HOST_TAG/bin"
PREFIX="$WORK/prefix"
if [[ ! -f "$PREFIX/lib/libcurl.a" ]]; then
    "$ROOT/scripts/knulli/build-deps-knulli.sh" "$WORK" "$PREFIX"
fi
export NXNOW_KNULLI_LLVM="$LLVM" NXNOW_KNULLI_SYSROOT="$WORK/sysroot"
VERSION=$(sed -n 's/^set(NXNOW_VERSION "\([0-9.]*\)".*/\1/p' "$ROOT/CMakeLists.txt")
BUILD="$WORK/app"

echo "==> nxnow (NxNow $VERSION, Knulli aarch64)"
CMAKE_ARGS=(
    -S "$ROOT" -B "$BUILD" -G Ninja
    -DCMAKE_BUILD_TYPE=Release
    -DNXNOW_VERSION="$VERSION"
    -DPLATFORM_KNULLI=ON
    -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/knulli-toolchain.cmake"
    -DNXNOW_MOBILE_DEPS="$PREFIX"
    -DLIBROMFS_PREBUILT_GENERATOR="${LIBROMFS_GENERATOR:?set LIBROMFS_GENERATOR}"
)
cmake "${CMAKE_ARGS[@]}" >"$WORK/configure.log" 2>&1 || { tail -40 "$WORK/configure.log"; exit 1; }
cmake --build "$BUILD" --parallel "$JOBS" >"$WORK/build.log" 2>&1 ||
    { grep -m 30 -E "error|undefined" "$WORK/build.log"; exit 1; }

# The handheld gives glibc 2.40 (Knulli Gladiator II): nothing newer than the
# sysroot's 2.36 may be asked for, and only these libraries.
"$LLVM/llvm-readelf" -d "$BUILD/nxnow" | sed -n 's/.*Shared library: \[\(.*\)\]/\1/p' | sort >"$WORK/needed.txt"
while read -r lib; do
    case "$lib" in
        libSDL2-2.0.so.0 | libc.so.6 | libm.so.6 | libz.so.1 | ld-linux-aarch64.so.1) ;;
        *) echo "unexpected library: $lib" >&2; exit 1 ;;
    esac
done <"$WORK/needed.txt"
newest=$("$LLVM/llvm-readelf" -V "$BUILD/nxnow" | grep -o 'GLIBC_2\.[0-9]*' | sort -t. -k2 -n -u | tail -1)
case "$newest" in
    GLIBC_2.3[7-9] | GLIBC_2.[4-9]*) echo "needs $newest (newer than Debian 12's)" >&2; exit 1 ;;
esac
echo "    libraries: $(tr '\n' ' ' <"$WORK/needed.txt")(newest: $newest)"

echo "==> $OUTPUT"
STAGE="$WORK/package"
rm -rf "$STAGE"
mkdir -p "$STAGE/nxnow" "$STAGE/images"
"$LLVM/llvm-strip" --strip-all -o "$STAGE/nxnow/nxnow" "$BUILD/nxnow"
chmod 755 "$STAGE/nxnow/nxnow"
sed "s/@NXNOW_VERSION@/$VERSION/g" "$ROOT/app/knulli/NxNow.sh" >"$STAGE/NxNow.sh"
chmod 755 "$STAGE/NxNow.sh"
sed "s/@NXNOW_VERSION@/$VERSION/g" "$ROOT/app/knulli/port.json" >"$STAGE/nxnow/port.json"
cp "$ROOT/app/knulli/gameinfo.xml" "$ROOT/app/knulli/README.md" "$STAGE/nxnow/"
cp "$ROOT/app/knulli/register-gamelist.py" "$STAGE/nxnow/"
cp "$ROOT/LICENSE" "$STAGE/nxnow/LICENSE.txt"
cp "$ROOT/NOTICE.md" "$STAGE/nxnow/NOTICE.md"
# EmulationStation's pictures: the box (cover), the screenshot shown beside
# the description, and the logo (marquee), in the port's folder for
# PortMaster's gameinfo.xml and in images/ for the ports gamelist.
cp "$ROOT/app/knulli/media/cover.png" "$STAGE/nxnow/cover.png"
cp "$ROOT/app/knulli/media/screenshot.png" "$STAGE/nxnow/screenshot.png"
cp "$ROOT/app/knulli/media/marquee.png" "$STAGE/nxnow/marquee.png"
cp "$ROOT/app/knulli/media/screenshot.png" "$STAGE/images/NxNow-image.png"
cp "$ROOT/app/knulli/media/cover.png" "$STAGE/images/NxNow-thumb.png"
cp "$ROOT/app/knulli/media/marquee.png" "$STAGE/images/NxNow-marquee.png"
find "$STAGE" -name .DS_Store -delete
rm -f "$OUTPUT"
(cd "$STAGE" && COPYFILE_DISABLE=1 zip -X -q -r "$OUTPUT" NxNow.sh nxnow images)
echo "    $(du -h "$OUTPUT" | cut -f1)"
