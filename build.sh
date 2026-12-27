#!/bin/sh
set -eu

case ${1:-} in
    -h|--help)
        echo "Usage: $0 [game.iso]"
        echo "Build GYWEE9 revision 0 from the given ISO or orig/GYWEE9/game.iso."
        echo "Set JOBS to change the number of parallel build jobs (default 6)."
        exit 0
        ;;
esac

root=$(dirname "$0")
python3 "$root/tools/setup_disc.py" "$@"
cd "$root"
python3 configure.py
exec ninja -j "${JOBS:-6}"
