# How the game runs

## From startup to the first scene

The GameCube starts in [`__start`](../libs/pikmin2/src/Dolphin/os/__start.c) at `0x80003154`. After setting up the runtime, it calls [`main`](../src/game/Main.cpp) at `0x8000AA54`.

[`InitializeGame`](../src/game/Initialize.cpp) brings up the disc drive, memory, file manager, task scheduler, display and controllers. It also creates the camera, map, clock, particle, sound and text systems. The clock starts at 05:00 on day zero. Back in `main`, the game creates its weather and wind managers, requests scene 41 and enters the frame loop.

The [scene controller](../src/game/Scene.cpp) remembers both the current scene and the previous one. A normal request sets the pending scene. A return request swaps the previous and current scenes on the next update. In both cases the controller calls `Load` and `Enter` before the new scene's first `BeginFrame`.

## A frame

1. [`main`](../src/game/Main.cpp) records the video retrace count and checks for a reset. It reads [frame events](../src/game/FrameEvents.cpp), resets the camera, advances the random number generator and checks the disc drive.
2. The scene begins its frame. The [task manager](../src/game/Task.cpp) runs three passes in order, calling `BeginUpdate`, `Tick` and `EndUpdate`. The scene gets an `EndFrame` call before the late update queue runs.
3. The screen checks the draw synchronization token, begins a frame and queues drawing passes. The draw queue runs and clears. The game sets a new synchronization token and invokes the optional frame callback.
4. After waiting for the scene's retrace interval, the loop updates the frame buffer, advances the frame counter and refreshes the controller state.

## A day in the valley

The [clock](../src/game/GameTime.cpp) stores time in tenths of an in-game second. Ten days make a season and four seasons make a year. The six chapters last one, two, three, two, one and one years. The same tick count determines the chapter, year, day and time on the clock.

The game uses that time in several ways.

- **Residents.** Each [daily schedule](../src/game/ResidentSchedules.cpp) has a chapter mask, conditions and a list of visits. Each visit gives two times in minutes after midnight and a location ID. For example, the first row of `visits31_00` sends resident 31 to location 165 from 07:00 to 09:30. [Location tables](../src/game/ResidentLocations.cpp) describe which destinations are available.
- **Weather.** [Wind speed](../src/game/Wind.cpp) can change on the half hour. The odds depend on the season, current speed and time of day. The game interpolates between levels and uses the result to sway plants and grass at different rates.
- **Family.** [Child growth](../src/game/ChildGrowth.cpp) tracks ability and interest separately for six skills. The threshold for a high score changes by chapter. A score that clears the threshold early in the game can fall below it as the child grows.

The [disc tests](../tests/resident_locations.py) check 194 locations, 283 daily schedules and 2,768 visits against the US release.

## Loading a module

Some scenes have their own executable files. A module's `_prolog` calls its constructors and creates the scene. Its `_epilog` runs its destructors.

| File | Entry point | Examples |
| --- | --- | --- |
| `wlp0.rel` | [Minigame scene](../src/wlp0/RelocationMinigame.cpp) | Board game, drinking game, minigame timers |
| `wlp1.rel` | [Console scene](../src/wlp1/RelocationConsole.cpp) | [Title screen](../src/wlp1/methods/Logic0003CD9C.cpp), cooking, storage and memory card menus |
| `wlp2.rel` | [Room scene](../src/wlp2/RelocationRoom.cpp) | Dig site, crop hybrids and room interactions |

## Saving to the memory card

The [in-memory game state](../include/game/SaveGame.h) and the save file have different layouts. Follow [`UpdateSaveFileSlot`](../src/wlp1/SaveFile.cpp) to see how the game writes a slot.

1. The game marks the slot in use and advances the save sequence.
2. [`SerializeSaveSlot`](../src/wlp1/SaveSlot.cpp) clears the slot, then copies two names, the clock and the sequence into its header.
3. [`TransferGameSaveSections`](../src/wlp1/SaveSections.cpp) visits each section in order. It writes the player and barn early, followed by records for 572 grass patches, 210 crops and 33 residents. The same routine also handles measuring and reading the data.
4. The game stores a CRC in the first word of the slot, updates the file header and card artwork, and computes the file checksum.

For a small example that exercises both slots, see the [save tests](../tests/save_data.cpp). For the complete field order, start with [`SaveGame::Transfer`](../src/game/SaveGameTransfer.cpp).
