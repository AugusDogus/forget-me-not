#!/bin/sh
set -eu

usage() {
    echo "Usage: $0 [game.iso]"
    echo "Cross-build the Windows x64 player and a ZIP without game data."
    echo "An optional US revision 0 ISO is verified and linked in place."
    echo "RVZ support requires rustup target add x86_64-pc-windows-gnullvm."
    echo "Set LLVM_MINGW for a local UCRT toolchain, or JOBS for parallelism (default 4)."
}

case ${1:-} in
    -h|--help) usage; exit 0 ;;
esac
if [ "$#" -gt 1 ]; then
    usage >&2
    exit 2
fi

root=$(dirname "$0")
if [ "$#" -eq 1 ]; then
    python3 "$root/tools/setup_disc.py" --link-only -- "$1"
fi
cd "$root"
jobs=${JOBS:-4}
case $jobs in
    0*|*[!0-9]*) echo "JOBS must be a positive whole number." >&2; exit 2 ;;
esac
export CMAKE_BUILD_PARALLEL_LEVEL="$jobs" CARGO_BUILD_JOBS="$jobs"
cmake -S . -B build/windows -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE="$PWD/native/windows/toolchain.cmake" -DAWL_AURORA=ON \
    -DBUILD_TESTING=ON -DAWL_WINDOWS_JOBS="$jobs"
# The dependency builds each run their own parallel build system.
cmake --build build/windows --target windows-dependencies -j 1
cmake --build build/windows --target awl-tests -j "$jobs"
# Both tests read bound LLVM IR on the host. No Wine or disc is needed.
ctest --test-dir build/windows -R '^static-(bindings|abi)$' --no-tests=error --output-on-failure
python3 native/windows/package.py build/windows
