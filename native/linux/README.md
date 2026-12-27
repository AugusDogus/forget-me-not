# Linux x86-64 archive

## Play

Use a system with glibc 2.28 or newer and a Vulkan graphics driver.
Extract the entire folder and run `hmawl`. Choose your own complete US
revision 0 GameCube image (GYWEE9) or place `game.iso` or `game.rvz` beside
the executable. Keep the three scene libraries and the `lib` folder in place.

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
