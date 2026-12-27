find_program(AWL_WAYLAND_SCANNER wayland-scanner REQUIRED)
add_compile_options("-fmacro-prefix-map=${CMAKE_SOURCE_DIR}/=")
include("${CMAKE_CURRENT_LIST_DIR}/../dependencies.cmake")

# The compatibility functions in dawn_glibc.c apply to this exact build.
FetchContent_Declare(dawn_prebuilt
    URL https://github.com/encounter/dawn/releases/download/v20260807.225922/dawn-linux-x86_64.tar.gz
    URL_HASH SHA256=2a4523426ab9b3a8970b4e151c3b005304ad37c2c01bcff80c78fffe486fc768
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE)
