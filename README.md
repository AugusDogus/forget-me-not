<p align="center"><img src="assets/banner.jpg" alt="Harvest Moon: A Wonderful Life above Forget-Me-Not Valley"></p>

# Forget-Me-Not

[![Linux](https://img.shields.io/badge/Linux-x86__64-35745e)](native/README.md)
[![GameCube](https://img.shields.io/badge/GameCube-100%25%20matching-486a98)](docs/code_map.md#what-matches)
[![License](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE)

A native Linux port of *Harvest Moon: A Wonderful Life* for GameCube. Forget-Me-Not is a separate fork of the [matching decompilation](https://github.com/AugusDogus/hmawl). The game runs its own [main loop](src/game/Main.cpp), scene modules, dialogue scripts and drawing code. Aurora renders its GameCube graphics commands and SDL3 handles controllers and sound.

> [!IMPORTANT]
> You need your own US revision 0 disc image (`GYWEE9`) to play. The game, disc image, movies and sound data are not included. The launcher reads the ISO in place and checks it before starting.

**Playable, still in development.** You can start a new farm, use the diary, grow and sell produce, raise animals and start a family. Some events and minigames are still being checked. Keep a backup of your saves. The matching badge covers the GameCube build only.

## Play on Linux

Install Clang and LLVM tools (LLD, llvm-nm, llvm-cxxfilt and llvm-objcopy), CMake 3.25+, Ninja, Cargo, Python 3.10+, pkg-config and the development packages for SDL3, OpenSSL, libpng, libavcodec and libavutil. Use a Vulkan-capable driver. The first build downloads Aurora, its graphics dependencies and the Rust demangler.

From this directory, run the following commands. Replace the quoted ISO path with your own.

```sh
CC=clang CXX=clang++ cmake -S . -B build/linux -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build/linux --target hmawl -j 6
build/linux/hmawl --iso "/path/to/Harvest Moon.iso" --card "${XDG_DATA_HOME:-$HOME/.local/share}/forget-me-not"
```

You can put the ISO at `orig/GYWEE9/game.iso` and omit `--iso`. Keep the three `libwlp*.so` files beside the executable. The game loads them as you move between scenes.

**Start with a gamepad or keyboard.** Move with WASD, press Space to confirm and Shift to cancel. X opens the shortcut menu, Q and E change categories, and Enter presses Start. See [all controls](native/README.md#controls).

**Save from the diary by the bed.** Creating a file at New Game prepares the card. The first diary entry records your progress. Use the same `--card` directory next time and choose Continue. Omitting `--card` simulates an empty slot. The port stores its two diary entries together in `GYWEE9.awlcard`, separate from Dolphin cards.

To skip the introduction on a test farm, follow [Start on the first morning](native/README.md#start-on-the-first-morning). It uses recorded controller inputs to create a save from scratch.

## How it works

- [Native guide](native/README.md) covers saves, input recordings, the headless build and tests.
- [Dolphin comparisons](native/reference/README.md) check the same controller input against the original game one frame at a time.
- [Code map](docs/code_map.md) shows where the farm, valley, menus and engine live. [How the game runs](docs/how_the_game_runs.md) follows a frame, a resident's schedule and a trip to the memory card.
- [Contributing](docs/contributing.md) covers comparing changes with the original GameCube binaries.

## GameCube build

The same source can still build the US disc's main executable and all three loadable modules byte for byte. This optional check uses [uv](https://docs.astral.sh/uv/) on x86-64 Linux.

```sh
uv run ./build.sh "/path/to/Harvest Moon.iso"
```

Look for `4 files OK`. After source changes, run `uv run ninja`. The [expected hashes](config/GYWEE9/build.sha1) come from the original release.

## Credits

Based on [hmawl](https://github.com/AugusDogus/hmawl), including research by [ChrisNonyminus](https://github.com/ChrisNonyminus/hmawl) and [AWL-Native](https://github.com/meiameiameia/AWL-Native). The native platform draws on the approach used for [Tak 2](https://github.com/AugusDogus/tak2), [Aurora](https://github.com/encounter/aurora) and [AxioDL's MusyX](https://github.com/AxioDL/musyx). See [prior work and licenses](THIRD_PARTY.md) for the full list.

The project's own code is licensed under [GPL-3.0](LICENSE). Third-party code keeps its original licenses. The game and title artwork belong to their respective rights holders. This project is unaffiliated with them.
