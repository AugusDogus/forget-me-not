# Code map

The main program lives in [`src/game`](../src/game). Three relocatable modules add scenes at runtime. Start with [how the game runs](how_the_game_runs.md) for a walkthrough from startup to a saved game.

## Where to look

The [startup routine](../libs/pikmin2/src/Dolphin/os/__start.c) at `0x80003154` calls [main](../src/game/Main.cpp) at `0x8000AA54`. After [initialization](../src/game/Initialize.cpp), the main loop advances the [scene](../src/game/Scene.cpp), runs [tasks](../src/game/Task.cpp), draws the frame and reads the controllers.

| Area | Source |
| --- | --- |
| Simulation | [Clock](../src/game/GameTime.cpp), [weather](../src/game/WeatherTransitions.cpp), [wind](../src/game/Wind.cpp), [livestock queue](../src/game/LivestockQueue.cpp), [resident schedules](../src/game/ResidentSchedules.cpp) |
| Items and menus | [Rucksack](../src/game/Rucksack.cpp), [storage](../src/game/ObjectBoxStorage.cpp), [storage menu](../src/wlp1/methods/Logic0000E92C.cpp), [cooking](../src/game/CookingData.cpp) |
| Save data | [In-memory layout](../include/game/SaveGame.h), [initialization](../src/game/SaveGame.cpp), [field order](../src/game/SaveGameTransfer.cpp), [section order](../src/wlp1/SaveSections.cpp), [slot writer](../src/wlp1/SaveSlot.cpp), [checksums](../src/wlp1/SaveFile.cpp) |
| Crops and animals | [Crop growth](../src/game/methods/Logic8008F350.cpp), [hybrid rules](../src/wlp2/methods/Handlers0000C244.cpp), [starter cow milk](../src/game/methods/Logic800CD688.cpp), [livestock thresholds](../src/game/LivestockThresholds.cpp) |
| Farm and family | [Ledger](../src/game/Ledger.cpp), [animal care](../src/game/AnimalCare.cpp), [resident profiles](../src/game/ResidentRecord.cpp), [child development](../src/game/ChildGrowth.cpp), [seasonal choices](../src/game/ScheduleController.cpp) |
| World | [File loading](../src/game/File.cpp), [map resources](../src/game/MapResources.cpp), [collision](../src/game/Collision.cpp), [farm plots](../src/game/FarmPlots.cpp) |
| Characters | [Movement](../src/game/ActorMovement.cpp), [model](../src/game/ActorModel.cpp), [skeleton](../src/game/Skeleton.cpp), [animation](../src/game/Animation.cpp) |
| Module entry points | [Minigames](../src/wlp0/RelocationMinigame.cpp), [console](../src/wlp1/RelocationConsole.cpp), [rooms](../src/wlp2/RelocationRoom.cpp) |

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../assets/progress-dark.svg">
  <img alt="PowerPC code size by game system and module" src="../assets/progress.svg">
</picture>

The [map](../assets/progress.svg) groups neighboring functions in the main executable by their most common purpose. For example, the livestock range includes riding, feeding and animal movement. A system can also have code in other ranges. The three red tiles each represent a whole module, including any shared routines linked into that module.

[The generator](../assets/progress.py) sums the function sizes in the four [symbol lists](../config/GYWEE9). Rectangle areas represent bytes of PowerPC code, with the displayed sizes rounded to the nearest KiB. The labels are a reading guide. The boundaries between original source files are unknown.

## Reading the source

- [`include`](../include) holds declarations and type layouts. A member named after an offset, such as `field11A30`, records where it sits when its purpose is still unclear.
- A file in [`methods`](../src/game/methods) can contain several related routines. The suffix often records the first address in the group. Look up individual functions with the [analysis tools](contributing.md#find-a-function).
- [`symbols.txt`](../config/GYWEE9/symbols.txt) describes names, addresses and sizes. [`splits.txt`](../config/GYWEE9/splits.txt) assigns ranges to object files. Each module has its own pair of lists.
- [`config/GYWEE9/methods`](../config/GYWEE9/methods) describes compiler flags, symbol imports and link order. [`tools/layout.py`](../tools/layout.py) places complete symbols from compiler output into the required order, preserving instructions and relocation types.

Eleven [upstream library trees](../THIRD_PARTY.md) contribute 1,856 PowerPC functions, including Nintendo SDK, HAL SysDolphin, MusyX and compiler runtime code. Another 293 functions use [shared source](../src/shared) across the executable and modules.

## What matches

All **15,328 PowerPC functions** measured by objdiff match, covering **2,945,736 bytes**. Before the layout step, we compared the compiler output with the reference objects. All 115,629 code relocations agreed in both position and type.

| Output under `build/GYWEE9/` | Matched functions | Code bytes | Retail SHA-1 |
| --- | ---: | ---: | --- |
| `main.dol` | 12,083 | 2,329,052 | `1ccfd9dfb5c250c2f45c70c74cc45e5d88d22374` |
| `wlp0/wlp0.rel` | 1,001 | 192,280 | `cf82697ee0d50ce11602b2b531e844f3d68c7318` |
| `wlp1/wlp1.rel` | 1,355 | 287,060 | `509f77d903c89472be5590d45ddf65ddb2e93055` |
| `wlp2/wlp2.rel` | 889 | 137,344 | `a160e6651fd50af8471a487b9a187044f683427c` |

- All measured PowerPC code comes from compiled or assembled sources. DTK counts the 7,988-byte [MetroTRK exception vector table](../src/sdk/ExceptionVectors.s) as an additional function. Objdiff excludes the table, the linker's startup records and 12 bytes of alignment. The [matching test](../tests/matching.py) checks the executable sections for gaps and overlaps.
- The 68 functions and six constant tables in the [MusyX 2.0.0 DSP sources](../libs/musyx/src/musyx/dsp) produce `build/GYWEE9/dsp/musyx.bin` and a symbol map. The 6,624-byte program matches the DOL at `0x802E3DA0` with SHA-1 `badc6015333328edb10e72f25b5afbf3ef903090`. Objdiff counts it as PowerPC data.
- Of 1,248,808 data bytes, 1,155,200 (92.50%) match at the object level and 1,167,564 (93.49%) come from source. The difference covers eight data sections with extra relocations in duplicate weak virtual tables. The linker coalesces those tables and the final bytes match.
- Only five DVD error images (81,216 bytes) come from the disc as initialized link inputs. The matching test checks each image's dimensions, tiled size and position against the [compiled texture header](../src/game/DvdErrorPalette.cpp). Two unreferenced zero-initialized ranges remain untyped, 16 bytes at `0x802ED414` and 12 at `0x802FC33C`. They occupy no space in the disc file.

## Runtime checks

For a separate smoke test, the four rebuilt files were placed into a private copy of the disc. The entire ISO compared byte for byte with the original. Dolphin 2609 reached New Game, memory card creation and opening dialogue with both high-level and low-level DSP emulation. The high-level run also exercised the farm tour, movement, dog selection and name entry. Audio output was disabled. A full playthrough and a hardware test remain unverified.

See [Contributing](contributing.md#tests) for the repeatable tests, known compiler warnings and the checks that require a disc.
