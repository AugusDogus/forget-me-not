enable_language(OBJC OBJCXX)
set(mac_arch "${CMAKE_OSX_ARCHITECTURES}")
if(NOT mac_arch)
    set(mac_arch "${CMAKE_SYSTEM_PROCESSOR}")
endif()
if(NOT mac_arch MATCHES "^(arm64|x86_64)$")
    message(FATAL_ERROR "Build one Mac architecture at a time. Set CMAKE_OSX_ARCHITECTURES to arm64 or x86_64.")
endif()
# Locate host tools before excluding package-manager libraries. Homebrew's
# LLVM is keg-only, so llvm-cxxfilt is normally absent from PATH.
if(CMAKE_HOST_APPLE)
    find_program(CARGO cargo HINTS "$ENV{HOME}/.cargo/bin" REQUIRED)
    find_program(tool_llvm-cxxfilt llvm-cxxfilt HINTS "$ENV{HOMEBREW_PREFIX}/opt/llvm/bin"
        /opt/homebrew/opt/llvm/bin /usr/local/opt/llvm/bin)
    if(NOT tool_llvm-cxxfilt)
        message(FATAL_ERROR "The game binder needs llvm-cxxfilt. Install LLVM with 'brew install llvm' or add its bin directory to PATH.")
    endif()
endif()
# Keep the build and app independent of Homebrew and MacPorts libraries.
list(APPEND CMAKE_IGNORE_PREFIX_PATH /usr/local /opt/homebrew /opt/local)
set(CMAKE_DISABLE_FIND_PACKAGE_PkgConfig ON)
set(CMAKE_BUILD_WITH_INSTALL_RPATH ON)
set(CMAKE_INSTALL_RPATH "@executable_path/../Frameworks;@executable_path")
include("${CMAKE_CURRENT_LIST_DIR}/../dependencies.cmake")
