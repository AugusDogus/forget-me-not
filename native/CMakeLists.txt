cmake_minimum_required(VERSION 3.22)
if(CMAKE_HOST_APPLE AND NOT CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET 13.0 CACHE STRING "Oldest macOS version")
    set(CMAKE_OSX_SYSROOT macosx CACHE STRING "macOS SDK")
endif()
project(hmawl LANGUAGES C CXX)
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8 OR NOT (WIN32 OR APPLE OR ANDROID OR CMAKE_SYSTEM_NAME STREQUAL "Linux")
   OR NOT CMAKE_CXX_COMPILER_ID MATCHES "^(Apple)?Clang$" OR NOT CMAKE_C_COMPILER_ID MATCHES "^(Apple)?Clang$")
    message(FATAL_ERROR "Use 64-bit Clang for Linux, macOS, Windows or Android arm64-v8a.")
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(root "${CMAKE_CURRENT_SOURCE_DIR}/..")
set(sdk "${root}/libs/ttyd/libs/dolsdk2004")
find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
if(ANDROID)
    if(NOT CMAKE_ANDROID_ARCH_ABI STREQUAL "arm64-v8a")
        message(FATAL_ERROR "The Android compile check requires -DANDROID_ABI=arm64-v8a.")
    endif()
    option(AWL_ANDROID_HEADLESS "Link the Android replay runner and static scenes" OFF)
    if(AWL_ANDROID_HEADLESS)
        set(AWL_AURORA OFF)
        set(AWL_STATIC_MODULES ON)
        include(android/dependencies.cmake)
    endif()
elseif(WIN32)
    include(windows/dependencies.cmake)
elseif(APPLE)
    include(macos/deps.cmake)
elseif(AWL_LINUX_SYSROOT)
    include(linux/dependencies.cmake)
else()
    find_package(SDL3 CONFIG REQUIRED)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(THP REQUIRED IMPORTED_TARGET libavcodec libavutil)
endif()
option(AWL_SANITIZE "Instrument native memory accesses and undefined behavior" OFF)

file(GLOB_RECURSE manifests CONFIGURE_DEPENDS "${root}/config/GYWEE9/methods/*.json")
file(GLOB_RECURSE splits CONFIGURE_DEPENDS "${root}/config/GYWEE9/*splits.txt")
file(GLOB_RECURSE sources CONFIGURE_DEPENDS "${root}/src/*.cpp" "${root}/src/*.c")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS tools/units.py ${manifests} ${splits})
execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/units.py"
                OUTPUT_FILE "${CMAKE_CURRENT_BINARY_DIR}/units.cmake" COMMAND_ERROR_IS_FATAL ANY)
include("${CMAKE_CURRENT_BINARY_DIR}/units.cmake")

if(NOT ANDROID OR AWL_ANDROID_HEADLESS)
    include(CTest)
    include(aurora.cmake)
endif()
add_compile_definitions(AWL_HOST=1)
include_directories("${root}/include" "${CMAKE_CURRENT_SOURCE_DIR}")
include_directories(SYSTEM "${sdk}/include" "${sdk}/src")
add_compile_options(-fno-strict-aliasing -fwrapv -ffp-contract=off -ffunction-sections -fdata-sections)
if(WIN32)
    # The original game expects the packed bit fields used by PowerPC EABI.
    add_compile_options(-mno-ms-bitfields)
endif()
if(NOT APPLE)
    add_link_options(-fuse-ld=lld -Wl,--gc-sections)
endif()
if(AWL_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
    add_link_options(-fsanitize=address,undefined)
endif()

foreach(image game wlp0 wlp1 wlp2)
    add_library(${image}-objects OBJECT ${${image}_sources})
    if(NOT image STREQUAL "game")
        string(TOUPPER "${image}" module)
        target_compile_definitions(${image}-objects PRIVATE AWL_${module}=1)
    endif()
    set_target_properties(${image}-objects PROPERTIES CXX_STANDARD 98 C_STANDARD 11 POSITION_INDEPENDENT_CODE ON)
    target_include_directories(${image}-objects PRIVATE sdk/math_game)
    target_compile_options(${image}-objects PRIVATE
        -include${CMAKE_CURRENT_SOURCE_DIR}/sdk/compiler.h -include${CMAKE_CURRENT_SOURCE_DIR}/sdk/math_game.h
        -falign-functions=4 -fkeep-static-consts -fno-delete-null-pointer-checks -ftrivial-auto-var-init=zero -funsigned-char
        -Werror=return-type -Werror=int-to-pointer-cast -Werror=int-to-void-pointer-cast
        -Werror=int-conversion -Werror=class-varargs -Wno-switch -Wno-return-type-c-linkage
        "$<$<COMPILE_LANGUAGE:CXX>:-fno-rtti;-fno-exceptions;-fno-threadsafe-statics;-fno-strict-return;-fwritable-strings;-Wno-c++11-extensions>")
    file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${image}.objects"
         CONTENT "$<JOIN:$<TARGET_OBJECTS:${image}-objects>,\n>\n")
endforeach()
set_source_files_properties("${root}/src/game/Main.cpp" PROPERTIES COMPILE_DEFINITIONS main=awl_main)
# Keep installation paths out of __FILE__ in packaged game diagnostics.
get_filename_component(source_root "${root}" ABSOLUTE)
set_source_files_properties("${root}/src/game/methods/Logic800D45D0.cpp"
                            "${root}/src/game/methods/Logic800D4FF4.cpp"
                            "${root}/src/wlp1/methods/Logic00013E3C.cpp"
    PROPERTIES COMPILE_OPTIONS "-fmacro-prefix-map=${source_root}/=")

# Keep the four-image Android compile check independent of host tools and multimedia libraries.
if(ANDROID AND NOT AWL_ANDROID_HEADLESS)
    return()
endif()

set(kernels "${sdk}/src/mtx/quat.c" "${root}/libs/doshin/src/charPipeline/skinning/SKNControl.c")
set_source_files_properties(${kernels} PROPERTIES LANGUAGE CXX)
set_source_files_properties("${sdk}/src/mtx/quat.c" PROPERTIES
    INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/sdk/math_game"
    COMPILE_OPTIONS "-include${CMAKE_CURRENT_SOURCE_DIR}/sdk/math_game.h")
set_source_files_properties(sdk/mtx.cpp PROPERTIES INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/sdk/math")
set_source_files_properties(sdk/math.cpp PROPERTIES
    INCLUDE_DIRECTORIES "${root}/libs/fzero/include;${CMAKE_CURRENT_SOURCE_DIR}/sdk/math")
include(nod.cmake)
file(GLOB platform CONFIGURE_DEPENDS sdk/*.cpp data/*.cpp)
add_library(awl-platform OBJECT ${platform} button_pictures.cpp disc.cpp disc_image.cpp hints.cpp input.cpp launch.cpp
            options.cpp options_draw.cpp settings.cpp tape.cpp
            "${sdk}/src/support/List.c" "${root}/src/sdk/Arc.cpp" ${kernels})
awl_enable_aurora(awl-platform)
target_link_libraries(awl-platform PUBLIC PkgConfig::THP SDL3::SDL3 ${CMAKE_DL_LIBS})
if(AWL_NOD)
    target_link_libraries(awl-platform PUBLIC awl-nod)
    set_source_files_properties(disc_image.cpp launch.cpp PROPERTIES COMPILE_DEFINITIONS AWL_NOD=1)
endif()
include(sdk/musyx.cmake)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/sdk/hsd.cmake")
    include(sdk/hsd.cmake)
endif()
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/sdk/particles.cmake")
    include(sdk/particles.cmake)
endif()

include(bind.cmake)
awl_prepare_pipelines(hmawl)
if(WIN32)
    target_link_options(hmawl PRIVATE -municode)
    add_custom_command(OUTPUT "${out}/player-icon.obj"
        COMMAND "${CMAKE_RC_COMPILER}" -I "${root}/assets" -O coff
                -i "${CMAKE_CURRENT_SOURCE_DIR}/windows/player.rc" -o "${out}/player-icon.obj"
        DEPENDS windows/player.rc "${root}/assets/Forget-Me-Not.ico" VERBATIM)
    target_sources(hmawl PRIVATE "${out}/player-icon.obj")
endif()
if(AWL_AURORA)
    target_compile_definitions(hmawl PRIVATE AWL_AURORA=1)
endif()

if(APPLE)
    include(macos/app.cmake)
elseif(AWL_LINUX_SYSROOT AND AWL_AURORA)
    include(linux/app.cmake)
endif()
if(BUILD_TESTING)
    add_test(NAME diary COMMAND "${Python3_EXECUTABLE}" -B -m unittest discover -s native/diary -t .
             WORKING_DIRECTORY "${root}")
    if(AWL_STATIC_MODULES)
        include(tests/static.cmake)
    elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        # The component tests link individual functions out of ELF files.
        include(tests/tests.cmake)
    endif()
endif()
