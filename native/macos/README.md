# macOS

The player targets macOS 13 and later with Metal. Use your own US revision 0
disc image (`GYWEE9`). The app contains no game data.

## Build on a Mac

Use Xcode 16 or newer with its command line tools, CMake 3.25+, Ninja,
LLVM (`llvm-cxxfilt`), patch, Cargo and Python 3.10+. With Homebrew, run
`brew install cmake ninja llvm rust python`. The first build downloads
the graphics and audio dependencies. Run these commands from the repository
root.

```sh
tools/mac
open "build/mac-$(uname -m)/Forget-Me-Not.app"
```

Put your ISO or RVZ beside the app, or choose it when prompted. The player
remembers a selected image. To choose another, run
`open "build/mac-$(uname -m)/Forget-Me-Not.app" --args --choose-disc` after
quitting the game.

The default save directory is `~/Library/Application Support/Forget-Me-Not`.
An absolute `XDG_DATA_HOME` overrides it with `$XDG_DATA_HOME/forget-me-not`.
See the [native guide](../README.md) for controls, saves and replay options.

Run `tools/mac --universal` to build both Apple Silicon and Intel into
`build/mac-universal/Forget-Me-Not.app`. Each architecture has its own
build directory. Set `JOBS` to change the default of four build jobs.

The app is ad hoc signed for local use. Keep the whole bundle together.
The launcher loads its FFmpeg decoders from `Contents/Frameworks`. Alongside
the licenses, `Contents/Resources/initial_pipeline_cache.db` contains the
startup graphics settings generated from the [pipeline list](../tools/pipelines.txt).
SDL uses this resource directory by default. The launcher still looks for
discs beside the app. Aurora compiles pipelines for the local GPU and stores
the writable cache under `~/Library/Caches/Forget-Me-Not` by default.

## Archive an existing Universal app

From the repository root, run

```sh
python3 -B -m native.macos.archive
```

This writes `build/mac-universal/Forget-Me-Not-macos-universal.zip` and
prints its SHA-256 digest. It reads the existing app without rebuilding
or signing it. Keep discs, saves and other local files outside the app.
The ZIP stores fixed timestamps, Unix modes and relative link targets.

The command uses `unzip` to compare the extracted app with the original
before replacing any previous ZIP. It checks both architectures, decoder
dependencies and signed resources. It verifies the startup database against
the pipeline list and rejects runtime caches. On a Mac it runs
`codesign --verify --strict --deep`. On Linux it uses LLVM and `rcodesign`
to check the ad hoc code and resource hashes. Apple's signature check
still requires a Mac.

## Check the player

```sh
tools/mac --universal --check "/path/to/Harvest Moon.iso"
```

This checks the signatures, runs the scene module test and replays the new
game and title movie on the host architecture. The replays use offscreen
Metal, temporary cards and a private cache. The check requires
`sandbox-exec` and blocks window, audio and controller access.

## Cross-compile from Linux

Install Clang and LLVM (including LLD, `llvm-lipo`, `llvm-otool`,
`llvm-strip` and `llvm-install-name-tool`), Make, CMake, Ninja, patch, Cargo, Python and
[`rcodesign`](https://github.com/indygreg/apple-platform-rs/tree/main/apple-codesign).
Point `SDKROOT` at your local macOS SDK.

```sh
SDKROOT=/path/to/MacOSX.sdk tools/mac --universal
```

Omit `--universal` for Apple Silicon alone. The cross-build checks the
generated scene bindings, architectures, library dependencies and runtime
search paths. Running the player and verifying its signature with Apple's
tools require a Mac.
