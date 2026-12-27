# Desktop packages include static SDL3 and replaceable FFmpeg libraries.
# A regular Linux development build uses the distribution's packages.
include(FetchContent)
include(ExternalProject)
include("${CMAKE_CURRENT_LIST_DIR}/ffmpeg.cmake")

set(BUILD_SHARED_LIBS OFF)
set(SDL_SHARED OFF)
set(SDL_STATIC ON)
set(SDL_LIBC ON)
set(SDL_TEST_LIBRARY OFF)
set(AURORA_SDL3_LINKAGE static)
# Without an explicit revision SDL reads this checkout's Git HEAD and
# regenerates the build on every game commit.
set(sdl_version 3.4.20)
set(SDL_REVISION "SDL-${sdl_version}")
FetchContent_Declare(SDL
    URL https://github.com/libsdl-org/SDL/archive/refs/tags/release-${sdl_version}.tar.gz
    URL_HASH SHA256=5cb56d4223a41283f3c2baf6f1263fba171692409ae405a50417a7c8e7e28deb
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE SYSTEM EXCLUDE_FROM_ALL)
FetchContent_MakeAvailable(SDL)
set(SDL3_FOUND TRUE)

find_program(AWL_MAKE make REQUIRED)
set(ffmpeg "${CMAKE_CURRENT_BINARY_DIR}/ffmpeg")
file(MAKE_DIRECTORY "${ffmpeg}/include")
if(WIN32)
    set(ffmpeg_target windows-ffmpeg)
    set(ffmpeg_jobs "${AWL_WINDOWS_JOBS}")
    set(ffmpeg_toolchain "${LLVM_MINGW}")
    set(ffmpeg_options --cc=toolchain/bin/x86_64-w64-mingw32-clang --cross-prefix=toolchain/bin/x86_64-w64-mingw32-
        --enable-cross-compile --target-os=mingw64 --arch=x86_64)
    set(ffmpeg_libraries "${ffmpeg}/lib/libavcodec.dll.a" "${ffmpeg}/lib/libavutil.dll.a")
    set(ffmpeg_runtime "${ffmpeg}/bin/avcodec-63.dll" "${ffmpeg}/bin/avutil-61.dll")
elseif(ANDROID)
    set(ffmpeg_target android-ffmpeg)
    set(ffmpeg_jobs 1)
    get_filename_component(ffmpeg_toolchain "${CMAKE_C_COMPILER}" DIRECTORY)
    set(ffmpeg_options --target-os=android --arch=aarch64 --enable-cross-compile
        "--cc=toolchain/clang --target=${CMAKE_C_COMPILER_TARGET}"
        "--cxx=toolchain/clang++ --target=${CMAKE_CXX_COMPILER_TARGET}"
        --ar=toolchain/llvm-ar --ranlib=toolchain/llvm-ranlib --nm=toolchain/llvm-nm)
    set(ffmpeg_libraries "${ffmpeg}/lib/libavcodec.so" "${ffmpeg}/lib/libavutil.so")
    set(ffmpeg_runtime ${ffmpeg_libraries})
elseif(AWL_LINUX_SYSROOT)
    set(ffmpeg_target linux-ffmpeg)
    set(AWL_LINUX_JOBS 2 CACHE STRING "Parallel jobs in Linux dependency builds")
    set(ffmpeg_jobs "${AWL_LINUX_JOBS}")
    set(ffmpeg_toolchain "${CMAKE_SYSROOT}")
    if(CMAKE_SYSTEM_PROCESSOR STREQUAL "aarch64")
        set(ffmpeg_options --target-os=linux --arch=aarch64 --enable-cross-compile
            "--cc=clang --target=${CMAKE_C_COMPILER_TARGET} --sysroot=toolchain"
            --ar=${CMAKE_AR} --ranlib=${CMAKE_RANLIB} --nm=${CMAKE_NM} --extra-ldflags=-fuse-ld=lld)
    else()
        set(ffmpeg_options --target-os=linux --arch=x86_64 --enable-cross-compile
            "--cc=clang --sysroot=toolchain --gcc-toolchain=toolchain/${AWL_LINUX_GCC}"
            "--extra-ldflags=-fuse-ld=lld -static-libgcc")
    endif()
    set(ffmpeg_libraries "${ffmpeg}/lib/libavcodec.so.63" "${ffmpeg}/lib/libavutil.so.61")
    set(ffmpeg_runtime ${ffmpeg_libraries})
else()
    set(ffmpeg_target macos-ffmpeg)
    set(AWL_MACOS_JOBS 4 CACHE STRING "Parallel jobs in macOS dependency builds")
    set(ffmpeg_jobs "${AWL_MACOS_JOBS}")
    set(ffmpeg_toolchain "${CMAKE_OSX_SYSROOT}")
    set(ffmpeg_options --target-os=darwin --arch=${mac_arch} --install-name-dir=@rpath
        "--cc=${CMAKE_C_COMPILER} -target ${mac_arch}-apple-macos${CMAKE_OSX_DEPLOYMENT_TARGET} -isysroot toolchain"
        --ar=${CMAKE_AR} --ranlib=${CMAKE_RANLIB} --nm=${CMAKE_NM})
    if(CMAKE_CROSSCOMPILING)
        list(APPEND ffmpeg_options --enable-cross-compile --extra-ldflags=-fuse-ld=lld)
    elseif(NOT mac_arch STREQUAL CMAKE_SYSTEM_PROCESSOR)
        list(APPEND ffmpeg_options --enable-cross-compile)
    endif()
    set(ffmpeg_libraries "${ffmpeg}/lib/libavcodec.63.dylib" "${ffmpeg}/lib/libavutil.61.dylib")
    set(ffmpeg_runtime ${ffmpeg_libraries})
endif()

set(ffmpeg_outputs ${ffmpeg_runtime})
list(TRANSFORM ffmpeg_outputs REPLACE "^.*/" "${CMAKE_BINARY_DIR}/")
ExternalProject_Add(${ffmpeg_target}
    URL "${AWL_FFMPEG_URL}"
    URL_HASH SHA256=${AWL_FFMPEG_SHA256}
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE
    # FFmpeg's configure script and makefiles split paths containing spaces.
    # Use relative paths even for the SDK or toolchain inside the checkout.
    SOURCE_DIR "${ffmpeg}-build/src"
    BINARY_DIR "${ffmpeg}-build"
    CONFIGURE_COMMAND "${CMAKE_COMMAND}" -E create_symlink "${ffmpeg_toolchain}" toolchain
        COMMAND ./src/configure --prefix=../ffmpeg ${ffmpeg_options} ${AWL_FFMPEG_OPTIONS}
    BUILD_COMMAND "${AWL_MAKE}" -j${ffmpeg_jobs} install-libs install-headers
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different ${ffmpeg_runtime} "${CMAKE_BINARY_DIR}"
    BUILD_BYPRODUCTS ${ffmpeg_libraries} ${ffmpeg_outputs}
    INSTALL_COMMAND "")
add_library(PkgConfig::THP INTERFACE IMPORTED GLOBAL)
add_dependencies(PkgConfig::THP ${ffmpeg_target})
target_include_directories(PkgConfig::THP INTERFACE "${ffmpeg}/include")
target_link_libraries(PkgConfig::THP INTERFACE ${ffmpeg_libraries})

# The archive needs notices from the exact dependencies compiled into this
# build, including any local FetchContent source overrides.
function(awl_dependency_notices component)
    set(root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/..")
    install(FILES "${root}/LICENSE" "${root}/THIRD_PARTY.md" DESTINATION . COMPONENT ${component} EXCLUDE_FROM_ALL)
    file(GLOB library_licenses "${root}/libs/*/LICENSE*" "${root}/libs/*/THIRD_PARTY_NOTICES.md")
    foreach(license IN LISTS library_licenses)
        cmake_path(GET license PARENT_PATH directory)
        cmake_path(GET directory FILENAME library)
        install(FILES "${license}" DESTINATION licenses/${library} COMPONENT ${component} EXCLUDE_FROM_ALL)
    endforeach()

    foreach(package aurora SDL abseil-cpp fmt imgui nlohmann_json tracy xxhash PNG ZLIB Freetype zstd)
        FetchContent_GetProperties(${package} SOURCE_DIR source)
        if(source)
            file(GLOB notices LIST_DIRECTORIES FALSE "${source}/LICENSE*" "${source}/docs/FTL.TXT")
            install(FILES ${notices} DESTINATION licenses/${package} COMPONENT ${component} EXCLUDE_FROM_ALL)
        endif()
    endforeach()
    ExternalProject_Get_Property(${ffmpeg_target} SOURCE_DIR)
    install(FILES "${SOURCE_DIR}/COPYING.LGPLv2.1" "${SOURCE_DIR}/LICENSE.md"
        DESTINATION licenses/FFmpeg COMPONENT ${component} EXCLUDE_FROM_ALL)
endfunction()
