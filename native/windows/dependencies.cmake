set(AWL_WINDOWS_JOBS 4 CACHE STRING "Parallel jobs in Windows dependency builds")
include("${CMAKE_CURRENT_LIST_DIR}/../dependencies.cmake")

if(NOT AWL_AURORA)
    return()
endif()

# Aurora's packaged Windows Dawn uses MSVC. Build the same revision for
# LLVM-MinGW, with the Direct3D 11, Direct3D 12 and Vulkan backends.
set(AWL_WINDOWS_DAWN "$ENV{AWL_WINDOWS_DAWN}" CACHE PATH "Existing MinGW Dawn installation matching Aurora")
set(dawn "${AWL_WINDOWS_DAWN}")
add_library(dawn::webgpu_dawn STATIC IMPORTED GLOBAL)
if(NOT dawn)
    find_program(AWL_PATCH patch REQUIRED)
    set(dawn "${CMAKE_CURRENT_BINARY_DIR}/dawn")
    file(MAKE_DIRECTORY "${dawn}/include")
    ExternalProject_Add(windows-dawn
        URL https://github.com/encounter/dawn/archive/1155e0ed531126f33a1279afa029349651ca1c93.tar.gz
        URL_HASH SHA256=d0d291936d02a56b3b7e92e84e8b8c71db04a9c9e2b3a41cc6d7540cf13b4167
        DOWNLOAD_EXTRACT_TIMESTAMP FALSE
        PATCH_COMMAND "${AWL_PATCH}" -p1 -i "${CMAKE_CURRENT_LIST_DIR}/dawn-mingw.patch"
        CMAKE_ARGS -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=${CMAKE_TOOLCHAIN_FILE}
            -DLLVM_MINGW=${LLVM_MINGW} -DCMAKE_INSTALL_PREFIX=${dawn}
            "-DCMAKE_CXX_FLAGS=-isystem ${CMAKE_CURRENT_LIST_DIR}/include -D_WIN32_WINNT=0x0A00 -DO_NONBLOCK=0"
            -DDAWN_FETCH_DEPENDENCIES=ON -DDAWN_BUILD_MONOLITHIC_LIBRARY=STATIC
            -DDAWN_ENABLE_INSTALL=ON -DDAWN_BUILD_PROTOBUF=OFF -DDAWN_BUILD_SAMPLES=OFF
            -DDAWN_BUILD_TESTS=OFF -DDAWN_USE_GLFW=OFF -DDAWN_USE_WINDOWS_UI=OFF
            -DTINT_BUILD_TESTS=OFF -DTINT_BUILD_CMD_TOOLS=OFF -DTINT_BUILD_GLSL_VALIDATOR=OFF
        BUILD_COMMAND "${CMAKE_COMMAND}" --build <BINARY_DIR> -j ${AWL_WINDOWS_JOBS} --target webgpu_dawn
            COMMAND "${CMAKE_COMMAND}" --install <BINARY_DIR>
            COMMAND "${CMAKE_COMMAND}" -E copy <SOURCE_DIR>/LICENSE "${dawn}/LICENSE"
        BUILD_BYPRODUCTS "${dawn}/lib/libwebgpu_dawn.a"
        INSTALL_COMMAND "")
    add_dependencies(dawn::webgpu_dawn windows-dawn)
endif()
set_target_properties(dawn::webgpu_dawn PROPERTIES
    IMPORTED_LOCATION "${dawn}/lib/libwebgpu_dawn.a"
    INTERFACE_INCLUDE_DIRECTORIES "${dawn}/include"
    INTERFACE_LINK_LIBRARIES "dbghelp;dxguid;user32;advapi32;ole32;cfgmgr32;kernel32;onecore")
set(Dawn_FOUND TRUE)

add_custom_target(windows-dependencies)
add_dependencies(windows-dependencies windows-ffmpeg dawn::webgpu_dawn)

function(awl_aurora_for_mingw)
    awl_windows_notices()
    foreach(target aurora_core aurora_os)
        target_include_directories(${target} BEFORE PRIVATE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/include")
    endforeach()
    # Aurora spells these imports using MSVC library names.
    foreach(property LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
        get_target_property(libraries aurora_core ${property})
        list(TRANSFORM libraries REPLACE "comsuppw[.]lib" "oleaut32")
        list(TRANSFORM libraries REPLACE "DXGI[.]lib" "dxgi")
        list(TRANSFORM libraries REPLACE "(wbemuuid|ntdll)[.]lib" "\\1")
        set_property(TARGET aurora_core PROPERTY ${property} "${libraries}")
    endforeach()
endfunction()

# The archive needs notices from the exact dependencies compiled into this
# build, including any local FetchContent source overrides.
function(awl_windows_notices)
    foreach(package aurora SDL abseil-cpp fmt imgui nlohmann_json tracy xxhash PNG ZLIB Freetype zstd)
        FetchContent_GetProperties(${package} SOURCE_DIR source)
        if(source)
            file(GLOB notices LIST_DIRECTORIES FALSE "${source}/LICENSE*" "${source}/docs/FTL.TXT")
            install(FILES ${notices} DESTINATION licenses/${package} COMPONENT WindowsNotices EXCLUDE_FROM_ALL)
        endif()
    endforeach()
    ExternalProject_Get_Property(windows-ffmpeg SOURCE_DIR)
    install(FILES "${SOURCE_DIR}/COPYING.LGPLv2.1" "${SOURCE_DIR}/LICENSE.md"
        DESTINATION licenses/FFmpeg COMPONENT WindowsNotices EXCLUDE_FROM_ALL)
    install(FILES "${dawn}/LICENSE" DESTINATION licenses/Dawn COMPONENT WindowsNotices EXCLUDE_FROM_ALL)
    install(FILES "${LLVM_MINGW}/LICENSE.TXT" DESTINATION licenses/LLVM-MinGW COMPONENT WindowsNotices EXCLUDE_FROM_ALL)
endfunction()
