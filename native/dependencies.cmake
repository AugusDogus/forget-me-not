# The Windows and macOS packages include static SDL3 and replaceable FFmpeg
# libraries. Linux uses the distribution's packages.
include(FetchContent)
include(ExternalProject)

set(BUILD_SHARED_LIBS OFF)
set(SDL_SHARED OFF)
set(SDL_STATIC ON)
set(SDL_LIBC ON)
set(SDL_TEST_LIBRARY OFF)
set(AURORA_SDL3_LINKAGE static)
FetchContent_Declare(SDL
    URL https://github.com/libsdl-org/SDL/archive/refs/tags/release-3.4.20.tar.gz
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
    set(ffmpeg_options --cc=${CMAKE_C_COMPILER} --cross-prefix=${LLVM_MINGW}/bin/x86_64-w64-mingw32-
        --enable-cross-compile --target-os=mingw64 --arch=x86_64)
    set(ffmpeg_libraries "${ffmpeg}/lib/libavcodec.dll.a" "${ffmpeg}/lib/libavutil.dll.a")
    set(ffmpeg_runtime "${ffmpeg}/bin/avcodec-63.dll" "${ffmpeg}/bin/avutil-61.dll")
else()
    set(ffmpeg_target macos-ffmpeg)
    set(ffmpeg_jobs 4)
    set(ffmpeg_options --target-os=darwin --arch=${mac_arch} --install-name-dir=@rpath
        "--cc=${CMAKE_C_COMPILER} -target ${mac_arch}-apple-macos${CMAKE_OSX_DEPLOYMENT_TARGET} -isysroot ${CMAKE_OSX_SYSROOT}"
        --ar=${CMAKE_AR} --ranlib=${CMAKE_RANLIB})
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
    URL https://ffmpeg.org/releases/ffmpeg-9.0.3.tar.xz
    URL_HASH SHA256=ca9648b3add91f598ae8fecdddc18d8e58adc210efff22fd14a3ed39664aa7da
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE
    CONFIGURE_COMMAND <SOURCE_DIR>/configure --prefix=${ffmpeg} ${ffmpeg_options}
        --disable-everything --enable-decoder=thp,adpcm_thp,adpcm_dtk
        --disable-autodetect --disable-programs --disable-doc --disable-network
        --disable-avdevice --disable-avformat --disable-avfilter --disable-swscale --disable-swresample
        --disable-pthreads --disable-w32threads --disable-asm --disable-debug --disable-stripping
        --enable-shared --disable-static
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
