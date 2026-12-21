# Knulli (Anbernic H700 handhelds): 64-bit ARM Linux with glibc.
#
# Clang and LLD (the Android NDK's do) build against a Debian 12 arm64
# sysroot made by scripts/knulli/debian-sysroot.py. Environment:
#   NXNOW_KNULLI_LLVM     folder with clang, clang++, ld.lld, llvm-ar...
#   NXNOW_KNULLI_SYSROOT  the sysroot
# libstdc++ and libgcc are linked statically: only glibc, libm and Knulli's
# own libSDL2 come from the handheld.

set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

set(NXNOW_KNULLI_LLVM "$ENV{NXNOW_KNULLI_LLVM}")
set(NXNOW_KNULLI_SYSROOT "$ENV{NXNOW_KNULLI_SYSROOT}")
if (NOT EXISTS "${NXNOW_KNULLI_LLVM}/clang" OR NOT EXISTS "${NXNOW_KNULLI_SYSROOT}/usr/include/stdio.h")
    message(FATAL_ERROR "Set NXNOW_KNULLI_LLVM (clang's folder) and NXNOW_KNULLI_SYSROOT "
        "(scripts/knulli/debian-sysroot.py) in the environment.")
endif ()
set(CMAKE_TRY_COMPILE_PLATFORM_VARIABLES NXNOW_KNULLI_LLVM NXNOW_KNULLI_SYSROOT)

set(CMAKE_SYSROOT "${NXNOW_KNULLI_SYSROOT}")
set(CMAKE_C_COMPILER "${NXNOW_KNULLI_LLVM}/clang")
set(CMAKE_CXX_COMPILER "${NXNOW_KNULLI_LLVM}/clang++")
set(CMAKE_C_COMPILER_TARGET aarch64-linux-gnu)
set(CMAKE_CXX_COMPILER_TARGET aarch64-linux-gnu)
set(CMAKE_AR "${NXNOW_KNULLI_LLVM}/llvm-ar" CACHE FILEPATH "")
set(CMAKE_RANLIB "${NXNOW_KNULLI_LLVM}/llvm-ranlib" CACHE FILEPATH "")
set(CMAKE_STRIP "${NXNOW_KNULLI_LLVM}/llvm-strip" CACHE FILEPATH "")
set(CMAKE_NM "${NXNOW_KNULLI_LLVM}/llvm-nm" CACHE FILEPATH "")
set(CMAKE_OBJCOPY "${NXNOW_KNULLI_LLVM}/llvm-objcopy" CACHE FILEPATH "")

# Cortex-A53: the H700's cores (and the A133's).
set(CMAKE_C_FLAGS_INIT "-mcpu=cortex-a53")
set(CMAKE_CXX_FLAGS_INIT "-mcpu=cortex-a53 -stdlib=libstdc++")
set(NXNOW_KNULLI_LINK "-fuse-ld=lld --rtlib=libgcc --unwindlib=libgcc")
set(CMAKE_EXE_LINKER_FLAGS_INIT "${NXNOW_KNULLI_LINK}")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "${NXNOW_KNULLI_LINK}")
set(CMAKE_MODULE_LINKER_FLAGS_INIT "${NXNOW_KNULLI_LINK}")

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
