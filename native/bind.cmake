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
