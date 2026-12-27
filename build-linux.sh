#!/bin/sh
set -eu

usage() {
    echo "Usage: $0 [game.iso]"
    echo "Build Forget-Me-Not for Linux. An optional US revision 0 ISO is verified and linked in place."
    echo "Set JOBS to change the number of parallel build jobs (default 6)."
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
CC=clang CXX=clang++ cmake -S . -B build/linux -G Ninja \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo -DAWL_AURORA=ON
cmake --build build/linux --target hmawl -j "${JOBS:-6}"

if [ -f orig/GYWEE9/game.iso ]; then
    echo "From $(pwd), run build/linux/hmawl"
else
    echo "Run build/linux/hmawl --iso '/path/to/Harvest Moon.iso' to play."
fi
