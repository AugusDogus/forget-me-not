<p align="center"><img src="assets/banner.jpg" alt="Harvest Moon: A Wonderful Life above Forget-Me-Not Valley"></p>

# Forget-Me-Not

[![Check](https://github.com/AugusDogus/forget-me-not/actions/workflows/check.yml/badge.svg)](https://github.com/AugusDogus/forget-me-not/actions/workflows/check.yml)
[![Latest release](https://img.shields.io/github/v/release/AugusDogus/forget-me-not?label=download)](https://github.com/AugusDogus/forget-me-not/releases/latest)
[![Linux](https://img.shields.io/badge/Linux-x86__64-35745e)](native/linux/README.md)
[![Windows](https://img.shields.io/badge/Windows-x64-2264ae)](native/windows/README.md)
[![macOS](https://img.shields.io/badge/macOS-Intel%20%2B%20Apple%20Silicon-555a62)](native/macos/README.md)
[![GameCube](https://img.shields.io/badge/GameCube-100%25%20matching-486a98)](docs/code_map.md#what-matches)
[![License](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE)

<img align="right" width="64" height="64" src="assets/Forget-Me-Not-256.png" alt="The dog from the GameCube memory card">

A native desktop port of *Harvest Moon: A Wonderful Life* for GameCube. It runs the original [game loop](src/game/Main.cpp), scene modules, dialogue, farming and family systems from the [matching decompilation](https://github.com/AugusDogus/hmawl). No emulator is needed to play.

> [!IMPORTANT]
> Bring your own US revision 0 disc image (`GYWEE9`). A complete ISO or lossless RVZ works. The launcher verifies the disc and reads the game data in place. The disc, movies and audio are not included.

## Download and play

Pick a build below. The [latest release](https://github.com/AugusDogus/forget-me-not/releases/latest) includes SHA-256 checksums and the optional [Dolphin save converter](https://github.com/AugusDogus/forget-me-not/releases/latest/download/Forget-Me-Not-Diary.pyz).

| System | Download | Launch |
| --- | --- | --- |
| Windows 10+ x64 | [Windows ZIP](https://github.com/AugusDogus/forget-me-not/releases/latest/download/Forget-Me-Not-windows-x86_64.zip) | Extract the ZIP and open `hmawl.exe`. Keep the DLLs beside it. The build is unsigned. |
| macOS 13+ | [Universal ZIP](https://github.com/AugusDogus/forget-me-not/releases/latest/download/Forget-Me-Not-macos-universal.zip) | Extract and open `Forget-Me-Not.app` on Intel or Apple Silicon. The app is ad hoc signed and has not been notarized. |
| Linux x86-64 | [AppImage](https://github.com/AugusDogus/forget-me-not/releases/latest/download/Forget-Me-Not-linux-x86_64.AppImage) · [tar.gz](https://github.com/AugusDogus/forget-me-not/releases/latest/download/Forget-Me-Not-linux-x86_64.tar.gz) | [Make the AppImage executable](native/linux/APPIMAGE.md) or extract the archive and run `hmawl`. Requires Vulkan and glibc 2.28+. |

Choose the disc image when prompted. You can also put `game.iso` or `game.rvz` beside the executable or Mac app. Leave the rest of the package together.

**Start a farm.** Use W and S or the left stick to select New Game. Space confirms, Shift cancels and WASD moves. Press Enter for the rucksack, X for shortcuts and Q or E to change categories. The button guide follows your keyboard and controller bindings. Press Esc or Back + Start for display, sound and [control settings](native/README.md#controls).

**Adjust the picture.** In [Display](native/README.md#desktop-options), choose widescreen, higher resolution, smoother motion up to 60 fps, texture filtering or per-pixel lighting. Press F9 to compare original and enhanced graphics. F11 or Alt+Enter toggles fullscreen. Minimizing the window pauses live play.

**Save at the diary by the bed.** Creating a file when you start prepares the memory card. The first diary entry saves your progress. Choose Continue next time. Both entries share one [card file](native/README.md#saves-and-settings). Back it up before updating. You can [transfer a farm to or from Dolphin](native/README.md#transfer-a-farm-with-dolphin) with a GCI file.

For a quicker test, [start on the first morning](native/README.md#start-on-the-first-morning) with a recorded introduction and a separate card.

## What works

A [controller replay](native/tests/chapter.py) has played all six chapters, watched the credits, returned to the title and reloaded the final diary. It sleeps through much of the calendar. Separate routes cover crops and hybrids, raising animals, shipping milk, fishing, excavation, shop orders and the three minigames.

This is a work in progress. Some events and combinations of choices remain untested. The [GBA link](native/sdk/gba.cpp) reports a disconnected device. Movie timing can differ from the disc during loading. The GameCube matching badge applies to the original four binaries.

The [desktop replay](native/tests/portability.py) compares a new farm, planting and a reload across systems. All 22,156 updates matched on Linux x86-64, [Linux ARM64 under QEMU](native/linux/README.md), Windows under Wine and an Intel Mac. The Apple Silicon build still needs a hardware test.

The [Android ARM64 build](native/android/README.md) links the game and all three scenes into a headless replay runner. It still needs a test on Android. There is no Android app yet.

## How it works

- [Native guide](native/README.md) covers controls, saves, input recordings, tests and platform differences.
- [Dolphin comparisons](native/reference/README.md) check 98,643 game-state frames and 482 distinct pictures across six routes.
- [Code map](docs/code_map.md) locates the farm, valley, menus and engine. [How the game runs](docs/how_the_game_runs.md) follows a frame, a resident's schedule and a trip to the memory card.
- [Contributing](docs/contributing.md) explains how to test a change on desktop and check the original GameCube binaries.

## Build from source

Follow the guides for [Linux](native/README.md#build-on-linux), [portable Linux](native/linux/README.md), [Windows](native/windows/README.md) or [macOS](native/macos/README.md). [GitHub Actions](.github/workflows/release.yml) uses the same packaging scripts for releases.

```sh
git clone https://github.com/AugusDogus/forget-me-not.git
cd forget-me-not
```

On Linux with the development packages installed, build and launch the game with these commands.

```sh
./build-linux.sh
build/linux/hmawl
```

### GameCube build

The same source still builds the US disc's main executable and all three loadable modules byte for byte. This optional check uses [uv](https://docs.astral.sh/uv/) on x86-64 Linux.

```sh
uv run ./build.sh "/path/to/Harvest Moon.iso"
```

Look for `4 files OK`. After source changes, run `uv run ninja`. The [expected hashes](config/GYWEE9/build.sha1) come from the original release.

## Credits

Based on [hmawl](https://github.com/AugusDogus/hmawl), including research by [ChrisNonyminus](https://github.com/ChrisNonyminus/hmawl) and [AWL-Native](https://github.com/meiameiameia/AWL-Native). The native platform draws on the approach used for [Tak 2](https://github.com/AugusDogus/tak2). It uses [Aurora](https://github.com/encounter/aurora) for GameCube graphics commands, [SDL3](https://www.libsdl.org/) for input and output, [MusyX](https://github.com/AxioDL/musyx) for audio and [nod](https://github.com/encounter/nod) for packed disc images.

The project's own code is licensed under [GPL-3.0](LICENSE). Third-party code keeps its original licenses. The game, artwork and trademarks belong to their respective rights holders. This project is unaffiliated with them. See [prior work and licenses](THIRD_PARTY.md).
