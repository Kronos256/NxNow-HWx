#!/usr/bin/env bash
# Builds NxNow's C libraries for Knulli (64-bit ARM Linux, Anbernic H700
# handhelds), from a Mac or a Linux PC, with the Android NDK's clang:
#
#   ANDROID_NDK_HOME=<ndk> scripts/knulli/build-deps-knulli.sh <work dir> <prefix>
#
# <work dir>/sysroot is the Debian 12 arm64 sysroot (debian-sysroot.py) and
# <work dir>/toolchain/bin the compiler wrappers; both are made if missing.
# Static libraries; SDL2 is Knulli's own (its Mali framebuffer driver), so it
# is not built. The paths must not contain spaces (FFmpeg's configure).
set -euo pipefail

WORK=${1:?work directory}
PREFIX=${2:?install prefix}
NDK=${ANDROID_NDK_HOME:?set ANDROID_NDK_HOME to the Android NDK (its clang and lld)}
JOBS=$(sysctl -n hw.ncpu 2>/dev/null || nproc)

for path in "$WORK" "$PREFIX"; do
    if [[ "$path" == *" "* ]]; then
        echo "path must not contain spaces: $path" >&2
        exit 2
    fi
done

ROOT=$(cd "$(dirname "$0")/../.." && pwd)
VENDOR="$ROOT/third_party/mobile"
PEER_DEPS="$ROOT/extern/libpeer/third_party"
case "$(uname -s)" in
    Darwin) HOST_TAG=darwin-x86_64; SED_INPLACE=(sed -i '') ;;
    *) HOST_TAG=linux-x86_64; SED_INPLACE=(sed -i) ;;
esac
LLVM="$NDK/toolchains/llvm/prebuilt/$HOST_TAG/bin"
[[ -x "$LLVM/clang" ]] || { echo "NDK clang not found: $LLVM/clang" >&2; exit 2; }
SYSROOT="$WORK/sysroot"
TOOLS="$WORK/toolchain/bin"
SRC="$WORK/src"
BUILD="$WORK/build-knulli"
mkdir -p "$SRC" "$BUILD" "$PREFIX" "$TOOLS"

if [[ ! -f "$SYSROOT/usr/include/stdio.h" ]]; then
    echo "==> sysroot"
    python3 -I "$ROOT/scripts/knulli/debian-sysroot.py" "$WORK/debs" "$SYSROOT"
fi

# FFmpeg's configure line stays in the library (av_configuration): the
# compiler goes by name only, so no local path ends up in it.
for tool in clang clang++; do
    extra=""
    [[ "$tool" == clang++ ]] && extra="-stdlib=libstdc++"
    cat >"$TOOLS/aarch64-linux-gnu-$tool" <<EOF
#!/bin/sh
exec "$LLVM/$tool" --target=aarch64-linux-gnu --sysroot="$SYSROOT" -mcpu=cortex-a53 \\
    -fuse-ld=lld --rtlib=libgcc --unwindlib=libgcc $extra "\$@"
EOF
    chmod +x "$TOOLS/aarch64-linux-gnu-$tool"
done

export NXNOW_KNULLI_LLVM="$LLVM" NXNOW_KNULLI_SYSROOT="$SYSROOT"
CMAKE_COMMON=(
    -G Ninja
    -DCMAKE_BUILD_TYPE=Release
    -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/knulli-toolchain.cmake"
    -DCMAKE_INSTALL_PREFIX="$PREFIX"
    -DCMAKE_INSTALL_LIBDIR=lib
    -DCMAKE_PREFIX_PATH="$PREFIX"
    -DCMAKE_FIND_ROOT_PATH="$PREFIX"
    -DCMAKE_POSITION_INDEPENDENT_CODE=ON
    -DCMAKE_POLICY_VERSION_MINIMUM=3.5
    -DBUILD_SHARED_LIBS=OFF
    -DCMAKE_C_FLAGS="-ffunction-sections -fdata-sections"
    -DCMAKE_CXX_FLAGS="-ffunction-sections -fdata-sections"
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

# mbedtls with the platform entropy source (/dev/urandom), as on phones.
if ! stamp mbedtls; then
    rm -rf "$SRC/mbedtls"
    rsync -a --exclude tests --exclude docs --exclude programs "$PEER_DEPS/mbedtls/" "$SRC/mbedtls/"
    mkdir -p "$SRC/mbedtls/programs" "$SRC/mbedtls/tests"
    : >"$SRC/mbedtls/programs/CMakeLists.txt"
    : >"$SRC/mbedtls/tests/CMakeLists.txt"
    config="$SRC/mbedtls/include/mbedtls/mbedtls_config.h"
    # Session tickets off: curl 8.16 enables them through an mbedtls 3.6 call.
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
    rsync -a --exclude programs --exclude fuzzer "$PEER_DEPS/usrsctp/" "$SRC/usrsctp/"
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
    -DCURL_USE_LIBPSL=OFF -DCURL_USE_LIBSSH2=OFF -DCURL_USE_LIBSSH=OFF -DCURL_USE_GSSAPI=OFF \
    -DHTTP_ONLY=ON -DCURL_DISABLE_LDAP=ON -DCURL_DISABLE_WEBSOCKETS=OFF \
    -DBUILD_CURL_EXE=OFF -DBUILD_LIBCURL_DOCS=OFF -DBUILD_MISC_DOCS=OFF -DENABLE_CURL_MANUAL=OFF \
    -DBUILD_TESTING=OFF -DBUILD_EXAMPLES=OFF -DCURL_CA_BUNDLE=none -DCURL_CA_PATH=none

# FFmpeg: H.264 and HEVC decoders in software (the H700 has no video decoder
# a program can reach).
extract ffmpeg-7.1.2.tar.xz ffmpeg-7.1.2
if ! stamp ffmpeg; then
    echo "==> ffmpeg"
    rm -rf "$BUILD/ffmpeg"
    mkdir -p "$BUILD/ffmpeg"
    (
        cd "$BUILD/ffmpeg"
        export PATH="$TOOLS:$LLVM:$PATH"
        "$SRC/ffmpeg-7.1.2/configure" \
            --prefix="$PREFIX" --enable-cross-compile --target-os=linux --arch=aarch64 \
            --cc=aarch64-linux-gnu-clang --cxx=aarch64-linux-gnu-clang++ \
            --ar=llvm-ar --nm=llvm-nm --ranlib=llvm-ranlib --strip=llvm-strip \
            --extra-cflags="-fPIC" \
            --enable-static --disable-shared --enable-pic \
            --disable-programs --disable-doc --disable-debug --disable-everything \
            --disable-avformat --disable-avdevice --disable-avfilter --disable-swscale --disable-postproc \
            --enable-swresample \
            --enable-decoder=h264,hevc --enable-parser=h264,hevc \
            --disable-vulkan --disable-vaapi --disable-vdpau --disable-v4l2-m2m \
            --disable-network --disable-iconv --disable-zlib --disable-bzlib --disable-lzma \
            --disable-sdl2 --disable-xlib --disable-libxcb --disable-libdrm
    ) >"$BUILD/ffmpeg.log" 2>&1 || { tail -40 "$BUILD/ffmpeg.log"; exit 1; }
    PATH="$TOOLS:$LLVM:$PATH" make -C "$BUILD/ffmpeg" -j"$JOBS" install >>"$BUILD/ffmpeg.log" 2>&1 ||
        { tail -40 "$BUILD/ffmpeg.log"; exit 1; }
    rm -rf "$BUILD/ffmpeg"
    done_stamp ffmpeg
fi

# SDL2: the headers and libSDL2-2.0.so.0 of the sysroot, for linking only.
mkdir -p "$PREFIX/lib/cmake/SDL2"
cat >"$PREFIX/lib/cmake/SDL2/SDL2Config.cmake" <<EOF
# Knulli's libSDL2 (Debian 12's headers and library to link against).
if (NOT TARGET SDL2::SDL2)
    add_library(SDL2::SDL2 SHARED IMPORTED)
    set_target_properties(SDL2::SDL2 PROPERTIES
        IMPORTED_LOCATION "$SYSROOT/usr/lib/aarch64-linux-gnu/libSDL2-2.0.so.0"
        IMPORTED_SONAME "libSDL2-2.0.so.0"
        INTERFACE_INCLUDE_DIRECTORIES "$SYSROOT/usr/include/SDL2;$SYSROOT/usr/include/aarch64-linux-gnu/SDL2")
endif ()
set(SDL2_FOUND TRUE)
set(SDL2_LIBRARIES SDL2::SDL2)
set(SDL2_INCLUDE_DIRS "$SYSROOT/usr/include/SDL2;$SYSROOT/usr/include/aarch64-linux-gnu/SDL2")
EOF

echo "NxNow Knulli libraries installed in $PREFIX"
