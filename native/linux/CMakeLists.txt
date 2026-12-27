cmake_minimum_required(VERSION 3.25)
project(ForgetMeNotLinuxPackage LANGUAGES NONE)

# The developer build uses the distribution FFmpeg. Build only the three
# disc decoders for shipping, with the same release and flags as Mac/Windows.
include(ExternalProject)
include(../ffmpeg.cmake)
find_program(AWL_MAKE make REQUIRED)
ExternalProject_Add(linux-ffmpeg
    URL "${AWL_FFMPEG_URL}"
    URL_HASH SHA256=${AWL_FFMPEG_SHA256}
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE
    SOURCE_DIR "${CMAKE_BINARY_DIR}/decoder/src"
    BINARY_DIR "${CMAKE_BINARY_DIR}/decoder"
    CONFIGURE_COMMAND ./src/configure --cc=clang --prefix=../ffmpeg ${AWL_FFMPEG_OPTIONS}
    BUILD_COMMAND "${AWL_MAKE}" -j4 install-libs
    INSTALL_COMMAND "")

# The prebuilt Dawn archive contains the library and headers only.
file(DOWNLOAD "https://raw.githubusercontent.com/encounter/dawn/${AURORA_DAWN_REF}/LICENSE"
    "${CMAKE_BINARY_DIR}/Dawn/LICENSE"
    EXPECTED_HASH SHA256=0493f897193af1796d5054659f45ec7d4c5af648fa67a99f01d30e55cc805abc
    TLS_VERIFY ON)
