# macOS

The player targets macOS 13 and later with Metal. Use your own US revision 0
disc image (`GYWEE9`). The app contains no game data.

## Build on a Mac

Use Xcode 16 or newer with its command line tools, CMake 3.25+, Ninja,
LLVM (`llvm-cxxfilt`), Cargo and Python 3.10+. With Homebrew, run
`brew install cmake ninja llvm rust python`. The first build downloads
the graphics and audio dependencies. Run these commands from the repository
root.

```sh
tools/mac
build/mac-$(uname -m)/Forget-Me-Not.app/Contents/MacOS/hmawl --iso "/path/to/Harvest Moon.rvz"
```

ISO files also work. See the [native guide](../README.md) for controls,
saves and replay options.

Run `tools/mac --universal` to build both Apple Silicon and Intel into
`build/mac-universal/Forget-Me-Not.app`. Each architecture has its own
build directory. Set `JOBS` to change the default of four build jobs.

The app is ad hoc signed for local use. Keep the whole bundle together.
The launcher loads its FFmpeg decoders from `Contents/Frameworks`, and
licenses are under `Contents/Resources`.

## Check the player

```sh
tools/mac --universal --check "/path/to/Harvest Moon.iso"
```

This checks the signatures, runs the scene module test and replays the new
game and title movie on the host architecture. The replays use offscreen
Metal, temporary cards and a private cache. The check requires
`sandbox-exec` and blocks window, audio and controller access.

## Cross-compile from Linux

Install Clang and LLVM (including LLD, `llvm-lipo`, `llvm-otool` and
`llvm-install-name-tool`), Make, CMake, Ninja, Cargo, Python and
[`rcodesign`](https://github.com/indygreg/apple-platform-rs/tree/main/apple-codesign).
Point `SDKROOT` at your local macOS SDK.

```sh
SDKROOT=/path/to/MacOSX.sdk tools/mac --universal
```

Omit `--universal` for Apple Silicon alone. The cross-build checks the
architectures, library dependencies and runtime search paths. Running the
player and verifying its signature with Apple's tools require a Mac.
