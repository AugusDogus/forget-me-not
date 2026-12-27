# Keep the prebuilt renderer's compatibility functions local to the player.
target_sources(awl-platform PRIVATE linux/dawn_glibc.c)
set_source_files_properties(linux/dawn_glibc.c PROPERTIES COMPILE_OPTIONS -fvisibility=hidden)

awl_dependency_notices(LinuxNotices)
if(AWL_NOD)
    install(FILES "${CMAKE_CURRENT_LIST_DIR}/../nod-LICENSE" DESTINATION licenses/nod RENAME LICENSE-MIT
        COMPONENT LinuxNotices EXCLUDE_FROM_ALL)
endif()
file(DOWNLOAD "https://raw.githubusercontent.com/encounter/dawn/${AURORA_DAWN_REF}/LICENSE"
    "${CMAKE_CURRENT_BINARY_DIR}/Dawn/LICENSE"
    EXPECTED_HASH SHA256=0493f897193af1796d5054659f45ec7d4c5af648fa67a99f01d30e55cc805abc TLS_VERIFY ON)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/Dawn/LICENSE" DESTINATION licenses/Dawn COMPONENT LinuxNotices EXCLUDE_FROM_ALL)
install(FILES "${CMAKE_SYSROOT}/usr/share/licenses/libgcc/COPYING.RUNTIME"
    "${CMAKE_SYSROOT}/usr/share/licenses/libgcc/COPYING3" DESTINATION licenses/GCC COMPONENT LinuxNotices EXCLUDE_FROM_ALL)
install(FILES "${CMAKE_CURRENT_LIST_DIR}/../ffmpeg.cmake" DESTINATION licenses/FFmpeg COMPONENT LinuxNotices EXCLUDE_FROM_ALL)
