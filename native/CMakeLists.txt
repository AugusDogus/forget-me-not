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

find_program(CARGO cargo REQUIRED)
foreach(tool clang ld.lld llvm-nm llvm-objcopy llvm-cxxfilt)
    find_program(tool_${tool} ${tool} REQUIRED)
endforeach()

set(out "${CMAKE_CURRENT_BINARY_DIR}")
set(cw "${out}/tools/release/awl-cw")
add_custom_command(OUTPUT "${cw}"
    COMMAND "${CARGO}" build --locked --release --manifest-path "${CMAKE_CURRENT_SOURCE_DIR}/tools/cw/Cargo.toml"
            --target-dir "${out}/tools"
    DEPENDS tools/cw/Cargo.toml tools/cw/Cargo.lock tools/cw/main.rs VERBATIM)
file(GLOB bindings CONFIGURE_DEPENDS tools/*.bindings)
set(images "${out}/game.o" "${out}/wlp0.o" "${out}/wlp1.o" "${out}/wlp2.o")
add_custom_command(OUTPUT ${images}
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/bind.py" "${out}" --cw "${cw}"
    DEPENDS "${cw}" tools/units.py tools/bind.py tools/thunks.py tools/bindings.txt ${bindings}
            ${manifests} ${splits} ${out}/game.objects ${out}/wlp0.objects ${out}/wlp1.objects ${out}/wlp2.objects
            $<TARGET_OBJECTS:game-objects> $<TARGET_OBJECTS:wlp0-objects>
            $<TARGET_OBJECTS:wlp1-objects> $<TARGET_OBJECTS:wlp2-objects>
    VERBATIM)
add_custom_target(awl-bind DEPENDS ${images})
set_source_files_properties(${images} PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
# The console REL import tables for modules 0 and 1 both name module 2.
foreach(image wlp2 wlp0 wlp1)
    if(image STREQUAL "wlp2")
        add_library(wlp2 SHARED "${out}/wlp2.o")
        set(symbols wlp2.exports)
    else()
        add_library(${image} MODULE "${out}/${image}.o")
        target_link_libraries(${image} PRIVATE wlp2)
        set_target_properties(${image} PROPERTIES BUILD_RPATH_USE_ORIGIN TRUE)
        set(symbols modules.exports)
    endif()
    add_dependencies(${image} awl-bind)
    set_target_properties(${image} PROPERTIES LINKER_LANGUAGE CXX
        LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/sdk/${symbols}")
    target_link_options(${image} PRIVATE -Wl,-Bsymbolic,-z,lazy
        "-Wl,--version-script=${CMAKE_CURRENT_SOURCE_DIR}/sdk/${symbols}")
endforeach()

set(exports "${out}/scene.exports")
add_custom_command(OUTPUT "${exports}"
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/imports.py" "${exports}"
            $<TARGET_FILE:wlp0> $<TARGET_FILE:wlp1> $<TARGET_FILE:wlp2>
    DEPENDS wlp0 wlp1 wlp2 tools/imports.py VERBATIM)
add_executable(hmawl main.cpp trace.cpp "${out}/game.o" "${exports}")
add_dependencies(hmawl awl-bind)
target_link_libraries(hmawl PRIVATE awl-platform)
target_link_options(hmawl PRIVATE "-Wl,--export-dynamic-symbol-list=${exports}")
set_property(TARGET hmawl APPEND PROPERTY LINK_DEPENDS "${exports}")
if(AWL_AURORA)
    target_compile_definitions(hmawl PRIVATE AWL_AURORA=1)
endif()

if(BUILD_TESTING)
    include(tests/tests.cmake)
endif()
