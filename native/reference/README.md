# GYWEE9 cold boot reference

Run from the repository root with Python 3.10+, NumPy, Pillow, Dolphin 2609
(`dolphin-emu`), Bubblewrap, gamescope, Xwayland and a Vulkan GPU on x86-64 Linux.
Use a fresh output directory for each run. The default ISO is `orig/GYWEE9/game.iso`.

```sh
python3 -B -m native.reference.capture build/port/reference
python3 -B -m native.reference.capture build/port/repeat
diff -qr --exclude=dolphin.log build/port/reference build/port/repeat
```

The capture verifies the ISO, mounts it read-only and launches Dolphin on a
private headless display. Its temporary profile has a blank card in slot A,
no host controllers, no network and no audio output or dumps. A generated DTM
sets the clock to 2004-01-01 UTC, selects New Game and continues without saving.
All outputs, especially game images, belong in ignored `build/` directories.

## Check native pictures against Dolphin

Build the [playable Aurora target](../../README.md) first. The following commands
capture six routes from the original disc, then replay each tape offscreen with
a fresh native card. Reuse the Dolphin directory across builds. Give each check
a new output directory to preserve the previous pictures and report.

```sh
python3 -B -m native.reference.visual capture build/visual/dolphin
python3 -B -m native.reference.visual check build/visual/dolphin build/visual/native \
    --binary build/linux/hmawl
```

For a short cold boot, add `--route beach` to both commands. This checks 13
pictures and 1,800 game frames. Repeat `--route` to select multiple routes.
Both commands accept `--iso PATH`. Keep these captures private.

| Route | Game frames | Pictures | What to inspect |
| --- | ---: | ---: | --- |
| `field` | 17,600 | 311 | Logos, title, opening, names, tools, watering and planting |
| `shipping` | 16,800 | 85 | Milking, foreground transparency, ledger and dairy bin |
| `orders` | 17,300 | 30 | Medicine, quantity, price, confirmation and cancellation |
| `stall` | 17,500 | 25 | Sheep selection, stall plan, reservation and refund |
| `farm` | 15,200 | 15 | Takakura conversation and movement |
| `sleep` | 14,243 | 16 | Bedside choices, save prompt, dream and waking up |
| Total | 98,643 | 482 | Shared opening pictures counted once |

Each replay must match the original game state throughout the route. The
picture check compares the same completed frame at 640x448. The native PNG
comes from the embedded framebuffer before the display copy. [xfb.py](xfb.py)
applies the NTSC vertical filter and Dolphin 2609's YUV 4:2:2 conversion before
decoding to RGB. There is no cropping, image alignment or frame search.

`results.tsv` reports three limits on the absolute differences in 8-bit RGB.
The mean must be at most 3 across the image and at most 8.5 in every 80x64
tile. At most 1.5% of pixels can differ by more than 32 in any channel.
The local limit catches errors such as the striped foreground mask on the
walk to the stockroom, even when most of the picture matches. A failing
picture writes `diff-NNNNNN.png` with Dolphin, native scanout and six times
the absolute difference from left to right. Missing pictures, incomplete
traces and failed comparisons return a nonzero exit status.

The tests for conversion, thresholds, diary records and incomplete inputs need
only Python, NumPy and Pillow.

```sh
python3 -B -m unittest native.reference.test_xfb native.reference.test_visual native.reference.test_diary
```

## Reading a capture

`trace.txt` records decimal fields after each `HSD_PadRenewStatus`. The first
completed frame is 1. `scene`, `mode` and `next` come from the scene controller.
`events` is the mask passed to its update. `elapsed_ms` comes from the game
clock. `rng` is the unsigned seed shared by game systems at `0x803494B8`.
`buttons`, `pressed`, `released` and `repeat` come from HSD pad 0.
`interval` is the requested retraces per frame. The VI counters measure
update entry, GX copy, VI buffer selection, PADRead return and completion
(`vi_start`, `vi_copy`, `vi_next`, `vi_pad`, `vi`). Loads can span many retraces.
`xfb` indexes the current VI buffer. PNGs decode that buffer at 640x448 in
limited-range BT.601. Frame 1 skips the flush and has no valid image yet.

`events.tsv` retains individual calls, including multiple requests on one
frame. Its argument is the target scene ID, update mask, buffer address or
black flag when applicable. `new-game.tape` records the raw controller samples
before HSD processing for native replay. Tape index 0 is sampled at the end
of frame 1 and affects the next update.

| Completed frame | VI | Observation |
| ---: | ---: | --- |
| 1 | 36 | Scene 41, initial unflushed buffer |
| 2 | 37 | First flushed black frame |
| 3 | 38 | First visible logo pixels |
| 201, 451, 751 | 236, 486, 786 | Nintendo, Natsume, Marvelous |
| 1013 | 1375 | Scene 42, title, interval changes to 2 |
| 1111 | 1571 | New Game selected on title |
| 1137 | 1649 | Scene 43, card prompt, interval 1 |
| 1440 | 2187 | Scene 0, initialization, interval 2 |
| 1441 | 2318 | Scene 2 requests 3 then 4 |
| 1442 | 2339 | Scene 4 mode 1 |
| 1751 | 2957 | First dialog on the beach |

These are emulator observations with normal DVD speed. Compare game state by
frame first. Compare VI counts separately to identify load and scheduling drift.

## Full opening

```sh
python3 -B -m native.reference.capture --opening build/port/opening
```

This route runs for 13,700 frames. It advances the dialogue, accepts the default
choices, names the dog, cow, farm and farmer `AAAAAAA`, then walks indoors.
Starting at frame 1441, `trace.txt` includes the event manager's `event` ID,
`trigger` type, `first` and `second` arguments and `state`. The interpreter
provides `pc`, `status`, `message` and `reply`. The game clock supplies `ticks`.
`room`, `x`, `y` and `z` come from the player's saved position in slot zero.
`item` is the signed held item ID at `gSaveGame + 0x11CC4` (0 for empty hands).

In `events.tsv`, `message` records the group and index, `choice` the option count
and zero-based default, and `name_slot` and `set_name` the save index.
`move` marks entry into player movement.

| Completed frame | VI | Observation |
| ---: | ---: | --- |
| 1657 | 2769 | Beach message 42/446 at PC 62 |
| 5135 | 9725 | Two choices, default 0 |
| 5458, 7388 | 10224, 13984 | Dog and cow names saved at indices 53 and 37 |
| 8426, 9252 | 15944, 17464 | Farm and farmer names saved at indices 3 and 0 |
| 13404 | 25886 | Opening script stops at PC 5284 |
| 13405 | 25888 | Scene 6 requested, room 3, clock 180020 |
| 13406 | 25960 | Scene 6 mode 3 |
| 13465 | 26078 | Player enters movement |
| 13526, 13556 | 26200, 26260 | Stick right for 20 samples, then down for 15 |
| 13527, 13557 | 26202, 26262 | First displacement in each direction |
| 13700 | 26548 | At rest near (2.599757, 0, -2.540843), clock 185280 |

The original game reports nine `GEOSetTexture` warnings at frame 12457
and one at frame 13406. These also appear in the native log.

## Farm conversation

```sh
python3 -B -m native.reference.capture --farm build/port/farm
```

This route follows the full opening, walks out of the house and speaks to
Takakura in the yard. In `events.tsv`, `try_event` records the event ID and
its two arguments. `dialogue` records the group and index passed to
`TryOpenDialogueWindow`. The capture checks that movement resumes with the
clock advancing after the conversation.

| Completed frame | VI | Observation |
| ---: | ---: | --- |
| 13774 | 26696 | Press A at the front door |
| 13836, 13837 | 26820, 26838 | Request and enter scene 4, mode 1 |
| 13896 | 26956 | Movement resumes outside |
| 13979 | 27122 | Event 403 begins with actor 7, interpreter paused |
| 13982 | 27128 | Takakura message 35/153 at PC 1693, clock 188740 |
| 14834, 14835 | 28832, 28834 | Script stops at PC 4769 and the clock resumes |
| 14894 | 28952 | Player reenters movement |
| 15200 | 29564 | At rest near (167.343063, 12.572294, 131.865067), clock 196060 |

## First sleep

```sh
python3 -B -m native.reference.capture --sleep build/port/sleep
```

After the introduction, this route walks to the bedside table, selects Sleep
and declines the save prompt. The player wakes up in the same room six hours
later. The capture checks for movement after returning from scene 28.

| Completed frame | VI | Observation |
| ---: | ---: | --- |
| 13545 | 26238 | Three choices with Sleep selected |
| 13616, 13620 | 26380, 26388 | Save prompt 51/152 and two choices |
| 13702 | 26552 | Confirm No |
| 13715, 13716 | 26578, 26628 | Request and enter scene 28 |
| 13917 | 26918 | Return to scene 6, mode 3, clock 397800 |
| 13976 | 27036 | Movement resumes, clock 398360 |
| 14243 | 27570 | At rest near (-1, 0, -6.28), clock 403700 |

The dream loops a 29-frame movie at 29.97 fps. Its clock advances on video
retraces while the scene animation advances on game frames. By the draw at
frame 13,800, Dolphin had accumulated 17 more retraces than native since
entering the dream. The movie clocks read 50 and 41, but the players showed
pictures 48 and 41. The gap grew to 21 retraces by frame 13,804. Both games
returned to the house on the same frame.

Ten game updates took 22 extra retraces in Dolphin. Native took one extra.
Fourteen of the 22 interrupted resident path searches, including all five
at frame 13,803. An isolated native replay using Dolphin's retrace intervals
matched all 201 movie clock readings. The original player held the previous
picture four times while waiting for a decoded frame. The replay did so
once. With frame availability inferred from the recorded THP decode calls
and interrupt stacks, the replay also matched all 201 picture selections.

The three selected dream pictures pass the same limits as the rest of the
suite. A separate sweep of frames 13,717 through 13,916 found 11 pictures
over the tile limit after the timing diverged. The worst tile measured 9.30
at frame 13,818. This is a known difference in the moving texture.

## First-morning diary transfer

The following route writes a real first-slot diary on the original disc's
save screen. It starts with a blank card, follows the opening and selects
Save at the bedside table. Use a new private output directory on each run.

```sh
python3 -B -m native.reference.diary build/visual/first-morning
python3 -B -m native.reference.diary build/visual/continue \
    --gci build/visual/first-morning/GYWEE9.gci
```

Use `--gci` with an exported native diary to check the reverse transfer.
Dolphin gets a temporary copy in its own slot A. The original input stays
outside that profile. This route expects slot one to start in the farmhouse
bedroom at the diary. It selects Continue, checks the farmer and farm names,
position and clock against the GCI, walks away and back, then saves again.

Each run records scene entries, movement, game time and card writes in
`events.tsv`. The resulting `GYWEE9.gci` must contain the next save sequence.
All 47 blocks must match the bytes the game submitted to the card. The names,
clock and player position must match the live game when play resumes.
Keep both GCI files and all pictures in ignored `build/` directories.

These runs used the original game and private test cards on Dolphin 2609.
The return frame varies with the input save.

| Starting card | Start tick | Saved tick | Return frame |
| --- | ---: | ---: | ---: |
| Blank, new game | 180020 | 182120 | 15042 |
| Native first-morning save | 182120 | 184400 | 2938 |
| Native save with a watered tomato | 224620 | 226900 | 2938 |
| Native save with a hen, a rooster and a chick | 8125700 | 8127920 | 2935 |
| Chapter 2, after marriage | 34744360 | 34746280 | 2916 |
| Chapter 6, final day | 344796900 | 344799080 | 2932 |
| Chapter 6, re-exported through the port | 344799080 | 344801260 | 2932 |

On the last day the GameCube wrote a live pet collision pointer into the
diary. The [converter](../diary/ledger.py) clears that address and updates
the two affected checksums. These were the only 12 bytes that changed on
re-export. Importing the result produced the same native save. The last
row verifies that the original game can load and save it again.

## Barn and milking

```sh
python3 -B -m native.reference.capture --barn build/port/barn
```

After leaving the house, walk to the west barn door and approach the starter
cow from the side. The capture checks that milking starts with empty hands
and ends with milk in hand. In `events.tsv`, `milk`, `yield` and `collect`
mark the start of milking, the yield callback and each collection motion.

| Completed frame | VI | Observation |
| ---: | ---: | --- |
| 14053 | 27270 | Press A at the barn door |
| 14118, 14119 | 27400, 27437 | Request and enter scene 6, mode 7, room 7 |
| 14178 | 27555 | Movement resumes in the barn |
| 14342, 14343 | 27883, 27885 | Press A and begin milking by hand |
| 14420, 14460 | 28039, 28119 | Receive yield and start the two collection motions |
| 14500 | 28199 | First frame holding milk, `item=8`, clock 197460 |
| 14583 | 28365 | Holding milk near (-2.519842, 0, -6.329599), clock 199120 |

## Ship both bottles

```sh
python3 -B -m native.reference.capture --shipping build/port/shipping
```

Continue from milking, put both bottles in the rucksack and walk from the
barn to the stockroom. Open the ledger, cycle the three reports and move
both bottles into the dairy bin. From frame 14583, `bin_milk` counts item 8
across all 50 slots in the bin.

| Completed frame | VI | Observation |
| ---: | ---: | --- |
| 14611, 14653, 14771 | 28421, 28505, 28741 | Store the first bottle, pick up the second and store it |
| 14995 | 29204 | Back outside, room 1 |
| 15279 | 29798 | Enter the stockroom, room 10 |
| 15474 | 30217 | Open the ledger in scene 19 |
| 16314 | 31065 | The bin count changes from 0 to 2 |
| 16419 | 31195 | Return to the stockroom with both bottles in the bin |
| 16800 | 31957 | Clock 219280, bin count still 2 |

## Order and cancel Animal Medicine

```sh
python3 -B -m native.reference.capture --orders build/port/orders
```

Follow the same path to the stockroom and press Z in the ledger. The first
order slot holds one Animal Medicine until the player opens the form a
second time and cancels. The trace includes `money`, `order_item` and
`order_qty` from the save in memory. The amount changes when the form closes.

| Completed frame | VI | Observation |
| ---: | ---: | --- |
| 15706 | 30449 | Press Z with 3,000 G and an empty slot |
| 16119 | 30879 | Accept the purchase |
| 16280 | 31040 | Balance 2,800 G, item 5, quantity 1 |
| 16431 | 31396 | Reopen the ledger with the same balance and order |
| 16925 | 31908 | Balance 3,000 G, slot empty |
| 17300 | 32681 | Back in the stockroom, clock 220820 |

## Reserve a barn stall

```sh
python3 -B -m native.reference.capture --stall build/port/stall
```

Buy a sheep, select the stall beside the starter cow and cancel the order
on the next visit. The trace records `money`, `order_animal` (24 for a sheep,
31 for no order) and `reserved_stall` (zero-based, or -1 when none is reserved).
The game releases the stall before it refunds the purchase.

| Completed frame | VI | Observation |
| ---: | ---: | --- |
| 16076 | 30836 | Sheep ordered, balance 1,500 G |
| 16200 | 30974 | Move right on the barn plan |
| 16314 | 31088 | Second stall reserved |
| 16647 | 31650 | Reopen the ledger with the reservation intact |
| 17054 | 32076 | Stall free, balance still 1,500 G |
| 17155 | 32177 | Order cleared, balance 3,000 G |
| 17500 | 32891 | Back in the stockroom, clock 220660 |

## Plant a tomato

```sh
python3 -B -m native.reference.capture --field build/port/field
```

This route starts a new game and walks from the farmhouse to the shed.
It inspects the tomato seed, takes one from the shelf and collects the hoe
and watering can. The control stick selects the hoe in the shortcut menu.
The C stick switches to the seed category.

From frame 13941, the capture also reads the water left in the can and all
210 saved plots. `water` is the highest moisture across the field. `wet`,
`tilled`, `planted` and `wet_crops` count plots in each state. The last
counter only includes plots with both a seed and moisture.

| Completed frame | VI | Observation |
| ---: | ---: | --- |
| 14283 | 27784 | Open the shelf in scene 26 |
| 15192, 15681 | 28970, 29730 | Take the hoe, then the can |
| 16291 | 30898 | Fill the can to 35 |
| 16575 | 31466 | One plot reaches 9000 moisture, 34 uses left |
| 16869 | 32054 | Finish tilling the plot |
| 17115 | 32546 | Take tomato seed 283 from the rucksack |
| 17197, 17227 | 32710, 32770 | Set the seed, then finish planting with empty hands |
| 17600 | 33516 | One planted plot with 8538 moisture |

## Compare a native run

Use the same capture directory for the controller tape and reference trace.
Choose an empty card directory for each replay.

```sh
run=$(mktemp -d build/port/replay-XXXXXX)
build/port/debug/hmawl --headless --trace --card "$run/card" \
    --replay build/port/opening/new-game.tape > "$run/native.log"
python3 -m native.reference.compare build/port/opening/trace.txt "$run/native.log"
```

The comparison requires continuous, equally long traces. It checks the scene,
input, events and game time on every frame, plus the random seed, script state,
clock, room, player position, held item, field, shipping and order state wherever
recorded by Dolphin. Older captures without `rng` or `item` still work. Coordinates must agree as 32-bit
floats. The final and largest VI differences are reported separately because
native loading can finish in fewer retraces.
