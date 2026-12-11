# Linux build of NxNow, for handhelds such as KNULLI on the RK3566.
# Same application code as the phones (cmake/mobile.cmake): Borealis on SDL3
# and OpenGL ES 3, video drawn by GLVideoRenderer, audio and the microphone
# through SDL3 and libopus. The differences from the mobile targets are:
# - SDL3 and the other C libraries come prebuilt (NXNOW_LINUX_DEPS);
# - there is no libromfs generator, so the resources/ tree is copied next to
#   the built binary instead of embedded in it (mobile_platform.cpp reads it
#   through SDL_GetBasePath()).

# Platform setup. The mobile builds do this in cmake/mobile-toolchain.cmake,
# which is included before project(); there is no Linux toolchain file, so the
# equivalent is done here. Borealis has no PLATFORM_LINUX, so its SDL3 desktop
# path is selected.
get_filename_component(BOREALIS_LIBRARY "${CMAKE_CURRENT_LIST_DIR}/../extern/borealis/library" ABSOLUTE)
include("${BOREALIS_LIBRARY}/cmake/commonOption.cmake")

set(NXNOW_LINUX_DEPS "" CACHE PATH "Prefix with the static Linux libraries (SDL3, FFmpeg, mbedtls, ...)")
if (NOT EXISTS "${NXNOW_LINUX_DEPS}/lib/libavcodec.a")
    message(FATAL_ERROR "Set NXNOW_LINUX_DEPS to the prefix with the Linux libraries "
        "(it must contain lib/libavcodec.a).")
endif ()

set(PLATFORM_DESKTOP ON CACHE BOOL "Borealis SDL3 desktop platform" FORCE)
set(USE_SDL3 ON CACHE BOOL "SDL3 window, input and audio" FORCE)
set(USE_GLES3 ON CACHE BOOL "OpenGL ES 3.0" FORCE)
set(BRLS_UNITY_BUILD OFF CACHE BOOL "Disable Borealis unity builds" FORCE)
include("${BOREALIS_LIBRARY}/cmake/toolchain.cmake")

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# SDL3, prebuilt as a shared library. Declared before Borealis, which builds
# its bundled copy only while no SDL3::SDL3 target exists.
add_library(SDL3::SDL3 SHARED IMPORTED)
set_target_properties(SDL3::SDL3 PROPERTIES
    IMPORTED_LOCATION "${NXNOW_LINUX_DEPS}/lib/libSDL3.so"
    INTERFACE_INCLUDE_DIRECTORIES "${NXNOW_LINUX_DEPS}/include")
# NxNow keeps its own main (SDL_MAIN_HANDLED), so only SDL3 itself is linked;
# the target exists for callers that expect the usual SDL3 pair.
add_library(SDL3::SDL3main INTERFACE IMPORTED)
set_target_properties(SDL3::SDL3main PROPERTIES INTERFACE_LINK_LIBRARIES SDL3::SDL3)

# Resources load as ../resources/ because the app enters its data folder at
# start-up, as on the phones; this keeps Borealis's own resource lookups working.
set(BRLS_RESOURCES_DIR ".." CACHE STRING "Borealis resources directory" FORCE)

add_subdirectory(extern/borealis/library)

# libpeer (WebRTC), compiled directly against the prebuilt mbedtls, libsrtp,
# usrsctp and cJSON, as on the phones. CONFIG_AUDIO_DURATION=10: 10 ms
# microphone packets.
include(extern/libpeer/third_party/coreHTTP/httpFilePaths.cmake)
include(extern/libpeer/third_party/coreMQTT/mqttFilePaths.cmake)
file(GLOB NXNOW_PEER_SOURCES CONFIGURE_DEPENDS extern/libpeer/src/*.c)
add_library(peer STATIC ${NXNOW_PEER_SOURCES} ${HTTP_SOURCES} ${MQTT_SOURCES} ${MQTT_SERIALIZER_SOURCES})
target_include_directories(peer
    PUBLIC
        extern/libpeer/src
        "${NXNOW_LINUX_DEPS}/include"
        "${NXNOW_LINUX_DEPS}/include/cjson"
    PRIVATE
        ${HTTP_INCLUDE_PUBLIC_DIRS}
        ${MQTT_INCLUDE_PUBLIC_DIRS})
target_compile_definitions(peer PRIVATE
    CONFIG_USE_USRSCTP=1
    CONFIG_AUDIO_DURATION=10
    # Lost video packets: the GeForce NOW clients' request policy and wait.
    PEER_VIDEO_NACK_TRACKER=1
    RTP_REORDER_MAX_HOLD_MS=52
    # Room for a picture plus a retransmission at high bitrates, and an
    # SRTP replay window as deep, so retransmitted packets are accepted.
    RTP_REORDER_WINDOW=1024
    RTP_REORDER_MAX_HOLD_PACKETS=768
    PEER_SRTP_REPLAY_WINDOW=2048
    PEER_LARGE_UDP_RECEIVE_BUFFER=1
    HTTP_DO_NOT_USE_CUSTOM_CONFIG
    MQTT_DO_NOT_USE_CUSTOM_CONFIG)
target_compile_options(peer PRIVATE -Wno-unused-parameter -Wno-sign-compare)
target_link_libraries(peer PUBLIC
    "${NXNOW_LINUX_DEPS}/lib/libsrtp2.a"
    "${NXNOW_LINUX_DEPS}/lib/libusrsctp.a"
    "${NXNOW_LINUX_DEPS}/lib/libmbedtls.a"
    "${NXNOW_LINUX_DEPS}/lib/libmbedx509.a"
    "${NXNOW_LINUX_DEPS}/lib/libmbedcrypto.a"
    "${NXNOW_LINUX_DEPS}/lib/libcjson.a")

file(GLOB_RECURSE NXNOW_SOURCES CONFIGURE_DEPENDS app/src/*.cpp app/src/*.c)
# Switch-only: Deko3D and Vulkan renderers, libnx shims, FFmpeg's dav1d stubs.
# Android-only: the MediaCodec decoder. iOS-only: the UIKit video textures.
list(FILTER NXNOW_SOURCES EXCLUDE REGEX "/app/src/stream/(deko3d|vulkan)/")
list(FILTER NXNOW_SOURCES EXCLUDE REGEX "/app/src/stream/android/")
list(FILTER NXNOW_SOURCES EXCLUDE REGEX "/app/src/platform/ios_video_textures\\.cpp$")
list(FILTER NXNOW_SOURCES EXCLUDE REGEX "/app/src/(switch_wrapper_compat\\.c|stream/ffmpeg/dav1d_stubs\\.c)$")

add_executable(NxNow ${NXNOW_SOURCES})
set_target_properties(NxNow PROPERTIES OUTPUT_NAME NxNow)

# No libromfs generator for the handheld: the resources ship next to the
# binary instead. The Mozilla CA list is injected as certs/cacert.pem exactly
# as the mobile build does (mbedtls cannot read the system store, and
# http_client loads certs/cacert.pem from the resources).
file(GLOB NXNOW_CA_BUNDLES "${CMAKE_SOURCE_DIR}/third_party/mobile/cacert-*.pem")
list(SORT NXNOW_CA_BUNDLES)
if (NXNOW_CA_BUNDLES)
    list(GET NXNOW_CA_BUNDLES -1 NXNOW_CA_BUNDLE)
endif ()
add_custom_command(TARGET NxNow POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/resources"
        "$<TARGET_FILE_DIR:NxNow>/resources")
if (NXNOW_CA_BUNDLES)
    add_custom_command(TARGET NxNow POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:NxNow>/resources/certs"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${NXNOW_CA_BUNDLE}"
            "$<TARGET_FILE_DIR:NxNow>/resources/certs/cacert.pem")
endif ()

target_include_directories(NxNow PRIVATE
    app/src
    "${CMAKE_SOURCE_DIR}/extern/borealis/library/lib/extern/glfw/deps"
    "${NXNOW_LINUX_DEPS}/include"
    "${NXNOW_LINUX_DEPS}/include/opus"
    "${NXNOW_LINUX_DEPS}/include/cjson")

target_compile_definitions(NxNow PRIVATE
    NXNOW_MOBILE
    NXNOW_LINUX
    USE_GL_RENDERER
    SDL_MAIN_HANDLED
    HAS_SOCKLEN_T=1
    NXNOW_APP_VERSION="${NXNOW_VERSION}")

target_compile_options(NxNow PRIVATE
    -Wall
    -Wextra
    -Wno-unused-parameter
    -ffunction-sections
    -fdata-sections)

target_link_libraries(NxNow PRIVATE
    borealis
    peer
    "${NXNOW_LINUX_DEPS}/lib/libcurl.a"
    "${NXNOW_LINUX_DEPS}/lib/libjansson.a"
    "${NXNOW_LINUX_DEPS}/lib/libopus.a"
    "${NXNOW_LINUX_DEPS}/lib/libavcodec.a"
    "${NXNOW_LINUX_DEPS}/lib/libswresample.a"
    "${NXNOW_LINUX_DEPS}/lib/libavutil.a"
    "${NXNOW_LINUX_DEPS}/lib/libdrm.so"
    "${NXNOW_LINUX_DEPS}/lib/libudev.so"
    "${NXNOW_LINUX_DEPS}/lib/libmbedtls.a"
    "${NXNOW_LINUX_DEPS}/lib/libmbedx509.a"
    "${NXNOW_LINUX_DEPS}/lib/libmbedcrypto.a"
    "${NXNOW_LINUX_DEPS}/lib/libsrtp2.a"
    "${NXNOW_LINUX_DEPS}/lib/libusrsctp.a"
    "${NXNOW_LINUX_DEPS}/lib/libcjson.a"
    SDL3::SDL3
    "${NXNOW_LINUX_DEPS}/lib/libGLESv2.so"
    "${NXNOW_LINUX_DEPS}/lib/libEGL.so"
    dl
    m
    pthread)

target_link_options(NxNow PRIVATE -Wl,--gc-sections -Wl,--allow-shlib-undefined)
