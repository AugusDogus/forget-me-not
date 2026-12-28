# Contributing

## Native port

Use the [native build and test guide](../native/README.md#test-without-a-window) to reproduce a bug. Include the starting chapter, room and actions. For a controller replay, describe the initial diary and include only the input tape. Keep disc data and memory cards out of commits.

Platform code lives in [native](../native). For changes to the shared game code, use `AWL_HOST` where desktop and GameCube calling conventions or layouts differ. Check a gameplay fix with a focused native test and keep the four GameCube binaries identical to the US release. The [Dolphin comparison guide](../native/reference/README.md) covers frame-by-frame checks.

GitHub Actions checks the native source inventory and PowerPC disc layouts without a game image. Run these checks locally from the repository root.

```sh
python3 native/tools/units.py > /dev/null
python3 native/tools/layout.py --check
```

## GameCube build

Clearer names, types and explanations are welcome. Include the evidence for a new name or type, such as a call site, data layout or test case.

## Disc image

Use an x86-64 Linux host to build the GameCube binaries. Use a full GameCube ISO of *Harvest Moon: A Wonderful Life* (USA), `GYWEE9` revision 0. Convert compressed images to ISO with [Dolphin](https://dolphin-emu.org/) first.

| Property | Expected value |
| --- | --- |
| Size | 1,459,978,240 bytes |
| SHA-1 | `8d0f26063d0ebf2ea3e7a18e86de01b8cc1e5191` |

The [GameCube build](../README.md#gamecube-build) accepts a path to the ISO. For automatic discovery by both builds and the tests, put the disc at `orig/GYWEE9/game.iso` or link it there from the repository root.

```sh
ln -s "/absolute/path/to/your/game.iso" orig/GYWEE9/game.iso
uv run ./build.sh
```

[Disc setup](../tools/setup_disc.py) verifies the disc and extracts only the main executable and three modules. If an existing file differs, setup stops and preserves it. Check your dump and move the conflicting file aside before trying again.

## Build tools

[uv](https://docs.astral.sh/uv/getting-started/installation/) provides Python 3.12 or newer and Ninja. The first build downloads the pinned CodeWarrior compilers, binutils, decomp-toolkit (DTK), objdiff, sjiswrap, wibo and gc-audiator under `build/`. Set `JOBS` to change the default of six concurrent jobs.

The automatic [gc-audiator installation](https://github.com/PrimeDecomp/gc-audiator/releases/tag/v0.1.0) requires x86-64 Linux. To supply a local DSP compiler, run the steps individually. See `uv run configure.py --help` for other tool overrides.

```sh
uv run tools/setup_disc.py
uv run configure.py --audiator /absolute/path/to/gc-audiator
uv run ninja -j6
```

## Find a function

Run these from the repository root after a successful build.

Names, signatures, class layouts and source boundaries are reconstructed. Some files use raw offsets and address-based labels. The index also searches C++ names from definitions and calling code, so a routine with an `fn_` label may have several searchable names.

```sh
uv run tools/analyze.py index
uv run tools/analyze.py find 8002057C --calls --asm
uv run tools/analyze.py find wlp0:44 --calls
uv run tools/analyze.py find 'StorageWindow::PositionIcons' --calls
uv run tools/analyze.py find 'LivestockQueue::Enqueue' --calls
uv run configure.py progress --verbose
```

The index at `build/GYWEE9/analysis/functions.tsv` lists every function with its module, address, size, match status, source path and direct calls. Use a module name with a hexadecimal text offset, or a bare address in the merged analysis image. REL addresses in that image are synthetic. Indirect calls through function pointers and virtual tables are outside the direct call index.

### Optional Ghidra export

For searchable C-like drafts of every function, install Ghidra and a compatible JDK (tested with Ghidra 12.2 and JDK 27). Linux uses the included Gekko processor description in a temporary profile. Other systems require [GameCubeLoader](https://github.com/Cuyler36/Ghidra-GameCube-Loader) installed separately.

```sh
uv run tools/analyze.py decompile --ghidra /opt/ghidra -j 6
uv run tools/analyze.py find wlp1:E6DC --pseudocode
```

The export writes `build/GYWEE9/analysis/c/<address>.c`. The adjacent `data.tsv` lists named objects and typed data. For anonymous labels, the exporter uses a source name only when the definition and name are unique across all four modules. For example, `UpdateWindSpeed` refers to `windHours` and `windChances` in the [wind simulation](../src/game/Wind.cpp). Regenerate after symbol changes. Ghidra drafts can have incorrect types, argument lists or control flow. They are excluded from source progress.

## Change a function

1. Locate the function with `uv run tools/analyze.py find`. Check its callers, assembly, adjacent data and any shared copies.
2. Edit the source and headers. Use `config/GYWEE9/symbols.txt` and `splits.txt` or their module equivalents for names and boundaries. Files under `config/GYWEE9/methods/` describe the compiler, flags, imports and link order for groups of functions.
3. Run `uv run configure.py` after adding a manifest, then `uv run ninja`. Inspect differences with objdiff using the generated `objdiff.json`. [The layout tool](../tools/layout.py) takes whole symbols from compiler objects, preserving instruction bytes and relocation types.
4. Check all four SHA-1 hashes, refresh the index and run the relevant tests. Keep the ISO, extracted binaries, disassembly, reports and generated pseudocode local. See [prior work and licenses](../THIRD_PARTY.md).

To regenerate the light and dark README maps after a symbol change, run `uv run python assets/progress.py`. This works without a disc.

## Tests

GitHub Actions runs the host suite on Linux with GCC and Clang, without a game image. The last two commands below check the output of a local build. The final command also needs the ISO.

```sh
uv run ./tests/run.sh
CXX=clang++ uv run ./tests/run.sh
sha1sum -c config/GYWEE9/build.sha1
PYTHONPATH=. uv run tests/matching.py
```

The host tests use a C++11 compiler and test doubles for hardware services. With `orig/GYWEE9/game.iso` present, the suite checks the disc's recipes, animation, skinning, textures, CLZ decompression, maps and collision geometry. Build first to include binary comparisons, coverage, resident schedules, player commands and navigation checks. If the disc lives elsewhere, pass its path to `tests/matching.py` or link it at the default location for the full suite.

### Save data and simulation

The [save layout test](../tests/save_layout.cpp) checks the 0x2A394-byte in-memory save structure with the GameCube compiler when the default compiler and wibo are available. The [slot tests](../tests/save_data.cpp) exercise both slots, names, clock restoration and checksums. They use a small payload in place of the full game state.

The [memory card tests](../tests/card_artwork.cpp) cover insertion and removal, run the artwork writer against test textures and check that the menu detects the banner independently of the file comment. Host builds handle unexpected probe codes as incomplete and report a missing banner on a failed status read. The GameCube build preserves the original handling of both cases.

Separate tests cover [resident and child data](../tests/profiles.cpp), [farm records](../tests/farm_save.cpp), [orders](../tests/order_list.cpp), [event flags](../tests/event_flags.cpp), [seasonal choices](../tests/child_schedule.cpp) and [wind](../tests/wind.cpp).

## Publish a desktop release

Update [VERSION](../VERSION) and the [release notes](../.github/release-notes.md) on `main`. Open [Actions → Release](https://github.com/AugusDogus/forget-me-not/actions/workflows/release.yml) and select **Run workflow**. Leave **publish** unchecked to test one platform or all three without releasing them. The run keeps its artifacts for seven days.

To publish, run the workflow on `main` with **all** platforms and **publish** checked. After the checks pass, it tags the tested commit as `v<version>` and publishes all five downloads with `SHA256SUMS`. Pushing a matching version tag directly also triggers publication. Use a new version for each release. The workflow never moves a tag or replaces an existing release.

Runners have no disc. Test gameplay locally with your own image before releasing. Keep the disc, private saves and signing credentials out of the repository and build artifacts.

## Known warnings

The matching build retains six CodeWarrior warnings. Five concern missing returns in [display allocation](../src/game/DisplayBuffers.cpp) and a [minigame search](../src/wlp0/methods/Logic00015BAC.cpp). The sixth concerns an unset [translation offset](../src/game/AnimationSample.cpp) for interpolation modes 2 and 3. All translation tracks on this disc use modes 0 and 1. Objdiff also warns about the pooled CodeWarrior symbol flags `0x18`.

See [matching results](code_map.md#what-matches) for the precise coverage and the difference between matching object data and matching linked files.
