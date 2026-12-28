if(CMAKE_CROSSCOMPILING)
    # Linux LLVM ships no Darwin compiler-rt. SDL and Dawn use its macOS
    # version checks. Aurora also dispatches on CPU features on Intel Macs.
    set(runtime "${CMAKE_CURRENT_BINARY_DIR}/compiler-rt")
    set(llvm https://raw.githubusercontent.com/llvm/llvm-project/llvmorg-23.1.7/compiler-rt)
    file(DOWNLOAD "${llvm}/lib/builtins/os_version_check.c" "${runtime}/os_version_check.c"
        EXPECTED_HASH SHA256=37accdfb259f9228c1e5049e8bc3dcc2c996fa17c7fda542eed977237af71a9e)
    target_sources(awl-platform PRIVATE "${runtime}/os_version_check.c")
    if(mac_arch STREQUAL "x86_64")
        file(DOWNLOAD "${llvm}/lib/builtins/cpu_model/x86.c" "${runtime}/x86.c"
            EXPECTED_HASH SHA256=2f4ae90693c03fd5d0741d2b8b68edac5fed132a6fc6990ec540b0e1499e87ed)
        file(DOWNLOAD "${llvm}/lib/builtins/cpu_model/cpu_model.h" "${runtime}/cpu_model.h"
            EXPECTED_HASH SHA256=0b2f65e64cca9bf4287eec344c6802cdf850c6d6c48fb4c1a7bdd787974af733)
        target_sources(awl-platform PRIVATE "${runtime}/x86.c")
    endif()
    file(DOWNLOAD "${llvm}/LICENSE.TXT" "${runtime}/LICENSE.TXT"
        EXPECTED_HASH SHA256=1a8f1058753f1ba890de984e48f0242a3a5c29a6a8f2ed9fd813f36985387e8d)
    install(FILES "${runtime}/LICENSE.TXT" DESTINATION licenses/compiler-rt COMPONENT MacResources EXCLUDE_FROM_ALL)
endif()

if(NOT AWL_AURORA)
    return()
endif()
# Aurora's std::jthread uses the experimental libc++ headers in Xcode 16.
foreach(target aurora_core aurora_gx)
    target_compile_options(${target} PRIVATE "$<$<COMPILE_LANGUAGE:CXX,OBJCXX>:-fexperimental-library>")
endforeach()

install(FILES "${root}/assets/Forget-Me-Not.icns" DESTINATION . COMPONENT MacResources EXCLUDE_FROM_ALL)
# Verify the generated seed before signing, including when packaging an existing build.
string(CONFIGURE [=[
    execute_process(COMMAND "@Python3_EXECUTABLE@" -B "@CMAKE_CURRENT_LIST_DIR@/../tools/pipelines.py"
        stage "$<TARGET_FILE_DIR:hmawl>" "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}" COMMAND_ERROR_IS_FATAL ANY)
]=] stage_pipelines @ONLY)
install(CODE "${stage_pipelines}" COMPONENT MacResources EXCLUDE_FROM_ALL)
awl_dependency_notices(MacResources)
if(AWL_NOD)
    install(FILES "${CMAKE_CURRENT_LIST_DIR}/../nod-LICENSE" DESTINATION licenses/nod RENAME LICENSE-MIT
        COMPONENT MacResources EXCLUDE_FROM_ALL)
endif()
# The prebuilt Dawn archive only includes the headers and library.
file(DOWNLOAD "https://raw.githubusercontent.com/encounter/dawn/${AURORA_DAWN_REF}/LICENSE"
    "${CMAKE_CURRENT_BINARY_DIR}/Dawn/LICENSE"
    EXPECTED_HASH SHA256=0493f897193af1796d5054659f45ec7d4c5af648fa67a99f01d30e55cc805abc)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/Dawn/LICENSE" DESTINATION licenses/Dawn COMPONENT MacResources EXCLUDE_FROM_ALL)

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${root}/VERSION")
file(STRINGS "${root}/VERSION" AWL_VERSION LIMIT_COUNT 1)
configure_file("${CMAKE_CURRENT_LIST_DIR}/Info.plist.in" "${CMAKE_BINARY_DIR}/Info.plist" @ONLY)
add_custom_target(app
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/package.py" "${CMAKE_BINARY_DIR}"
    DEPENDS hmawl VERBATIM)
