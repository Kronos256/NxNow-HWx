#!/usr/bin/env bash
# Builds NxNow for Linux aarch64 (RK3566 / KNULLI).
#
#   scripts/linux/build.sh
#
# Override the dependency prefix, build dir or parallelism with
# NXNOW_LINUX_DEPS, NXNOW_BUILD_DIR and NXNOW_BUILD_JOBS.
set -euo pipefail

ROOT=$(cd "$(dirname "$0")/../.." && pwd)
DEPS=${NXNOW_LINUX_DEPS:-/mnt/r/Opencode/NxNowHWx/build/linux/prefix}
BUILD=${NXNOW_BUILD_DIR:-/mnt/r/Opencode/NxNowHWx/build/linux/build}
JOBS=${NXNOW_BUILD_JOBS:-$(nproc)}

if [[ ! -f "$DEPS/lib/libavcodec.a" ]]; then
    echo "missing $DEPS/lib/libavcodec.a; run scripts/linux/build-deps.sh first" >&2
    exit 2
fi

cmake -S "$ROOT" -B "$BUILD" -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$ROOT/scripts/linux/toolchain.cmake" \
    -DCMAKE_BUILD_TYPE=Release \
    -DPLATFORM_LINUX=ON \
    -DNXNOW_LINUX_DEPS="$DEPS" \
    -DNXNOW_VERSION="${NXNOW_VERSION:-0.2.9}"

cmake --build "$BUILD" --parallel "$JOBS"