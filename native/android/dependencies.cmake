# CMake must not import the build host's standard library modules.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(CMAKE_CXX_MODULE_STD OFF)

# Reuse the pinned SDL library and disc decoders, without building SDL's Java archive.
set(SDL_ANDROID_JAR OFF)
include("${CMAKE_CURRENT_LIST_DIR}/../dependencies.cmake")

# Bionic has ucontext_t for signals, but no functions for switching stacks.
FetchContent_Declare(minicoro
    URL https://raw.githubusercontent.com/edubart/minicoro/02dad0f8b7cbb12fe6e216ae7a76db15ca55cd7b/minicoro.h
    URL_HASH SHA256=c4205e8db0a95456dfde9f73f071609c6d2cad2ebfd1d74ed0a9254f121caa2f
    DOWNLOAD_NO_EXTRACT TRUE)
FetchContent_MakeAvailable(minicoro)
set_source_files_properties(sdk/os.cpp PROPERTIES INCLUDE_DIRECTORIES "${minicoro_SOURCE_DIR}")
