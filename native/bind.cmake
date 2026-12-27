find_program(CARGO cargo REQUIRED)
get_filename_component(compiler_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
find_program(tool_llvm-cxxfilt llvm-cxxfilt HINTS "${compiler_bin}" REQUIRED)
if(WIN32 OR APPLE)
    set(AWL_STATIC_MODULES ON)
endif()
if(AWL_STATIC_MODULES)
    # COFF and Mach-O lack ELF's objcopy visibility and partial link support.
    # Keep all three Android scenes inside the runner to avoid runtime module searches.
    # Bind Clang IR before lowering it to the target's native object format.
    foreach(image game wlp0 wlp1 wlp2)
        target_compile_options(${image}-objects PRIVATE -S -emit-llvm -Wno-unused-command-line-argument)
        if(ANDROID)
            # NDK release builds include debug metadata in the IR by default.
            target_compile_options(${image}-objects PRIVATE -g0)
        endif()
        if(NOT image STREQUAL "game")
            target_compile_options(${image}-objects PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:-fno-use-cxa-atexit>")
        endif()
    endforeach()
    if(APPLE AND mac_arch STREQUAL "arm64")
        # Darwin ARM64 chooses a different vtable owner for out-of-line
        # inline destructors. Preserve Clang's native vtable layout until
        # the binder can connect the methods recovered as C functions.
        set_property(SOURCE "${root}/src/game/EventCommands.cpp"
            "${root}/src/game/methods/Logic8001715C.cpp"
            "${root}/src/game/methods/Logic801057D0.cpp"
            "${root}/src/game/methods/Logic80184ADC.cpp"
            APPEND PROPERTY COMPILE_OPTIONS -fforce-emit-vtables -Xclang -disable-llvm-passes)
    endif()
    target_compile_definitions(awl-platform PRIVATE AWL_STATIC_MODULES=1)
    set(bind_flags --compiler "${CMAKE_CXX_COMPILER}")
    set(launcher main.cpp trace.cpp)
    if(WIN32)
        # The COFF linker requires even unused symbols to resolve. Gather
        # the host's references before compiling the reachable game code.
        find_program(tool_llvm-nm llvm-nm HINTS "${compiler_bin}" REQUIRED)
        add_library(awl-launcher OBJECT ${launcher})
        target_link_libraries(awl-launcher PRIVATE awl-platform)
        awl_enable_aurora(awl-launcher)
        set(launcher "$<TARGET_OBJECTS:awl-launcher>")
        set(host_objects "$<TARGET_OBJECTS:awl-platform>" "${launcher}")
        set(host "${CMAKE_CURRENT_BINARY_DIR}/host.objects")
        file(GENERATE OUTPUT "${host}" CONTENT "\"$<JOIN:${host_objects},\"\n\">\"\n")
        list(APPEND bind_flags --coff-nm "${tool_llvm-nm}")
        set(bind_inputs tools/coff.py "${host}" ${host_objects})
    endif()
    set(image_ext rsp)
else()
    foreach(tool clang ld.lld llvm-nm llvm-objcopy)
        find_program(tool_${tool} ${tool} REQUIRED)
    endforeach()
    if(CMAKE_C_COMPILER_TARGET)
        set(bind_flags --target "${CMAKE_C_COMPILER_TARGET}")
    endif()
    set(image_ext o)
endif()

set(out "${CMAKE_CURRENT_BINARY_DIR}")
set(cw "${out}/tools/release/awl-cw")
if(CMAKE_HOST_WIN32)
    string(APPEND cw ".exe")
endif()
add_custom_command(OUTPUT "${cw}"
    COMMAND "${CARGO}" build --locked --release --manifest-path "${CMAKE_CURRENT_SOURCE_DIR}/tools/cw/Cargo.toml"
            --target-dir "${out}/tools"
    DEPENDS tools/cw/Cargo.toml tools/cw/Cargo.lock tools/cw/main.rs VERBATIM)
file(GLOB bindings CONFIGURE_DEPENDS tools/*.bindings)
set(images)
foreach(image game wlp0 wlp1 wlp2)
    list(APPEND images "${out}/${image}.${image_ext}")
endforeach()
add_custom_command(OUTPUT ${images}
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/bind.py" "${out}" --cw "${cw}"
            --cxxfilt "${tool_llvm-cxxfilt}" ${bind_flags}
    DEPENDS "${cw}" tools/units.py tools/bind.py tools/static_images.py tools/thunks.py tools/bindings.txt sdk/wlp2.exports
            ${bindings} ${bind_inputs}
            ${manifests} ${splits} ${out}/game.objects ${out}/wlp0.objects ${out}/wlp1.objects ${out}/wlp2.objects
            $<TARGET_OBJECTS:game-objects> $<TARGET_OBJECTS:wlp0-objects>
            $<TARGET_OBJECTS:wlp1-objects> $<TARGET_OBJECTS:wlp2-objects>
    VERBATIM)
add_custom_target(awl-bind DEPENDS ${images})
if(AWL_STATIC_MODULES)
    function(awl_link_static_images target)
        add_dependencies(${target} awl-bind)
        target_link_libraries(${target} PRIVATE awl-platform)
        if(APPLE)
            target_link_options(${target} PRIVATE -Wl,-dead_strip)
        endif()
        foreach(image IN LISTS images)
            target_link_options(${target} PRIVATE "-Wl,@${image}")
        endforeach()
        set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS ${images})
    endfunction()

    add_executable(hmawl ${launcher})
    awl_link_static_images(hmawl)
    return()
endif()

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
