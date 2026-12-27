cmake_minimum_required(VERSION 3.25)
if(CMAKE_HOST_APPLE AND NOT CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET 13.0 CACHE STRING "Oldest macOS version")
    set(CMAKE_OSX_SYSROOT macosx CACHE STRING "macOS SDK")
endif()
project(ForgetMeNot LANGUAGES C CXX)

# The standalone project builds a playable client by default. Configuring the
# native subdirectory directly still supports fast headless development.
option(AWL_AURORA "Render the game's GX command stream with Aurora" ON)
option(BUILD_TESTING "Build the host and disc tests" OFF)
if(BUILD_TESTING)
    enable_testing()
endif()

# The launcher and module tests load the three scene libraries from $ORIGIN.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
add_subdirectory(native)
