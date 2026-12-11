#!/usr/bin/env bash
# Builds NxNow's C libraries for Linux aarch64 (RK3566 / KNULLI handhelds),
# adapted from scripts/mobile/build-deps-android.sh.
#
#   scripts/linux/build-deps.sh <work dir> <prefix>
#
# Static libraries. SDL3 is NOT built here: the target device ships libSDL3.so
# (3.4.10), so we link against that with the vendored 3.4.20 headers (see
# scripts/linux/prepare-sdl3.sh). Sources: third_party/mobile and
# extern/libpeer/third_party, as for iOS/Android.
#
# Override the cross compiler with CC/CXX/AR/NM/RANLIB/STRIP if needed.
set -euo pipefail

WORK=${1:?work directory}
PREFIX=${2:?install prefix}

CC=${CC:-aarch64-linux-gnu-gcc}
CXX=${CXX:-aarch64-linux-gnu-g++}
AR=${AR:-aarch64-linux-gnu-ar}
NM=${NM:-aarch64-linux-gnu-nm}
RANLIB=${RANLIB:-aarch64-linux-gnu-ranlib}
STRIP=${STRIP:-aarch64-linux-gnu-strip}
# Absolute paths: CMake otherwise resolves a bare name through a stale cache
# (it once picked /mnt/r/Opencode/LunaHWx/aarch64-linux-gnu-ar).
CC=$(command -v "$CC") || { echo "missing compiler: $CC" >&2; exit 2; }
CXX=$(command -v "$CXX") || { echo "missing compiler: $CXX" >&2; exit 2; }
AR=$(command -v "$AR") || { echo "missing ar: $AR" >&2; exit 2; }
NM=$(command -v "$NM") || { echo "missing nm: $NM" >&2; exit 2; }
RANLIB=$(command -v "$RANLIB") || { echo "missing ranlib: $RANLIB" >&2; exit 2; }
STRIP=$(command -v "$STRIP") || { echo "missing strip: $STRIP" >&2; exit 2; }
JOBS=${NXNOW_BUILD_JOBS:-$(nproc)}

for path in "$WORK" "$PREFIX"; do
    if [[ "$path" == *" "* ]]; then
        echo "path must not contain spaces: $path" >&2
        exit 2
    fi
done

ROOT=$(cd "$(dirname "$0")/../.." && pwd)
VENDOR="$ROOT/third_party/mobile"
PEER_DEPS="$ROOT/extern/libpeer/third_party"
SED_INPLACE=(sed -i)
SRC="$WORK/src"
BUILD="$WORK/build-linux-aarch64"
mkdir -p "$SRC" "$BUILD" "$PREFIX"

CMAKE_COMMON=(
    -G Ninja
    -DCMAKE_BUILD_TYPE=Release
    -DCMAKE_SYSTEM_NAME=Linux
    -DCMAKE_SYSTEM_PROCESSOR=aarch64
    -DCMAKE_C_COMPILER="$CC"
    -DCMAKE_CXX_COMPILER="$CXX"
    -DCMAKE_AR="$AR"
    -DCMAKE_RANLIB="$RANLIB"
    -DCMAKE_STRIP="$STRIP"
    -DCMAKE_INSTALL_PREFIX="$PREFIX"
    -DCMAKE_PREFIX_PATH="$PREFIX"
    -DCMAKE_FIND_ROOT_PATH="$PREFIX"
    -DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER
    -DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY
    -DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=ONLY
    -DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=ONLY
    -DCMAKE_POSITION_INDEPENDENT_CODE=ON
    -DCMAKE_POLICY_VERSION_MINIMUM=3.5
    -DBUILD_SHARED_LIBS=OFF
    -DCMAKE_C_FLAGS="-ffunction-sections -fdata-sections -fPIC"
    -DCMAKE_CXX_FLAGS="-ffunction-sections -fdata-sections -fPIC"
)

stamp() { [[ -f "$PREFIX/.built-$1" ]]; }
done_stamp() { touch "$PREFIX/.built-$1"; }

cmake_build() { # name source [cmake args...]
    local name=$1 source=$2
    shift 2
    if stamp "$name"; then return; fi
    echo "==> $name"
    rm -rf "$BUILD/$name"
    cmake -S "$source" -B "$BUILD/$name" "${CMAKE_COMMON[@]}" "$@" >"$BUILD/$name.log" 2>&1 ||
        { tail -40 "$BUILD/$name.log"; exit 1; }
    cmake --build "$BUILD/$name" --parallel "$JOBS" >>"$BUILD/$name.log" 2>&1 ||
        { tail -40 "$BUILD/$name.log"; exit 1; }
    cmake --install "$BUILD/$name" >>"$BUILD/$name.log" 2>&1 ||
        { tail -40 "$BUILD/$name.log"; exit 1; }
    rm -rf "$BUILD/$name"
    done_stamp "$name"
}

extract() { # archive directory-name
    if [[ ! -d "$SRC/$2" ]]; then
        echo "==> extract $2"
        tar -xf "$VENDOR/$1" -C "$SRC"
    fi
}

# mbedtls: keep the platform entropy source (Linux has /dev/urandom). Session
# tickets off: curl 8.16 enables them through an mbedtls 3.6 call. AESCE off:
# the generic aarch64 compiler does not imply the crypto extension.
if ! stamp mbedtls; then
    rm -rf "$SRC/mbedtls"
    mkdir -p "$SRC/mbedtls"
    cp -a "$PEER_DEPS/mbedtls/." "$SRC/mbedtls/"
    rm -rf "$SRC/mbedtls/tests" "$SRC/mbedtls/docs" "$SRC/mbedtls/programs"
    mkdir -p "$SRC/mbedtls/programs" "$SRC/mbedtls/tests"
    : >"$SRC/mbedtls/programs/CMakeLists.txt"
    : >"$SRC/mbedtls/tests/CMakeLists.txt"
    config="$SRC/mbedtls/include/mbedtls/mbedtls_config.h"
    # Normalise line endings first: a Windows checkout is CRLF and the
    # ^...$ patterns silently miss.
    "${SED_INPLACE[@]}" -e 's/\r$//' "$config"
    "${SED_INPLACE[@]}" -e '/^#define MBEDTLS_NO_PLATFORM_ENTROPY$/d' -e '/^#define MBEDTLS_TEST_NULL_ENTROPY$/d' \
        -e 's|^#define MBEDTLS_SSL_SESSION_TICKETS$|//#define MBEDTLS_SSL_SESSION_TICKETS|' \
        -e 's|^#define MBEDTLS_AESCE_C$|//#define MBEDTLS_AESCE_C|' "$config"
    grep -q '^#define MBEDTLS_SSL_DTLS_SRTP' "$config" || { echo "DTLS-SRTP missing from mbedtls config" >&2; exit 1; }
fi
cmake_build mbedtls "$SRC/mbedtls" -DENABLE_TESTING=OFF -DENABLE_PROGRAMS=OFF -DGEN_FILES=ON \
    -DMBEDTLS_FATAL_WARNINGS=OFF

cmake_build cjson "$PEER_DEPS/cJSON" -DENABLE_CJSON_TEST=OFF -DENABLE_CJSON_UTILS=OFF \
    -DBUILD_SHARED_AND_STATIC_LIBS=OFF
cmake_build srtp2 "$PEER_DEPS/libsrtp" -DLIBSRTP_TEST_APPS=OFF -DTEST_APPS=OFF
# usrsctp: the vendored copy forces __SWITCH__ in two headers for the console.
if ! stamp usrsctp; then
    rm -rf "$SRC/usrsctp"
    mkdir -p "$SRC/usrsctp"
    cp -a "$PEER_DEPS/usrsctp/." "$SRC/usrsctp/"
    rm -rf "$SRC/usrsctp/programs" "$SRC/usrsctp/fuzzer"
    # Normalise line endings first: a Windows checkout is CRLF and the ^...$
    # patterns silently miss.
    "${SED_INPLACE[@]}" -e 's/\r$//' "$SRC/usrsctp/usrsctplib/user_socketvar.h" \
        "$SRC/usrsctp/usrsctplib/user_malloc.h"
    "${SED_INPLACE[@]}" -e '/^#define __SWITCH__ 1$/d' "$SRC/usrsctp/usrsctplib/user_socketvar.h" \
        "$SRC/usrsctp/usrsctplib/user_malloc.h"
    if grep -rq '^#define __SWITCH__' "$SRC/usrsctp/usrsctplib"; then
        echo "usrsctp still defines __SWITCH__" >&2
        exit 1
    fi
fi
cmake_build usrsctp "$SRC/usrsctp" -Dsctp_build_programs=OFF -Dsctp_build_fuzzer=OFF \
    -Dsctp_inet6=0 -Dsctp_werror=0

extract opus-1.6.1.tar.gz opus-1.6.1
cmake_build opus "$SRC/opus-1.6.1" -DOPUS_BUILD_PROGRAMS=OFF -DOPUS_BUILD_TESTING=OFF \
    -DOPUS_INSTALL_PKG_CONFIG_MODULE=ON -DOPUS_INSTALL_CMAKE_CONFIG_MODULE=OFF

extract jansson-2.14.tar.gz jansson-2.14
cmake_build jansson "$SRC/jansson-2.14" -DJANSSON_BUILD_DOCS=OFF -DJANSSON_EXAMPLES=OFF \
    -DJANSSON_WITHOUT_TESTS=ON -DJANSSON_BUILD_SHARED_LIBS=OFF

extract curl-8.16.0.tar.xz curl-8.16.0
cmake_build curl "$SRC/curl-8.16.0" \
    -DCURL_USE_MBEDTLS=ON -DCURL_USE_OPENSSL=OFF \
    -DMBEDTLS_INCLUDE_DIR="$PREFIX/include" \
    -DMBEDTLS_LIBRARY="$PREFIX/lib/libmbedtls.a" \
    -DMBEDX509_LIBRARY="$PREFIX/lib/libmbedx509.a" \
    -DMBEDCRYPTO_LIBRARY="$PREFIX/lib/libmbedcrypto.a" \
    -DCURL_ZLIB=ON -DCURL_BROTLI=OFF -DCURL_ZSTD=OFF -DUSE_NGHTTP2=OFF -DUSE_LIBIDN2=OFF \
    -DCURL_USE_LIBPSL=OFF -DCURL_USE_LIBSSH2=OFF -DCURL_USE_LIBSSH=OFF \
    -DHTTP_ONLY=ON -DCURL_DISABLE_LDAP=ON -DCURL_DISABLE_WEBSOCKETS=OFF \
    -DBUILD_CURL_EXE=OFF -DBUILD_LIBCURL_DOCS=OFF -DBUILD_MISC_DOCS=OFF -DENABLE_CURL_MANUAL=OFF \
    -DBUILD_TESTING=OFF -DBUILD_EXAMPLES=OFF -DCURL_CA_BUNDLE=none -DCURL_CA_PATH=none

# FFmpeg 8.0.4 (the iOS build's version): H.264 and HEVC decoders in software.
# The RK3566 V4L2 Request (Hantro) hwaccel is added in a later step.
extract ffmpeg-8.0.4.tar.xz ffmpeg-8.0.4
if ! stamp ffmpeg; then
    echo "==> ffmpeg"
    rm -rf "$BUILD/ffmpeg"
    mkdir -p "$BUILD/ffmpeg"
    (
        cd "$BUILD/ffmpeg"
        "$SRC/ffmpeg-8.0.4/configure" \
            --prefix="$PREFIX" --enable-cross-compile --target-os=linux --arch=aarch64 \
            --cc="$CC" --cxx="$CXX" --ar="$AR" --nm="$NM" --ranlib="$RANLIB" --strip="$STRIP" \
            --extra-cflags="-fPIC" \
            --enable-static --disable-shared --enable-pic \
            --disable-programs --disable-doc --disable-debug --disable-everything \
            --disable-avformat --disable-avdevice --disable-avfilter --disable-swscale --disable-postproc \
            --enable-swresample \
            --enable-decoder=h264,hevc --enable-parser=h264,hevc \
            --disable-network --disable-iconv --disable-zlib --disable-bzlib --disable-lzma \
            --disable-sdl2 --disable-xlib --disable-libxcb --disable-vulkan --disable-mediacodec
    ) >"$BUILD/ffmpeg.log" 2>&1 || { tail -50 "$BUILD/ffmpeg.log"; exit 1; }
    make -C "$BUILD/ffmpeg" -j"$JOBS" install >>"$BUILD/ffmpeg.log" 2>&1 ||
        { tail -50 "$BUILD/ffmpeg.log"; exit 1; }
    rm -rf "$BUILD/ffmpeg"
    done_stamp ffmpeg
fi

echo "NxNow Linux aarch64 libraries installed in $PREFIX"