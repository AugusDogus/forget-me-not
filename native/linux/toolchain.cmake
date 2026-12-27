# The player targets AlmaLinux 8's glibc, independent of the build host.
# As in Jibolba, use GCC 13's headers and link its C++ runtime privately.
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
# CMake's host compiler probes can otherwise import the host's std.compat.cc.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(CMAKE_CXX_MODULE_STD OFF)
set(AWL_LINUX_SYSROOT "$ENV{AWL_LINUX_SYSROOT}" CACHE PATH "AlmaLinux sysroot for the portable player")
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES AWL_LINUX_SYSROOT)
set(AWL_LINUX_GCC opt/rh/gcc-toolset-13/root/usr)
if(NOT EXISTS "${AWL_LINUX_SYSROOT}/${AWL_LINUX_GCC}/lib/gcc/x86_64-redhat-linux/13/libstdc++.a")
    message(FATAL_ERROR "Missing GCC 13 in ${AWL_LINUX_SYSROOT}. Run tools/package-linux to prepare the sysroot.")
endif()
set(CMAKE_SYSROOT "${AWL_LINUX_SYSROOT}")
set(CMAKE_C_COMPILER clang)
set(CMAKE_CXX_COMPILER clang++)
set(CMAKE_C_COMPILER_TARGET x86_64-linux-gnu)
set(CMAKE_CXX_COMPILER_TARGET x86_64-linux-gnu)
set(CMAKE_C_COMPILER_EXTERNAL_TOOLCHAIN "${CMAKE_SYSROOT}/${AWL_LINUX_GCC}")
set(CMAKE_CXX_COMPILER_EXTERNAL_TOOLCHAIN "${CMAKE_C_COMPILER_EXTERNAL_TOOLCHAIN}")
set(CMAKE_BUILD_RPATH_USE_ORIGIN ON)
# Scene modules still need the Aurora exports in the player's static archives.
foreach(type EXE MODULE SHARED)
    set(CMAKE_${type}_LINKER_FLAGS_INIT
        "-fuse-ld=lld --start-no-unused-arguments -static-libstdc++ -static-libgcc --end-no-unused-arguments -Wl,--exclude-libs=libstdc++.a:libgcc.a:libgcc_eh.a")
endforeach()

# SDL probes desktop libraries here and loads the player's copies at runtime.
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
set(ENV{PKG_CONFIG_PATH} "")
set(ENV{PKG_CONFIG_LIBDIR} "${CMAKE_SYSROOT}/usr/lib64/pkgconfig:${CMAKE_SYSROOT}/usr/share/pkgconfig")
set(ENV{PKG_CONFIG_SYSROOT_DIR} "${CMAKE_SYSROOT}")
