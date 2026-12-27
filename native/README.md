# Forget-Me-Not on Linux

The native x86-64 build runs the US GameCube game's original
[entry point](../src/game/Main.cpp), game loop and three scene modules.
It runs the game's own farming, dialogue, weather and family systems.
Testing is ongoing. Some routes can still crash, so keep backups.

Sound comes from your disc at runtime. The port uses MusyX for effects,
sequences, reverb and buffered streams. FFmpeg decodes THP movies, their
audio tracks and DVD audio. Headless replays have no audio output.

## Build and play

Start at the repository root. You need a full [US revision 0 ISO](../docs/contributing.md#disc-image).
Put it at `orig/GYWEE9/game.iso` or pass its path with `--iso`. The launcher
checks the disc and opens it read-only. The native build can compile without
the ISO.

Install Clang and LLVM (including LLD, llvm-nm, llvm-cxxfilt and llvm-objcopy),
CMake 3.25 or later, Ninja, Cargo, Python 3.10 or later, pkg-config and the
development packages for SDL3, OpenSSL, libpng, libavcodec and libavutil.
FFmpeg needs the THP, ADPCM THP and ADPCM DTK decoders.
The first build downloads [Aurora](https://github.com/encounter/aurora), its
graphics dependencies and the Rust demangler. Use a Vulkan-capable driver.

```sh
CC=clang CXX=clang++ cmake -S . -B build/linux -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build/linux --target hmawl -j 6
build/linux/hmawl --card "${XDG_DATA_HOME:-$HOME/.local/share}/forget-me-not"
```

Keep the three `libwlp*.so` files beside `hmawl`. The game loads them as it
changes scenes. A custom `--card` directory holds the native slot A image
`GYWEE9.awlcard`. Omitting `--card` simulates an empty card slot. This image
has a port-specific container. Keep it separate from Dolphin memory cards.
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

Substitute `native/tests/barn.py` for `native/tests/opening.py` to start
in the barn holding the first bottle of milk. Use `native/tests/hoe.py`
to begin in the field with the hoe equipped and one square tilled.

## Test without a window

The default build uses a synchronous GX backend that checks draw commands
without rasterizing them. Use `-DAWL_AURORA=ON` with `--headless` to render
offscreen and capture a PNG. Set `-DAWL_TEST_ISO=/absolute/path/game.iso` at
configure time if your disc is outside the default location.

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
| `morning` | Save and reload. Visit the village, cook, ship milk and collect payment once. Cancel and fulfill supply and sheep orders on separate reloads. Reach the Blue Feather event and check that a planted tomato survives a second save. |
| `cooking` | Load 93 recipes from the disc. Check successful and failed combinations, animations, dish history, experience and level requirements. |
| `number_picker` | Check quantity limits, arrow visibility, confirmation and cancellation. |
| `barn` | Receive milk on frame 14,500, store both bottles, talk to the cow twice and fill the trough. |
| `hoe` | Equip the hoe, leave the shed and check the use count and soil change on separate frames. |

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
- [layout.py](tools/layout.py) reads the compiler's 32-bit PowerPC record
  layouts to generate field readers for [disc resources](data). Run
  `python3 native/tools/layout.py --check` after changing a resource header.
- [sdk](sdk) supplies the native platform calls. [Aurora](aurora.cmake)
  renders the game's GX stream. SDL3 handles input and sound output.
  See [third-party sources](../THIRD_PARTY.md) for library provenance.
- `AWL_HOST` selects the host ABI where pointer sizes, virtual bases or calling
  conventions differ. The [GameCube build](../README.md#gamecube-build) continues
  to target the original four file hashes.
