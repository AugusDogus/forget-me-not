# Forget-Me-Not on desktop

The Linux, Windows and macOS builds run the original US GameCube
[entry point](../src/game/Main.cpp), game loop and three scene modules.
The game's own code handles farming, dialogue, weather and family life.
The [story replay](tests/chapter.py) reaches the end of Chapter 6 and returns
to the title screen. It advances much of the calendar by sleeping. Other
routes and combinations of events can still fail, so keep backups. The GBA
link cable reports a disconnected device. The desktop prompt shows the
current cancel button so you can return to the game.

Sound comes from your disc at runtime. The port uses MusyX for effects,
sequences, reverb and buffered streams. FFmpeg decodes THP movies, their
audio tracks and DVD audio. Headless replays have no audio output.

## First launch

Open `hmawl` on [Linux](linux/README.md), `hmawl.exe` on
[Windows](windows/README.md) or `Forget-Me-Not.app` on [macOS](macos/README.md).
Linux also supports a [single-file AppImage](linux/APPIMAGE.md).
You need a complete image of the [US revision 0 disc](../docs/contributing.md#disc-image).
A raw ISO or a lossless RVZ made from the same disc works. The player checks the
full uncompressed contents against the original SHA-1 before starting. Keep
the image available for as long as you play.

The launcher first tries the image you chose last time, then images beside
the program, in the save directory and in `orig/GYWEE9` for development
builds. When it finds none that verify, it opens the system file picker.
Selecting a valid image saves its location in `disc.path`. Canceling leaves
the previous choice alone.

- Put `game.iso` or `game.rvz` beside the program to skip the picker on first launch.
  On macOS, put the disc next to the app, outside its bundle.
- Use `--choose-disc` to select and remember a new image. Pass `--iso PATH`
  or just `PATH` to use a particular image for one session. Both accept RVZ.
- Replays and headless runs never open the picker or read your remembered
  selection. Pass an image path if the disc is outside the search directories.
- For an image that fails verification, check the region, revision and dump.
  Converting a scrubbed image to ISO cannot recover discarded bytes.

The player prepares the graphics used on the title screen during the opening
logos. The bundled `initial_pipeline_cache.db` describes draw settings only.
Aurora compiles them for the local GPU and keeps its writable cache in the
user profile.

## Build on Linux

Start at the repository root. The [portable Linux guide](linux/README.md)
covers packaging. For a local development build, use the following steps.

Install Clang and LLVM (including LLD, llvm-nm, llvm-cxxfilt and llvm-objcopy),
CMake 3.25 or later, Ninja, Cargo, Python 3.10 or later, patch, pkg-config and the
development packages for SDL3, libpng, libavcodec and libavutil.
FFmpeg needs the THP, ADPCM THP and ADPCM DTK decoders.
The first build downloads [Aurora](https://github.com/encounter/aurora), its
graphics dependencies, [nod](https://github.com/encounter/nod) and the Rust
demangler. Use a Vulkan-capable driver.

```sh
./build-linux.sh
build/linux/hmawl
```

The optional argument to [build-linux.sh](../build-linux.sh) must be an
uncompressed ISO. The script verifies it and links it at
`orig/GYWEE9/game.iso`, preserving existing files and links. To use an RVZ,
build without arguments and select the image at launch.

Set `JOBS` to change the default of six parallel build jobs. To configure
the renderer and build with CMake directly, use the following commands.

```sh
CC=clang CXX=clang++ cmake -S . -B build/linux -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build/linux --target hmawl -j 6
```

Keep the three `libwlp*.so` files beside `hmawl`. The game loads them as it
changes scenes. The macOS and Windows builds link these modules into the
player and initialize them when the game requests them.

## Saves and settings

Creating a file at New Game prepares an empty card. Save in the diary by
the bed, then choose Continue next time. Both diary entries share one
`GYWEE9.awlcard` file. Close the game and back up that file before updating
or moving a farm. This is a private card format. Keep it separate from
Dolphin memory cards.

| System | Default folder |
| --- | --- |
| Linux | `~/.local/share/forget-me-not` |
| Windows | `%APPDATA%\forget-me-not` |
| macOS | `~/Library/Application Support/Forget-Me-Not` |

On Linux and macOS, an absolute `XDG_DATA_HOME` moves the default folder to
`$XDG_DATA_HOME/forget-me-not`. Pass `--card DIRECTORY` to use a separate
profile or `--no-card` to leave the slot empty for the session.

- The game stores the button guide and rumble switch per diary entry. The
  sound mode in `GYWEE9.sound` applies to both entries.
- Desktop display, volume, rumble strength and bindings live in `settings.ini`.
  The audio levels are separate from the game's mono or stereo mode.
- Replays, including `--take-over`, and headless sessions start without
  a card unless given `--card`. They ignore desktop preferences. Recorded
  input can overwrite a diary, so give replays a disposable card.

### Transfer a farm with Dolphin

Close the game and back up your card first. In Dolphin, export the US
`GYWEE9` save as a single 47-block GCI, or copy the GCI from its slot A
folder. The [diary converter](diary) moves both entries together. It reads
the original and creates a new file. It never merges or replaces saves.

The standalone converter needs Python 3.9 or newer and no extra packages.
For the commands below, put `Forget-Me-Not-Diary.pyz` beside the launcher
or Mac app and open a terminal in that folder. To build the
converter from source, run `python3 -m native.diary.archive` in the checkout.
It writes the file under `build/`. From the checkout you can also substitute
`python3 -m native.diary` for `python3 Forget-Me-Not-Diary.pyz`.

To import a GCI and play from a separate profile on Linux, run

```sh
python3 Forget-Me-Not-Diary.pyz import "/path/to/farm.gci" "my-farm"
./hmawl --card "my-farm"
```

For Windows, use `py -3` and `hmawl.exe`. On macOS use
`Forget-Me-Not.app/Contents/MacOS/hmawl` to launch with `--card`.
Select Continue and check your farm. To export a card after quitting,
use its `GYWEE9.awlcard` path and a new GCI filename.

```sh
python3 Forget-Me-Not-Diary.pyz export "my-farm/GYWEE9.awlcard" "farm-copy.gci"
```

Import the result into a spare card in Dolphin's Memory Card Manager.
Raw card images, emulator save states and other regions are unsupported.
The converter checks the file, header and occupied diary checksums.
When exporting an older native card, it clears invalid feed counts in
unused barn stalls in the GCI copy. The source card stays unchanged.
Desktop controls and volume settings stay on the computer. See the
[original game test](reference/README.md#first-morning-diary-transfer)
for the controller replay used to verify transfers.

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

## Controls

Use W and S or the left stick to move between New Game and Continue.
Press Space or the south face button to confirm. With the default bindings, the arrow
keys operate both the D-pad and C stick.

| GameCube | Keyboard | SDL gamepad |
| --- | --- | --- |
| Control stick | W A S D | Left stick |
| C stick | Q and E for left and right, I and K for up and down | Right stick |
| D-pad | Arrows | D-pad |
| A, B | Space, either Shift | South, east |
| X, Y | X, Y | West, north |
| Z, Start | F, Enter | Back, Start |
| L, R | R, T | Left and right shoulders |
| Analog triggers | R, T at full pressure | Left and right triggers |

Press X to open the shortcut menu. Use A and D to move between items,
Q and E to change categories, Space to take the item and Shift to put it away.
Press Enter to open the rucksack. The button guide, Town Map and Help icons
follow the most recent keyboard or controller input. To hide the guide, use
the game's own settings. Dialogue and menu instructions use the current
bindings when they open. The alarm uses the right analog trigger, or T by
default on a keyboard. The board tutorial shows the movement keys or stick.
If a binding name is too long for the original text, the game keeps the
disc instructions.

The table shows a US keyboard. The default movement keys use the same
physical positions on other layouts. The labels in the game and options
follow the active layout when the font supports them. For example, on a
French AZERTY keyboard, use Z Q S D to move.

On a GameCube adapter with separate trigger clicks, the face buttons and
Z match their printed letters. The L and R clicks work independently of
analog pressure. Use Z + Start to open options, A to select and B to go
back. The adapter layout requires SDL 3.4 or later, included in the
desktop packages.

If the controller in use disconnects, play pauses. Press Enter or Start to
resume. This first press closes the prompt without triggering an action.
F11 or Alt+Enter toggles fullscreen. Pass `--fullscreen` to start in
fullscreen mode. Hiding or minimizing the window pauses live play and
audio until you restore the window. A replay keeps running.
Headless runs and recorded replays keep the original GameCube artwork
and wording. Live hints resume when you take over a recording.

### Desktop options

Press Esc, the Guide button, or Back + Start together during live play.
The game pauses while you change settings. Use the arrows or WASD to
navigate, Space or Enter to select and Esc to go back. On a standard
controller use the D-pad or left stick, the south button to select and the
east button to go back. The menu shows the buttons on the controller in use.

- **Display** changes the picture and fullscreen mode. The camera widens
  for other aspect ratios while menus stay centered.
- **Sound** adjusts master volume, music, effects and rumble strength.
- **Keyboard** and **Gamepad** reassign controls. Choosing an input that
  already has a binding swaps the two actions. The reset command restores
  the defaults for the current page.

Return to play to save changes. If the profile is read-only, the menu
offers a retry or the option to keep changes for this session.

| Display setting | Choices | Command line |
| --- | --- | --- |
| Aspect ratio | 4:3 (default), 16:9, 16:10 or 21:9 | `--aspect 16:9` |
| Resolution | Auto fits the window. 1x through 4x fix the internal scale. | `--resolution auto` or `--resolution 2` |
| Motion | Original or Smooth 60 fps | `--interpolate` |
| Filtering | Original or anisotropic, up to 16x on suitable textures | `--filtering` |
| Lighting | Original or per-pixel on lit 3D surfaces | `--pixel-lighting` |

The last three settings start at Original. Smooth motion draws an extra
picture between compatible 30 fps frames. It moves the camera, poses and
water without advancing the clock or sampling input twice. It skips cuts,
unchanged poses and late frames. Movies, menus and some effects retain
their original timing. Lower the resolution if motion is uneven.

During live play, press F9 to compare your picture with 1x and the original
filtering and lighting. If you already use 1x or Auto with both effects off,
F9 previews Auto with both effects on. Press it again or open options to
restore your settings. An existing control bound to F9 takes precedence.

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

## Play from a recording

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
new directory to protect earlier captures. With `--interpolate`, an extra
picture drawn immediately before frame 1612 is named `001612.mid.png`.
The numbered pictures and `--screenshot` always capture original game frames.

Substitute `native/tests/barn.py` for `native/tests/opening.py` to start
in the barn holding the first bottle of milk. Use `native/tests/hoe.py`
to begin in the field with the hoe equipped and one square tilled.

## Test without a window

The repository root builds the playable Aurora renderer by default. It can
render offscreen with `--headless` and save a PNG with `--screenshot PATH`.
Configuring `native/` directly enables tests and uses a faster synchronous
GX backend that checks draw commands without rasterizing them. Set
`-DAWL_TEST_ISO=/absolute/path/game.iso` at configure time if your disc is
outside the default location. To test lossless RVZ reads too, set
`-DAWL_NOD=ON -DAWL_TEST_RVZ=/absolute/path/game.rvz`.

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
| `morning` | Reload the first diary entry for each activity. Cook, buy seeds, trade with Van, fish, dig with Carter, play territory and drink milk with Rock. Hatch a chick, ride the horse, order supplies and livestock, ship milk and collect payment. Transfer a card with both slots occupied and reload a planted farm after a GCI transfer. |
| `harvest` | Tend a tomato through ripening, pick the fruit, save and inspect the plant after reloading. |
| `chapter` | Reach marriage and reload the first Chapter 2 diary through a GCI. Carry the child, help Galen clean the grave and meet Tartan. Cross tomato and watermelon seeds, then equip the Gretoma Seed. |
| `breeding`, `digsite`, `room_menus`, `seed_maker` | Load the actual scene modules and exercise selection, cancellation, item counts and transitions back to the room. |
| `cooking` | Load 93 recipes from the disc. Check successful and failed combinations, animations, dish history, experience and level requirements. |
| `number_picker` | Check quantity limits, arrow visibility, confirmation and cancellation. |
| `barn` | Receive milk on frame 14,500, store both bottles, talk to the cow twice and fill the trough. |
| `hoe` | Equip the hoe, leave the shed and check the use count and soil change on separate frames. |

For the longer story check, run the command below. It starts with a fresh
temporary card, reloads diary entries between chapters, checks the autumn
cat visit and plays the credits. Each story checkpoint passes through the
GCI converter in both directions and must match the entire saved card.
When the title returns, the replay loads the last diary, walks across
the farmhouse and checks that the save stayed unchanged.

```sh
python3 -B native/tests/chapter.py build/port/debug/hmawl orig/GYWEE9/game.iso --all
```

To test the playable build, add `-DBUILD_TESTING=ON` when configuring the
repository root and run the same build and CTest commands with `build/linux`.
The launcher replays render offscreen in this configuration. The smaller
component tests still inspect the synchronous GX command stream.
The `between` test compares original pictures and halfway poses. The
`picture` test checks the logo and beach in four lighting and filtering
combinations at twice the 16:9 resolution. Both check the gameplay trace.

With `xvfb-run` present at configure time, the Linux renderer also registers
`live_input`, `live_options` and `live_picker`. They use private X servers and
temporary profiles. Install Pillow 9.1+ for the menu image checks and Zenity
and xdotool for the picker. [performance.py](tests/performance.py) measures
cold and warm launches, frame timings and scene transitions on Linux.

For the statically linked builds, `static-bindings` checks the scene aliases
and `static-abi` checks argument types and positions without running the
target binary. The `modules` test exercises loading, teardown, and reopening
the scenes on the target. The experimental [Android ARM64 runner](android/README.md)
uses the same scene loader with a raw ISO and no display backend.

The [Dolphin capture guide](reference/README.md) explains how to compare
each frame against the original game. Native loading can take fewer video
retraces. Compare game state at the same completed frame.

To compare two desktop builds, run the [farm replay](tests/portability.py)
on each and compare the six lines of output. Use Python 3.10 or later.

```sh
python3 -B native/tests/portability.py build/linux/hmawl orig/GYWEE9/game.iso
```

The replay creates a temporary card, starts a farm, plants a tomato,
saves and reloads. It checks key events and prints SHA-256 hashes for all
22,156 game updates and three card snapshots. Only line endings and the
card's four-byte file timestamp may differ across systems. Reloading must
leave the card byte for byte unchanged.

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
