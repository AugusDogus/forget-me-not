# Windows x64

## Play

Extract the entire ZIP on Windows 10 or later. Keep the DLLs beside
`hmawl.exe`. Use a current graphics driver with Direct3D or Vulkan support.

Double-click `hmawl.exe` and select your own full US revision 0 GameCube
disc image (GYWEE9). You can also put `game.iso` or `game.rvz` beside
the executable. Run `hmawl.exe --choose-disc` to change the remembered
image. The player checks the complete disc before starting.
The ZIP contains no disc image or saves.

Use a gamepad or the [keyboard controls](../README.md#controls).
Press Esc for options, F9 to compare original and enhanced graphics and
F11 or Alt+Enter for fullscreen. Save at the diary beside
the bed. Both entries live in `%APPDATA%\forget-me-not\GYWEE9.awlcard`.
Back up that file before changing versions.

## Cross-build on Linux x86-64

Install CMake 3.25 or newer, Ninja, Python 3.10 or newer, Git, GNU Make,
patch, a host C compiler and current stable Rust with Cargo. From the
repository root, run

```sh
rustup target add x86_64-pc-windows-gnullvm
./build-windows.sh
```

The first build downloads LLVM-MinGW UCRT and builds SDL3, FFmpeg, nod,
Dawn and Aurora. It can take a while. Set `JOBS` to change the default
of four parallel jobs. Set `LLVM_MINGW` before the first configuration
to reuse an unpacked LLVM-MinGW release.

The ZIP is `build/windows/Forget-Me-Not-windows-x86_64.zip`.
The unstripped `build/windows/hmawl.exe` retains console diagnostics.
The game and scene modules link into that executable. The movie decoders
and packed disc reader remain separate DLLs. Packaging checks their
imports and includes their license notices. The build also checks the bound
scene signatures and dialogue calls on the host without a disc or Wine.

For an ISO-only build without a Rust Windows target, pass `-DAWL_NOD=OFF`
when configuring. Cargo is still needed for the host demangler.

```sh
cmake -S . -B build/windows -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE="$PWD/native/windows/toolchain.cmake" -DAWL_NOD=OFF
./build-windows.sh
```

## Check the ZIP under Wine

With Wine and Xvfb installed, run

```sh
python3 native/windows/test_wine.py "/path/to/Harvest Moon.iso"
```

This extracts the package into a temporary directory, starts a private
Wine prefix and runs the new-game, opening and title movie checks with
disposable cards. Use the same command with an RVZ to test packed reads.
