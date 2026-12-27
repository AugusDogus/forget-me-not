# Build nod's C API for the same UCRT toolchain as the launcher. Upstream's
# Windows binary requires the separate Visual C++ redistributable.
function(awl_windows_nod)
    find_program(CARGO cargo REQUIRED)
    find_program(RUSTC rustc REQUIRED)
    set(target x86_64-pc-windows-gnullvm)
    execute_process(COMMAND "${RUSTC}" --target "${target}" --print target-libdir
        OUTPUT_VARIABLE rust_lib OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
    file(GLOB std "${rust_lib}/libstd-*.rlib")
    if(NOT std)
        message(FATAL_ERROR "RVZ support needs the Rust standard library for ${target}. "
            "Run 'rustup target add ${target}' and configure again, or use -DAWL_NOD=OFF for ISO only.")
    endif()

    include(FetchContent)
    FetchContent_Declare(awl_nod
        URL "https://github.com/encounter/nod/archive/refs/tags/${AWL_NOD_VERSION}.tar.gz"
        URL_HASH SHA256=e696c90d37cbf9f1daf9edafca021c2a4006a9b9d7261af6f573f602522aa5cc
        DOWNLOAD_EXTRACT_TIMESTAMP FALSE SOURCE_SUBDIR nod-ffi)
    FetchContent_MakeAvailable(awl_nod)
    # Rust panic diagnostics otherwise embed the developer's registry path.
    set(cargo_home "$ENV{CARGO_HOME}")
    if(NOT cargo_home)
        set(cargo_home "$ENV{HOME}/.cargo")
    endif()
    set(out "${CMAKE_CURRENT_BINARY_DIR}/nod")
    set(lib "${out}/${target}/release")
    set(dll "${CMAKE_BINARY_DIR}/nod.dll")
    add_custom_command(OUTPUT "${dll}" "${lib}/libnod.dll.a"
        COMMAND "${CMAKE_COMMAND}" -E env
            "CC_x86_64_pc_windows_gnullvm=${CMAKE_C_COMPILER}"
            "AR_x86_64_pc_windows_gnullvm=${CMAKE_AR}"
            "CARGO_TARGET_X86_64_PC_WINDOWS_GNULLVM_LINKER=${CMAKE_C_COMPILER}"
            "CARGO_ENCODED_RUSTFLAGS=--remap-path-prefix=${cargo_home}/registry/src=registry"
            "${CARGO}" rustc --locked --release -j "${AWL_WINDOWS_JOBS}" --crate-type cdylib
            --target "${target}" --target-dir "${out}" --manifest-path "${awl_nod_SOURCE_DIR}/nod-ffi/Cargo.toml"
            --no-default-features --features compress-bzip2-static,compress-lzma-static,compress-zlib-static,compress-zstd-static,threading
            -- -C target-feature=+crt-static
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${lib}/nod.dll" "${dll}"
        DEPENDS "${awl_nod_SOURCE_DIR}/Cargo.lock" "${awl_nod_SOURCE_DIR}/nod-ffi/Cargo.toml" VERBATIM)
    add_custom_target(windows-nod DEPENDS "${dll}" "${lib}/libnod.dll.a")
    add_library(awl-nod SHARED IMPORTED GLOBAL)
    set_target_properties(awl-nod PROPERTIES IMPORTED_LOCATION "${dll}" IMPORTED_IMPLIB "${lib}/libnod.dll.a"
        INTERFACE_INCLUDE_DIRECTORIES "${awl_nod_SOURCE_DIR}/nod-ffi/include")
    add_dependencies(awl-nod windows-nod)
    if(TARGET windows-dependencies)
        add_dependencies(windows-dependencies windows-nod)
    endif()
    install(FILES "${awl_nod_SOURCE_DIR}/LICENSE-MIT" "${awl_nod_SOURCE_DIR}/LICENSE-APACHE"
        DESTINATION licenses/nod COMPONENT WindowsNotices EXCLUDE_FROM_ALL)
endfunction()
