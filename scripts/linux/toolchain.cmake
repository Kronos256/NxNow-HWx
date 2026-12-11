# Cross toolchain for the NxNow Linux aarch64 build (RK3566 / KNULLI).
# Pass it with -DCMAKE_TOOLCHAIN_FILE=scripts/linux/toolchain.cmake and set
# NXNOW_LINUX_DEPS to the prefix built by scripts/linux/build-deps.sh.
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

# Absolute tool paths: CMake otherwise resolves a bare name through whatever is
# first in PATH (a stale LunaONE path caused a bad cache once).
find_program(NXNOW_CC NAMES aarch64-linux-gnu-gcc REQUIRED)
find_program(NXNOW_CXX NAMES aarch64-linux-gnu-g++ REQUIRED)
find_program(NXNOW_AR NAMES aarch64-linux-gnu-ar REQUIRED)
find_program(NXNOW_RANLIB NAMES aarch64-linux-gnu-ranlib REQUIRED)
find_program(NXNOW_NM NAMES aarch64-linux-gnu-nm REQUIRED)
find_program(NXNOW_STRIP NAMES aarch64-linux-gnu-strip REQUIRED)
set(CMAKE_C_COMPILER "${NXNOW_CC}" CACHE FILEPATH "" FORCE)
set(CMAKE_CXX_COMPILER "${NXNOW_CXX}" CACHE FILEPATH "" FORCE)
set(CMAKE_AR "${NXNOW_AR}" CACHE FILEPATH "" FORCE)
set(CMAKE_RANLIB "${NXNOW_RANLIB}" CACHE FILEPATH "" FORCE)
set(CMAKE_NM "${NXNOW_NM}" CACHE FILEPATH "" FORCE)
set(CMAKE_STRIP "${NXNOW_STRIP}" CACHE FILEPATH "" FORCE)

if (NOT DEFINED NXNOW_LINUX_DEPS)
    set(NXNOW_LINUX_DEPS "$ENV{NXNOW_LINUX_DEPS}" CACHE PATH "NxNow Linux dependency prefix")
endif ()
# try_compile runs the toolchain file in a sub-project without our -D variables;
# forward this one so the C compiler ABI check does not fail on it.
set(CMAKE_TRY_COMPILE_PLATFORM_VARIABLES NXNOW_LINUX_DEPS)
if (NXNOW_LINUX_DEPS)
    set(CMAKE_FIND_ROOT_PATH "${NXNOW_LINUX_DEPS}")
endif ()
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
set(ENV{PKG_CONFIG_LIBDIR} "${NXNOW_LINUX_DEPS}/lib/pkgconfig")
set(ENV{PKG_CONFIG_PATH} "")