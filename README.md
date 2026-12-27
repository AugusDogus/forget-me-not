<p align="center"><img src="assets/banner.jpg" alt="Harvest Moon: A Wonderful Life above Forget-Me-Not Valley"></p>

# Forget-Me-Not

[![Linux](https://img.shields.io/badge/Linux-x86__64-35745e)](native/README.md)
[![GameCube](https://img.shields.io/badge/GameCube-100%25%20matching-486a98)](docs/code_map.md#what-matches)
[![License](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE)

A native Linux port of *Harvest Moon: A Wonderful Life* for GameCube. Forget-Me-Not is a separate fork of the [matching decompilation](https://github.com/AugusDogus/hmawl). The game runs its own [main loop](src/game/Main.cpp), scene modules, dialogue scripts and drawing code. Aurora renders its GameCube graphics commands and SDL3 handles controllers and sound.

> [!IMPORTANT]
> You need your own US revision 0 disc image (`GYWEE9`) to play. The game, disc image, movies and sound data are not included. The launcher reads the ISO in place and checks it before starting.

**Playable, still in development.** A controller replay has gone from a blank memory card through all six chapters, the credits and back to the title screen. Separate tests cover growing crops, raising animals, shipping milk, fishing, excavation and all three minigames. These are selected routes through the game. Keep a backup of your saves. The matching badge covers the GameCube build only.

## Play on Linux

Install Clang and LLVM tools (LLD, llvm-nm, llvm-cxxfilt and llvm-objcopy), CMake 3.25+, Ninja, Cargo, Python 3.10+, pkg-config and the development packages for SDL3, OpenSSL, libpng, libavcodec and libavutil. Use a Vulkan-capable driver. The first build downloads Aurora, its graphics dependencies and the Rust demangler.

From this directory, run the following commands. Replace the quoted ISO path with your own.

```sh
./build-linux.sh "/path/to/Harvest Moon.iso"
build/linux/hmawl
```

The script checks your disc, links it at `orig/GYWEE9/game.iso` and builds the game. Run `./build-linux.sh` again to rebuild. You can also pass `--iso PATH` directly to the game. Keep the three `libwlp*.so` files beside the executable. The game loads them as you move between scenes.

**Start with a gamepad or keyboard.** On the title screen, use W and S to choose New Game or Continue. Press Space to confirm and Shift to cancel. Move with WASD. X opens the shortcut menu, Q and E change categories, and Enter presses Start. F11 toggles fullscreen. See [all controls](native/README.md#controls).

**Save from the diary by the bed.** Creating a file at New Game prepares the card. The first diary entry records your progress. Choose Continue next time. Both diary entries live in `~/.local/share/forget-me-not/GYWEE9.awlcard` (under `$XDG_DATA_HOME` if set). To use another card, pass `--card DIRECTORY`. Keep native saves separate from Dolphin cards.

To skip the introduction on a test farm, follow [Start on the first morning](native/README.md#start-on-the-first-morning). It uses recorded controller inputs to create a separate save from scratch.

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
