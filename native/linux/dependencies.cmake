if(CMAKE_SYSTEM_PROCESSOR STREQUAL "aarch64")
    if(AWL_AURORA)
        message(FATAL_ERROR "The Linux ARM64 toolchain supports headless replays only. Configure with -DAWL_AURORA=OFF.")
    endif()
    set(SDL_UNIX_CONSOLE_BUILD ON)
    set(SDL_X11 OFF)
    set(SDL_WAYLAND OFF)
    set(SDL_KMSDRM OFF)
else()
    find_program(AWL_WAYLAND_SCANNER wayland-scanner REQUIRED)
endif()
add_compile_options("-fmacro-prefix-map=${CMAKE_SOURCE_DIR}/=")
include("${CMAKE_CURRENT_LIST_DIR}/../dependencies.cmake")
if(NOT AWL_AURORA)
    return()
endif()

# The compatibility functions in dawn_glibc.c apply to this exact build.
FetchContent_Declare(dawn_prebuilt
    URL https://github.com/encounter/dawn/releases/download/v20260807.225922/dawn-linux-x86_64.tar.gz
    URL_HASH SHA256=2a4523426ab9b3a8970b4e151c3b005304ad37c2c01bcff80c78fffe486fc768
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE)
