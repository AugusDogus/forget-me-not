# Forget-Me-Not on Linux

The native x86-64 build runs the US GameCube game's original
[entry point](../src/game/Main.cpp), game loop and three scene modules.
It runs the game's own farming, dialogue, weather and family systems.
The [story replay](tests/chapter.py) reaches the end of Chapter 6 and returns
to the title screen. It advances much of the calendar by sleeping. Other
routes and combinations of events can still fail, so keep backups. The GBA
link cable reports a disconnected device. The in-game prompt can be canceled.

Sound comes from your disc at runtime. The port uses MusyX for effects,
sequences, reverb and buffered streams. FFmpeg decodes THP movies, their
audio tracks and DVD audio. Headless replays have no audio output.

## Build and play

Start at the repository root. You need a full [US revision 0 ISO](../docs/contributing.md#disc-image).
The [Linux build script](../build-linux.sh) takes a path to the ISO, verifies
it and links it at `orig/GYWEE9/game.iso`. It preserves existing files and
links. The launcher looks for that path in the working directory and then
in the project containing the build. It checks the disc and opens it read-only.
To keep the image elsewhere without creating a link, build without an
argument and launch with `--iso PATH`.

Install Clang and LLVM (including LLD, llvm-nm, llvm-cxxfilt and llvm-objcopy),
CMake 3.25 or later, Ninja, Cargo, Python 3.10 or later, pkg-config and the
development packages for SDL3, libpng, libavcodec and libavutil.
FFmpeg needs the THP, ADPCM THP and ADPCM DTK decoders.
The first build downloads [Aurora](https://github.com/encounter/aurora), its
graphics dependencies and the Rust demangler. Use a Vulkan-capable driver.

```sh
./build-linux.sh "/path/to/Harvest Moon.iso"
build/linux/hmawl
```

Set `JOBS` to change the default of six parallel build jobs. To configure
the renderer and build with CMake directly, use the following commands.

```sh
CC=clang CXX=clang++ cmake -S . -B build/linux -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build/linux --target hmawl -j 6
```

Keep the three `libwlp*.so` files beside `hmawl`. The game loads them as it
changes scenes. Live play keeps the slot A image `GYWEE9.awlcard` in
`${XDG_DATA_HOME:-$HOME/.local/share}/forget-me-not`. Use `--card DIRECTORY`
for a separate card or `--no-card` to leave the slot empty. Headless runs and
replays, including `--take-over`, leave the slot empty unless you specify
`--card`. This protects your regular saves from recorded input. Keep the
port's card file separate from Dolphin memory cards.

Choosing Yes to create a file at New Game leaves both slots empty. Use Save
in the diary to write your progress. The button guide and rumble settings
belong to each diary entry. Changing the sound setting writes a separate
`GYWEE9.sound` file shared by both entries in that directory.

### Start on the first morning

You can run the introduction once without a window. This recording names
the farmer, farm, dog and cow `AAAAAAA` and uses the in-game diary to save
to the first slot. **Use a fresh directory** so the recording never selects
an existing save.

```sh
card=$(mktemp -d build/linux/slot-XXXXXX)
echo "$card"
python3 native/tests/morning.py > build/linux/morning.tape
build/linux/hmawl --headless --card "$card" --replay build/linux/morning.tape
```

Keep the directory printed above. The following command chooses Continue,
loads the first slot and hands control to you at about 5:05 AM in the farmhouse.
Run it again with the same directory to load your latest save in that slot.

```sh
build/linux/hmawl --card "$card" --replay native/tests/continue.tape --take-over
```

The [headless build](#test-without-a-window) can generate the save faster.
Use `build/port/debug/hmawl` for the first command with `--headless` if it is available.

To start in the field, use a copy of that first-morning save. This recording
loads the diary entry, takes one tomato seed, fills the watering can and
plants the seed on a watered plot. It hands control back around 6:06 AM.
The route expects the original first-morning inventory and position.

```sh
field=$(mktemp -d build/linux/field-XXXXXX)
cp "$card/GYWEE9.awlcard" "$field/"
python3 native/tests/field.py > build/linux/field.tape
build/linux/hmawl --card "$field" --replay build/linux/field.tape --take-over
```

### Controls

Use W and S or the left stick to move between New Game and Continue.
Press Space or the south face button to confirm. The arrow keys control
the D-pad and C stick.

| GameCube | Keyboard | SDL gamepad |
| --- | --- | --- |
| Control stick | W A S D | Left stick |
| C stick | Arrows, Q and E for left and right | Right stick |
| D-pad | Arrows | D-pad |
| A, B | Space, either Shift | South, east |
| X, Y | X, Y | West, north |
| Z, Start | F, Enter | Back, Start |
| L, R | R, T | Left and right shoulders |
| Analog triggers | R, T at full pressure | Left and right triggers |

Press X to open the shortcut menu. Use A and D to move between items,
Q and E to change categories, Space to take the item and Shift to put it away.
F11 toggles fullscreen. Pass `--fullscreen` to start in fullscreen mode.

### Sell milk and order supplies

Approach the starter cow from the side with empty hands and press Space.
Put the first bottle away with Shift, pick up the second and put it away too.
Go to the stockroom near the barn and open the ledger. Use Q and E to cycle
through the daily, seasonal and total reports. On the daily page, select the
dairy bin and confirm the transfer. The two bottles from the first milking
earn 150 G. After pickup and settlement the next day, open the ledger to
collect the money.

Press F in the ledger to open Order & Sell. The first three box icons are
order slots. Select a slot, choose a category and item, then confirm the
quantity and price. Shift closes the form and commits the order. Selecting
the filled slot again before pickup lets you cancel for a refund. Delivered
supplies go to the shed shelf.

For a sheep, choose the animal icon at the top and confirm the purchase.
Move the cursor to an empty stall on the barn plan and confirm. Canceling
the order before pickup frees the stall. If you keep the order, Takakura
will take you to the barn to name the new animal.

### Play from a recording

For a repeatable start, generate the controller inputs from the verified
opening route and use a fresh blank card. This chooses New Game, declines
the initial save, advances dialogue, fills the four names with `AAAAAAA`
and walks across the farmhouse. Live input takes over when the tape ends.

```sh
python3 native/tests/opening.py > build/linux/opening.tape
build/linux/hmawl --card "$(mktemp -d build/linux/slot-XXXXXX)" \
    --replay build/linux/opening.tape --take-over
```

Use `--record PATH` to save your own controller input. A plain `--replay PATH`
exits at the last recorded frame. `--frames N` sets an explicit end frame,
`--trace` prints the post-update state each frame and `--screenshot PATH.png`
saves the final rendered frame. A recording contains input only. Replays
need the same initial card contents.

To capture several frames in one replay, pass `--screenshots NEW_DIRECTORY`
and `--capture-frames LIST`. List one positive frame number per line, in
increasing order. Frame 1 produces `000001.png`. The launcher requires a
new directory to protect earlier captures.

Substitute `native/tests/barn.py` for `native/tests/opening.py` to start
in the barn holding the first bottle of milk. Use `native/tests/hoe.py`
to begin in the field with the hoe equipped and one square tilled.

## Test without a window

The repository root builds the playable Aurora renderer by default. It can
render offscreen with `--headless` and save a PNG with `--screenshot PATH`.
Configuring `native/` directly enables tests and uses a faster synchronous
GX backend that checks draw commands without rasterizing them. Set
`-DAWL_TEST_ISO=/absolute/path/game.iso` at configure time if your disc is
outside the default location.

```sh
CC=clang CXX=clang++ cmake -S native -B build/port/debug -G Ninja \
    -DCMAKE_BUILD_TYPE=Debug
cmake --build build/port/debug --target awl-tests -j 6
ctest --test-dir build/port/debug --output-on-failure -j 4
```

The integration tests drive the launcher with controller inputs. They use
temporary card directories and leave personal saves untouched.

| Test | What it checks |
| --- | --- |
| `attract` | Let the title movie finish, interrupt its next playback and enter the card screen. |
| `new_game` | Reach the beach dialogue with no card, a blank card and an existing card file. |
| `opening` | Complete all four names and walk across the farmhouse. |
| `morning` | Reload the first diary entry for each activity. Cook, buy seeds, trade with Van, fish, dig with Carter, play territory and drink milk with Rock. Hatch a chick, ride the horse, order supplies and livestock, ship milk and collect payment. Check both diary entries and settings. |
| `harvest` | Tend a tomato through ripening, pick the fruit, save and inspect the plant after reloading. |
| `chapter` | Reach marriage and the first Chapter 2 diary. Carry the child, help Galen clean the grave and meet Tartan. Cross tomato and watermelon seeds, then equip the Gretoma Seed. |
| `breeding`, `digsite`, `room_menus`, `seed_maker` | Load the actual scene modules and exercise selection, cancellation, item counts and transitions back to the room. |
| `cooking` | Load 93 recipes from the disc. Check successful and failed combinations, animations, dish history, experience and level requirements. |
| `number_picker` | Check quantity limits, arrow visibility, confirmation and cancellation. |
| `barn` | Receive milk on frame 14,500, store both bottles, talk to the cow twice and fill the trough. |
| `hoe` | Equip the hoe, leave the shed and check the use count and soil change on separate frames. |

For the longer story check, run the command below. It starts with a fresh
temporary card, reloads diary entries between chapters, checks the autumn
cat visit and plays the credits. When the title returns, it loads the last
diary again, walks across the farmhouse and checks that the save stayed
unchanged. It can take a while.

```sh
python3 -B native/tests/chapter.py build/port/debug/hmawl orig/GYWEE9/game.iso --all
```

To test the playable build, add `-DBUILD_TESTING=ON` when configuring the
repository root and run the same build and CTest commands with `build/linux`.
The launcher replays render offscreen in this configuration. The smaller
component tests still inspect the synchronous GX command stream.

The [Dolphin capture guide](reference/README.md) explains how to compare
each frame against the original game. Native loading can take fewer video
retraces. Compare game state at the same completed frame.

For AddressSanitizer and UndefinedBehaviorSanitizer use another build directory
and add `-DAWL_SANITIZE=ON`. A nonzero sanitizer report stops the run.

## How the port fits together

- [units.py](tools/units.py) gathers the recovered game and module files from
  the GameCube manifests and checks for missing source files.
  [bind.py](tools/bind.py) uses the same symbol maps to connect their native
  functions. Clang supplies the host class layouts and pointer adjustments.
- After a native build, run `python3 native/tools/check_abi.py build/linux` to
  check for incompatible scalar return types across linked source files.
  It checks direct calls whose results are used. It also accepts
  `build/port/debug` for a build configured from the native subdirectory.
- [layout.py](tools/layout.py) reads the compiler's 32-bit PowerPC record
  layouts to generate field readers for [disc resources](data). Run
  `python3 native/tools/layout.py --check` after changing a resource header.
- [sdk](sdk) supplies the native platform calls. [Aurora](aurora.cmake)
  renders the game's GX stream. SDL3 handles input and sound output.
  See [third-party sources](../THIRD_PARTY.md) for library provenance.
- `AWL_HOST` selects the host ABI where pointer sizes, virtual bases or calling
  conventions differ. The [GameCube build](../README.md#gamecube-build) continues
  to target the original four file hashes.
