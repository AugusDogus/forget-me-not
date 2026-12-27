<p align="center"><img src="assets/banner.jpg" alt="Harvest Moon: A Wonderful Life above Forget-Me-Not Valley"></p>

# Harvest Moon: A Wonderful Life

[![Check]][actions] [![Matching]](docs/code_map.md#what-matches) [![License]](LICENSE)

[Check]: https://github.com/AugusDogus/hmawl/actions/workflows/check.yml/badge.svg
[actions]: https://github.com/AugusDogus/hmawl/actions/workflows/check.yml
[Matching]: https://img.shields.io/badge/PowerPC-100%25%20matching-brightgreen
[License]: https://img.shields.io/badge/license-GPL--3.0-blue

A matching decompilation of *Harvest Moon: A Wonderful Life* for GameCube. The reconstructed source builds the main executable and all three loadable modules **byte for byte** as they appear on the US disc (`GYWEE9`, revision 0). All 15,328 measured PowerPC functions match, along with the 68 functions that run on the audio DSP.

This branch also builds an [experimental Linux port](native/README.md) from the same source. It runs the game's own main loop, menus, scripts and drawing code. The native guide covers controls, saves and comparing a replay with Dolphin.

> [!IMPORTANT]
> You need your own copy of the game to build it. The disc image, executables, models, textures, music and movies are not included.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/progress-dark.svg">
  <img src="assets/progress.svg" width="1024" alt="PowerPC code by size. Farm life and the valley each account for 22%, loadable modules 21%, libraries 20% and the engine 15%.">
</picture>

<sub>Each rectangle represents a [group of functions](docs/code_map.md) or a loadable module. Its area shows the size of the compiled code.</sub>

## Building

On x86-64 Linux, install [Git](https://git-scm.com/) and [uv](https://docs.astral.sh/uv/getting-started/installation/). Have your [US disc image](docs/contributing.md#disc-image) ready as an ISO.

```sh
git clone https://github.com/AugusDogus/hmawl.git
cd hmawl
uv run ./build.sh "/path/to/Harvest Moon.iso"
```

The first build downloads the tools and checks the disc. Look for `4 files OK` to confirm that all four outputs match. After editing the source, run `uv run ninja`.

## Finding your way

- [Code map](docs/code_map.md) covers the source tree, matching results and what still needs better names.
- [How the game runs](docs/how_the_game_runs.md) follows a frame, a villager's schedule and a trip to the memory card.
- [Contributing](docs/contributing.md) explains how to find a function, compare it to the original and test a change.

Curious how the game chooses [the wind direction](src/game/Wind.cpp) or tracks [your child's interests](src/game/ChildGrowth.cpp)? Those are good places to start. If you spot a mistake, [open an issue](https://github.com/AugusDogus/hmawl/issues).

## Credits

This work draws on [ChrisNonyminus/hmawl](https://github.com/ChrisNonyminus/hmawl), [AWL-Native](https://github.com/meiameiameia/AWL-Native) and eleven library source trees. It uses [decomp-toolkit](https://github.com/encounter/decomp-toolkit), [objdiff](https://github.com/encounter/objdiff), [wibo](https://github.com/decompals/wibo) and [gc-audiator](https://github.com/PrimeDecomp/gc-audiator). See [prior work and licenses](THIRD_PARTY.md) for the full list.

The project's own code is licensed under [GPL-3.0](LICENSE). Third-party code keeps its original licenses. The game and title artwork belong to their respective rights holders. This project is unaffiliated with them.
