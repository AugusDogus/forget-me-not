# Linux builds

For a single executable, see the [AppImage guide](APPIMAGE.md).

## Play the x86-64 archive

Use a system with glibc 2.28 or newer and a Vulkan graphics driver.
Extract the entire folder and run `hmawl`. Choose your own complete US
revision 0 GameCube image (GYWEE9) or place `game.iso` or `game.rvz` beside
the executable. Keep the three scene libraries and the `lib` folder in place.
Keep `initial_pipeline_cache.db` beside the player to prepare the title
screen graphics during startup.

To add the game to your applications menu, run `./AppRun --add-to-menu`
in the extracted folder. Repeat after moving the folder. Use
`./AppRun --remove-from-menu` to remove the shortcut and icon. Neither
command touches saved games.

See the [native guide](../README.md) for controls and saves. Back up
`GYWEE9.awlcard` before changing versions.

## Build and check the archive

On Linux x86-64, install Clang and LLVM (including LLD, llvm-nm,
llvm-cxxfilt, llvm-objcopy and llvm-strip), CMake 3.25 or newer, Ninja,
GNU Make, Cargo, Python 3.10 or newer, pkg-config, wayland-scanner,
awk, patch, GNU tar, readelf and patchelf. From the repository root, run

```sh
tools/package-linux --check "/path/to/Harvest Moon.iso"
```

The first build downloads the dependencies and prepares a private
[AlmaLinux sysroot](packages.txt) under `build/`. It verifies each RPM
before extracting its files. It runs no package scripts and needs no root
access. Set `JOBS` to change the default of two parallel build jobs.

The player builds under `build/linux-portable/`. The packager checks SDL's
desktop drivers, scene imports, library dependencies and the glibc version
of each binary. With `--check`, it extracts the archive, tests startup with
the glibc 2.28 loader and replays the opening offscreen using a read-only
ISO copy and a temporary card. Omit `--check` and the path to package
without a disc. The archive contains no disc image or saves.

The output is `build/Forget-Me-Not-linux-x86_64.tar.gz`. To package an
existing development build, run `tools/package-linux build/linux`. This
requires FFmpeg 9 and produces an archive for systems with compatible
libraries. Both commands replace the same archive after successful checks.

## Cross-check headless replays on Linux ARM64

Use a Debian 13 ARM64 sysroot with the dynamic loader, libc6-dev,
linux-libc-dev, libgcc-14-dev and libstdc++-14-dev. The host needs
Clang, LLVM with LLD, CMake 3.25+, Ninja, GNU Make, Cargo, Python 3.10+,
pkg-config and QEMU user mode. Clang builds the game, SDL and FFmpeg
for ARM64. The binder and Python tests run on the host.

```sh
export AWL_LINUX_SYSROOT=/path/to/arm64-sysroot
cmake -S . -B build/linux-arm64 -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE=native/linux/arm64.cmake -DCMAKE_BUILD_TYPE=Release \
    -DAWL_AURORA=OFF -DAWL_NOD=OFF
cmake --build build/linux-arm64 --target hmawl

cat > build/linux-arm64/run-qemu <<'SH'
#!/bin/sh
exec qemu-aarch64 -L "$AWL_LINUX_SYSROOT" -E LD_BIND_NOW=1 "$(dirname "$0")/hmawl" "$@"
SH
chmod +x build/linux-arm64/run-qemu
python3 -B native/tests/portability.py build/linux-arm64/run-qemu orig/GYWEE9/game.iso
```

Repeat the last command with a headless x86-64 executable in place of
`run-qemu`. The [farm replay](../README.md#test-without-a-window)
prints six hashes covering 22,156 frames and three saves. All six
should match. This build uses ISO input and checks GX commands
without a window.
