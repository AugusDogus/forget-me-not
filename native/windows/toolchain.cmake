# Clang's MinGW target keeps the Itanium C++ names used by the game binder.
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(LLVM_MINGW "$ENV{LLVM_MINGW}" CACHE PATH "Unpacked LLVM-MinGW UCRT distribution")
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES LLVM_MINGW)
if(NOT LLVM_MINGW AND CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_HOST_SYSTEM_PROCESSOR STREQUAL "x86_64")
    set(release llvm-mingw-20261215-ucrt-ubuntu-22.04-x86_64)
    message(STATUS "Downloading LLVM-MinGW for Windows x64")
    file(DOWNLOAD "https://github.com/mstorsjo/llvm-mingw/releases/download/20261215/${release}.tar.xz"
        "${CMAKE_BINARY_DIR}/${release}.tar.xz" TLS_VERIFY ON INACTIVITY_TIMEOUT 60
        EXPECTED_HASH SHA256=7f4e94c4c3a22644d55d161c15c3c0cb4aae2373a83af87e460bb8c0af7058be)
    file(ARCHIVE_EXTRACT INPUT "${CMAKE_BINARY_DIR}/${release}.tar.xz" DESTINATION "${CMAKE_BINARY_DIR}")
    set(LLVM_MINGW "${CMAKE_BINARY_DIR}/${release}" CACHE PATH "Unpacked LLVM-MinGW UCRT distribution" FORCE)
endif()
set(llvm_prefix "${LLVM_MINGW}/bin/x86_64-w64-mingw32")
if(NOT EXISTS "${llvm_prefix}-clang")
    message(FATAL_ERROR "Set LLVM_MINGW to an unpacked UCRT release from https://github.com/mstorsjo/llvm-mingw/releases.")
endif()
set(CMAKE_C_COMPILER "${llvm_prefix}-clang")
set(CMAKE_CXX_COMPILER "${llvm_prefix}-clang++")
set(CMAKE_RC_COMPILER "${llvm_prefix}-windres")
# Link libc++ and the compiler runtime into the executable.
set(CMAKE_EXE_LINKER_FLAGS_INIT "-static")

# Run build tools on the host and resolve libraries only in the target sysroot.
set(CMAKE_FIND_ROOT_PATH "${LLVM_MINGW}/x86_64-w64-mingw32")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
set(CMAKE_DISABLE_FIND_PACKAGE_PkgConfig ON)
