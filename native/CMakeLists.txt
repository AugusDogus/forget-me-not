cmake_minimum_required(VERSION 3.22)
project(hmawl LANGUAGES C CXX)
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8 OR NOT CMAKE_SYSTEM_NAME STREQUAL "Linux"
   OR NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang" OR NOT CMAKE_C_COMPILER_ID STREQUAL "Clang")
    message(FATAL_ERROR "Use CC=clang CXX=clang++ on 64-bit Linux.")
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(root "${CMAKE_CURRENT_SOURCE_DIR}/..")
set(sdk "${root}/libs/ttyd/libs/dolsdk2004")
find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
find_package(OpenSSL REQUIRED COMPONENTS Crypto)
find_package(SDL3 CONFIG REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(THP REQUIRED IMPORTED_TARGET libavcodec libavutil)
include(CTest)
option(AWL_SANITIZE "Instrument native memory accesses and undefined behavior" OFF)

file(GLOB_RECURSE manifests CONFIGURE_DEPENDS "${root}/config/GYWEE9/methods/*.json")
file(GLOB_RECURSE splits CONFIGURE_DEPENDS "${root}/config/GYWEE9/*splits.txt")
file(GLOB_RECURSE sources CONFIGURE_DEPENDS "${root}/src/*.cpp" "${root}/src/*.c")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS tools/units.py ${manifests} ${splits})
execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/units.py"
                OUTPUT_FILE "${CMAKE_CURRENT_BINARY_DIR}/units.cmake" COMMAND_ERROR_IS_FATAL ANY)
include("${CMAKE_CURRENT_BINARY_DIR}/units.cmake")

include(aurora.cmake)
add_compile_definitions(AWL_HOST=1)
include_directories("${root}/include" "${CMAKE_CURRENT_SOURCE_DIR}")
include_directories(SYSTEM "${sdk}/include" "${sdk}/src")
add_compile_options(-fno-strict-aliasing -fwrapv -ffp-contract=off -ffunction-sections -fdata-sections)
add_link_options(-fuse-ld=lld -Wl,--gc-sections)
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

set(kernels "${sdk}/src/mtx/quat.c" "${root}/libs/doshin/src/charPipeline/skinning/SKNControl.c")
set_source_files_properties(${kernels} PROPERTIES LANGUAGE CXX)
set_source_files_properties("${sdk}/src/mtx/quat.c" PROPERTIES
    INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/sdk/math_game"
    COMPILE_OPTIONS "-include${CMAKE_CURRENT_SOURCE_DIR}/sdk/math_game.h")
set_source_files_properties(sdk/mtx.cpp PROPERTIES INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/sdk/math")
set_source_files_properties(sdk/math.cpp PROPERTIES
    INCLUDE_DIRECTORIES "${root}/libs/fzero/include;${CMAKE_CURRENT_SOURCE_DIR}/sdk/math")
file(GLOB platform CONFIGURE_DEPENDS sdk/*.cpp data/*.cpp)
add_library(awl-platform OBJECT ${platform} disc.cpp input.cpp tape.cpp "${sdk}/src/support/List.c" "${root}/src/sdk/Arc.cpp" ${kernels})
awl_enable_aurora(awl-platform)
target_link_libraries(awl-platform PUBLIC OpenSSL::Crypto PkgConfig::THP SDL3::SDL3 ${CMAKE_DL_LIBS})
include(sdk/musyx.cmake)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/sdk/hsd.cmake")
    include(sdk/hsd.cmake)
endif()
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/sdk/particles.cmake")
    include(sdk/particles.cmake)
endif()

include(bind.cmake)
if(AWL_AURORA)
    target_compile_definitions(hmawl PRIVATE AWL_AURORA=1)
endif()

if(BUILD_TESTING)
    include(tests/tests.cmake)
endif()
