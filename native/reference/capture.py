"""Trace GYWEE9 revision 0 from cold boot through the opening or a farm activity."""

import argparse
import itertools
import struct
from enum import Enum
from pathlib import Path

import numpy as np
from PIL import Image

from tools.setup_disc import ROOT, extract

from .dolphin import Debugger, run
from .xfb import decode

# DOL addresses in config/GYWEE9/symbols.txt, plus two return sites in main
# and HSD_PadRenewRawStatus. No instructions or data are patched in the guest.
STOPS = {
    0x8000AA54: "main",
    0x8017755C: "update",
    0x8017767C: "request",
    0x8017775C: "request_mode",
    0x80177D30: "enter",
    0x801CED04: "copy",
    0x801BF68C: "next",
    0x801BF6F8: "black",
    0x801BF55C: "flush",
    0x8017A304: "advance",
    0x80212744: "pad",
    0x8000AD3C: "complete",
}
SHOTS = {2, 3, 18, 201, 451, 751, 1012, 1013, 1014, 1015, 1026, 1111,
         1201, 1321, 1401, 1442, 1471, 1611, 1751}


class Route(Enum):
    BEACH = 1800
    OPENING = 13700
    FARM = 15200
    SLEEP = 14243
    DIARY = 15500
    CONTINUE = 3650
    BARN = 14583
    SHIPPING = 16800
    ORDERS = 17300
    STALL = 17500
    FIELD = 17600


ORDER_ROUTES = (Route.ORDERS, Route.STALL)
STOCKROOM = (Route.SHIPPING, *ORDER_ROUTES)
BARN_ROUTES = (Route.BARN, *STOCKROOM)
BARN_SHOTS = {13774, 13836, 13837, 13896, 13941, 14019, 14053, 14118, 14119, 14178,
              14215, 14291, 14315, 14342, 14343, 14380, 14420, 14460, 14499, 14500,
              14520, Route.BARN.value}
BARN_STOPS = {
    0x80036ADC: "milk",
    0x80036C70: "collect",
    0x800385F8: "yield",
    0x80036E84: "milk_failed",
}
SLEEP_SHOTS = {13526, 13542, 13589, 13614, 13650, 13691, 13702, 13715, 13716,
               13790, 13899, 13916, 13917, 13978, Route.SLEEP.value}
FARM_SHOTS = {13740, 13774, 13836, 13837, 13896, 13967, 13979, 13982, 14036,
              14125, 14250, 14480, 14832, 14834, 14894, 15000, Route.FARM.value}
EXTENDED_STOPS = {
    0x801020E4: "dialogue",
    0x8010AAC4: "try_event",
}
OPENING_SHOTS = {13405, 13406, 13465, 13525, 13536, 13550, 13568, 13590, Route.OPENING.value}
OPENING_STOPS = {
    0x80113864: "message",
    0x80105110: "choice",
    0x801132D4: "name_slot",
    0x800FB1B4: "set_name",
    0x80042C7C: "move",
}


def movie(route: Route = Route.BEACH) -> bytes:
    """Dolphin 2609 Core/Movie.h, one connected GC pad, fixed RTC and slot A."""
    polls = {Route.BEACH: 20000, Route.FIELD: 68000, Route.SHIPPING: 66000,
             Route.ORDERS: 68000, Route.STALL: 68000}.get(route, 60000)
    header = bytearray(256)
    struct.pack_into("<4s6sBBBQQ", header, 0, b"DTM\x1a", b"GYWEE9", 0, 1, 0, polls // 2, polls)
    struct.pack_into("<16s", header, 81, b"Vulkan")
    struct.pack_into("<Q", header, 129, 1072915200)  # 2004-01-01 UTC
    header[137] = 1  # Load the movie config before choosing a card region.
    header[141] = 1  # DSP HLE
    header[143] = 1  # JIT64
    header[146] = 1  # EFB copies to texture, XFB copies to RAM
    header[151:153] = bytes((1, route is not Route.CONTINUE))  # Card A, clear save
    header[159:161] = bytes((1, 1))  # Follow branches, FMA
    struct.pack_into("<Q", header, 237, 2**63 - 1)  # Stop by poll count, not ticks.
    # DTM indices count SI polls. The replay tape below uses actual PADRead
    # results, so variable game intervals and synchronous loads stay aligned.
    pad = struct.Struct("<H6B")
    neutral = pad.pack(0x4000, 0, 0, 128, 128, 128, 128)
    confirm = pad.pack(0x4002, 0, 0, 128, 128, 128, 128)
    up = pad.pack(0x4000, 0, 0, 128, 210, 128, 128)
    left = pad.pack(0x4000, 0, 0, 46, 128, 128, 128)
    right = pad.pack(0x4000, 0, 0, 210, 128, 128, 128)
    down = pad.pack(0x4000, 0, 0, 128, 46, 128, 128)
    inputs = bytearray(neutral * polls)

    def hold(poll: int, sample: bytes, count: int = 8) -> None:
        inputs[poll * pad.size:(poll + count) * pad.size] = sample * count

    def save_at_bedside(poll: int) -> None:
        # Open the diary, choose Save, then select card A and the first entry.
        hold(poll, confirm)
        hold(poll + 288, down, 12)
        hold(poll + 340, confirm)
        hold(poll + 1136, confirm)
        hold(poll + 1636, confirm)
        # Confirm creation or overwrite. Creating a new file also writes all
        # 47 blocks before the game allows the first entry to be selected.
        confirms = ((1936, 2296, 2596, 2896, 3196) if route is Route.DIARY else
                    (1936, 2236, 2536, 2836))
        for offset in confirms:
            hold(poll + offset, up)
            hold(poll + offset + 40, confirm)

    if route is Route.CONTINUE:
        # Title, Continue, card A, first entry. Walk away and back to the diary.
        hold(3080, down, 16)
        for poll in (3200, 3550, 3900):
            hold(poll, confirm)
        hold(5200, down, 40)
        hold(5280, up, 60)
        save_at_bedside(5400)
        return bytes(header + inputs)

    # New Game, advance message, decline file creation, choose Yes, confirm.
    for poll, sample in ((3200, confirm), (3550, confirm), (3710, confirm),
                         (3830, up), (3870, confirm)):
        hold(poll, sample)
    if route is not Route.BEACH:
        # Advance dialog, accept the default choices and fill each name.
        for poll in range(6000, 51800, 40):
            hold(poll, confirm)
    if route is Route.DIARY:
        hold(52400, up, 24)
        save_at_bedside(52464)
    elif route is Route.SLEEP:
        # Walk to the bedside table, choose Sleep and continue without saving.
        hold(52400, up, 24)
        hold(52464, confirm)
        hold(52752, confirm)
        hold(53060, down, 12)
        hold(53104, confirm)
    elif route is not Route.BEACH:
        # After EnterPlayerMovement, walk right and then toward the camera.
        hold(52400, right, 80)
        hold(52520, down, 60)
    if route in (Route.FARM, Route.FIELD, *BARN_ROUTES):
        # Cross the room, face the front door and step onto the farm.
        hold(53156, left, 104)
        hold(53308, down, 48)
        hold(53392, confirm)
    if route is Route.FIELD:
        cancel = pad.pack(0x4004, 0, 0, 128, 128, 128, 128)
        shortcut = pad.pack(0x4008, 0, 0, 128, 128, 128, 128)
        inspect = pad.pack(0x4010, 0, 0, 128, 128, 128, 128)
        category = pad.pack(0x4000, 0, 0, 128, 128, 210, 128)
        # Enter the shed and turn toward the seed shelf.
        hold(54092, down, 204)
        hold(54336, right, 48)
        hold(54432, confirm)
        hold(55200, up, 84)
        hold(55324, right, 32)
        hold(55396, confirm)
        # Shelf and rack menus poll twice as often as the field. Inspect
        # the tomato seed, transfer one of the two and walk to the rack.
        for poll, sample in ((55840, down), (55864, down), (55888, inspect), (56052, cancel),
                             (56176, confirm), (56240, confirm), (56304, down), (56328, confirm),
                             (56452, cancel)):
            hold(poll, sample, 4)
        hold(57000, left, 60)
        hold(57100, down, 52)
        hold(57192, left, 12)
        hold(57244, confirm)
        # Take the hoe, stow it and take the watering can.
        for poll in range(57700, 57821, 20):
            hold(poll, right, 4)
        for poll in (57848, 57932, 58016):
            hold(poll, confirm, 4)
        hold(58100, cancel, 4)
        hold(58600, cancel)
        hold(58868, confirm)
        hold(59340, right, 4)
        for poll in (59368, 59452, 59536):
            hold(poll, confirm, 4)
        hold(59620, cancel, 4)
        # Leave the shed, fill the can and water the plot.
        hold(60160, right, 32)
        hold(60232, down, 36)
        hold(60308, confirm)
        hold(61100, left, 116)
        hold(61248, up, 504)
        hold(61792, confirm)
        hold(62160, down, 228)
        hold(62420, left, 132)
        hold(62584, up, 64)
        hold(62688, confirm)
        # Switch to the hoe by slot and the tomato seed by category.
        for poll, sample in ((63076, cancel), (63344, shortcut), (63528, right), (63592, right),
                             (63656, confirm), (63984, confirm), (64492, cancel), (64760, shortcut),
                             (64944, category), (65008, category), (65088, confirm), (65416, confirm)):
            hold(poll, sample)
    if route in BARN_ROUTES:
        # Walk south to the west barn door, turn right and enter.
        hold(54092, down, 312)
        hold(54444, right, 48)
        hold(54540, confirm)
        # Reach the cow's side, face it and milk by hand.
        hold(55260, down, 304)
        hold(55604, left, 56)
        hold(55700, down, 20)
        hold(55768, confirm)
    if route in STOCKROOM:
        cancel = pad.pack(0x4004, 0, 0, 128, 128, 128, 128)
        # Store both bottles and leave through the barn door.
        hold(56736, cancel)
        hold(56964, up, 4)
        hold(57008, confirm)
        hold(57376, cancel)
        hold(57604, up, 308)
        hold(57952, right, 56)
        hold(58048, up, 48)
        hold(58136, confirm)
        # Cross the path to the stockroom and open the ledger.
        hold(59000, left, 48)
        hold(59088, down, 108)
        hold(59236, confirm)
        hold(60100, left, 32)
        hold(60172, up, 32)
        hold(60244, confirm)
    if route is Route.SHIPPING:
        previous = pad.pack(0x4000, 0, 0, 128, 128, 46, 128)
        following = pad.pack(0x4000, 0, 0, 128, 128, 210, 128)
        # Cycle the three tabs, select the dairy bin and transfer both bottles.
        for poll, sample in ((60900, following), (61100, following), (61300, previous),
                             (61400, previous), (61500, down), (61544, left), (61608, confirm),
                             (61924, confirm), (62026, confirm), (62130, confirm), (62300, cancel)):
            hold(poll, sample, 4)
    if route in ORDER_ROUTES:
        order_form = pad.pack(0x4020, 0, 0, 128, 128, 128, 128)
        hold(60900, order_form, 4)
    if route is Route.ORDERS:
        # Buy one Animal Medicine, leave the form, then reopen it and cancel the order.
        for poll, sample in ((61160, down), (61212, confirm),
                             (61336, down), (61388, confirm), (61512, confirm),
                             (61636, confirm), (61760, confirm), (62044, cancel),
                             (62600, confirm), (63120, order_form), (63400, down),
                             (63452, confirm), (63616, confirm), (63780, cancel)):
            hold(poll, sample, 4)
    if route is Route.STALL:
        # Select a sheep, reserve the second stall and cancel on the next visit.
        for poll, sample in ((61160, confirm), (61284, down), (61320, confirm),
                             (61454, confirm), (61628, confirm), (61950, right),
                             (61994, confirm), (62168, confirm), (62460, cancel),
                             (63110, confirm), (63670, order_form), (63960, confirm),
                             (64144, confirm), (64318, cancel)):
            hold(poll, sample, 4)
    if route is Route.FARM:
        for poll in (53536, 53752):
            hold(poll, confirm)
        # Meet Takakura on his way home and advance his introduction.
        hold(53948, pad.pack(0x4000, 0, 0, 119, 47, 128, 128), 276)
        for poll in (54196, 54212):
            hold(poll, pad.pack(0x4002, 0, 0, 119, 47, 128, 128))
        for poll in (54228, 54244, 54260, 54444, 54672, 54900, 55136, 55376, 55616):
            hold(poll, confirm)
        hold(55968, pad.pack(0x4008, 0, 0, 128, 128, 128, 128))
        hold(56248, pad.pack(0x4004, 0, 0, 128, 128, 128, 128))
        for poll in range(56916, 58600, 240):
            hold(poll, confirm)
    return bytes(header + inputs)


def pad_sample(debug: Debugger, stack: int) -> str:
    # PADStatus[0] at sp+8, before HSD dead zones, normalization and repeats.
    raw = debug.read(stack + 8, 11)
    buttons, x, y, cx, cy, left, right, a, b, error = struct.unpack(">H4b4Bb", raw)
    sticks = (x, y, cx, cy)
    if error or a or b or max(map(abs, sticks)) > 82:
        raise ValueError(f"PADRead sample {raw.hex()} cannot be represented by native/sdk/hsd.cpp")
    axes = [axis / 82 for axis in sticks] + [left / 255, right / 255]
    return f"0x{buttons:x} " + " ".join(f"{axis:.9g}" for axis in axes)


def save_xfb(debug: Debugger, address: int, path: Path) -> None:
    # NTSC 640x480 with 16 lines of overscan removed at each edge.
    raw = debug.read(address, 640 * 448 * 2)
    pixels = np.frombuffer(raw, dtype=np.uint8).reshape(448, 640, 2)
    Image.fromarray(decode(pixels)).save(path)


def game_state(debug: Debugger) -> dict[str, int | float]:
    manager = debug.word(0x803491BC)  # gEventManager
    save = debug.word(0x803491CC)  # gSaveGame
    clock = debug.word(0x80349218)  # gClock
    if not manager or not save or not clock:
        return {}
    # EventManager embeds the EventInterpreter at 0x60.
    event, trigger, first, second, state = struct.unpack(">5i", debug.read(manager + 0x4564, 20))
    pc = debug.word(manager + 0x60 + 0x0C)
    status, message, reply = struct.unpack(">3i", debug.read(manager + 0x60 + 0x52C, 12))
    # PlayerStatus::item in the original SaveGame, distinct from carried at 0x11CC8.
    item, = struct.unpack(">i", debug.read(save + 0x11CC4, 4))
    # SavedPositions, player slot zero.
    x, y, z = struct.unpack(">3f", debug.read(save + 0x29C78, 12))
    room = struct.unpack(">i", debug.read(save + 0x2A290, 4))[0]
    return dict(event=event, trigger=trigger, first=first, second=second, state=state,
                pc=pc, status=status, message=message, reply=reply, ticks=debug.word(clock),
                room=room, x=x, y=y, z=z, item=item)


def field_state(debug: Debugger) -> dict[str, int]:
    save = debug.word(0x803491CC)
    can, = struct.unpack(">h", debug.read(save + 0x27E4C, 2))
    # GetSavedCropRecord indexes 210 CropSave records at offset 0x16064.
    # Only the seed, soil state and water are needed for this route.
    plot = struct.Struct(">4xhxB2xH336x")
    records = debug.read(save + 0x16064, 210 * plot.size)
    tilled = wet = planted = wet_crops = water = 0
    for seed, soil, moisture in plot.iter_unpack(records):
        tilled += soil == 2
        wet += moisture != 0
        planted += seed != 0
        wet_crops += seed != 0 and moisture != 0
        water = max(water, moisture)
    return dict(can=can, tilled=tilled, wet=wet, planted=planted, wet_crops=wet_crops, water=water)


def dairy_bin(debug: Debugger) -> int:
    # GetEventDairyStorage returns the BoxOwner. TransferBoxItemsToStock
    # follows its box pointer to the 50 four-byte ProductBox slots.
    save = debug.word(0x803491CC)
    box = debug.word(save + 0x1119C + 8)
    capacity, entries = struct.unpack(">II", debug.read(box + 12, 8))
    if capacity != 50:
        raise ValueError(f"Expected 50 dairy bin slots, got {capacity}")
    slots = debug.read(entries, 4 * capacity)
    return sum(quantity for item, quantity in struct.iter_unpack(">hbx", slots) if item == 8)


def order_state(debug: Debugger, route: Route) -> dict[str, int]:
    save = debug.word(0x803491CC)
    money = debug.word(save + 0x11A14 + 4)
    if route is Route.STALL:
        # The first word of OrderSelection points to its virtual OrderList base.
        order = debug.word(save + 0x111DC)
        animal = debug.read(order + 0x2E, 1)[0]
        # Barn::Find searches the eight stall records for the pending purchase (0x42).
        stalls = debug.read(save + 0x123D0 + 0x10, 8 * 24)
        reserved = next((i for i, (actor,) in enumerate(struct.iter_unpack(">i20x", stalls))
                         if actor == 0x42), -1)
        return dict(money=money, order_animal=animal, reserved_stall=reserved)
    # GetOrderSelectionItem and GetOrderSelectionQuantity read slot zero at +8 and +12.
    item, quantity = struct.unpack(">ih", debug.read(save + 0x111DC + 8, 6))
    return dict(money=money, order_item=item, order_qty=quantity)


def capture(debug: Debugger, output: Path, route: Route = Route.BEACH, *,
            checkpoints: set[int] | None = None) -> None:
    opening = route is not Route.BEACH
    stops = STOPS | OPENING_STOPS if opening else STOPS
    shots = SHOTS.copy()
    if route in (Route.FARM, Route.SLEEP):
        stops.update(EXTENDED_STOPS)
        shots.update(FARM_SHOTS if route is Route.FARM else SLEEP_SHOTS)
    elif route in BARN_ROUTES:
        stops.update(BARN_STOPS)
        shots.update(BARN_SHOTS)
        if route in STOCKROOM:
            shots.update(range(15500, route.value + 1, 50))
    elif route is Route.FIELD:
        shots.add(Route.FIELD.value)
    debug.watch(stops)
    samples = []
    entered = []
    movement_origin = None
    moved = False
    conversation_time = None
    milking = False
    ordered = False
    resumed = False
    with (output / "trace.txt").open("w") as trace, (output / "events.tsv").open("w") as log:
        print("frame\tvi\tevent\targument", file=log)
        for frame in range(1, route.value + 1):
            times = {}
            while True:
                pc, stack = debug.resume()
                event = stops[pc]
                vi = debug.word(0x8034975C)  # retraceCount
                times[event] = vi
                argument = ""
                if event == "update":
                    controller = debug.register(3)
                    events = debug.register(4)
                    argument = str(events)
                elif event in ("request", "request_mode", "enter"):
                    argument = str(debug.register(4))
                    if event == "enter":
                        entered.append(int(argument))
                elif event in ("copy", "next", "black"):
                    argument = str(debug.register(3))
                elif event == "message":
                    argument = f"{debug.register(4)} {debug.register(5)}"
                elif event == "dialogue":
                    argument = f"{debug.register(5)} {debug.register(6)}"
                elif event == "try_event":
                    argument = f"{debug.register(4)} {debug.register(5)} {debug.register(6)}"
                elif event == "choice":
                    argument = f"{debug.register(5)} {debug.register(7)}"
                elif event in ("name_slot", "set_name"):
                    argument = str(debug.register(4))
                elif event == "pad":
                    samples.append(pad_sample(debug, stack))
                print(frame, vi, event, argument, sep="\t", file=log)
                if event == "complete":
                    break
            # The shared game RNG seed at 0x803494B8 follows the frame counters.
            count, elapsed, rng = struct.unpack(">II16xI", debug.read(0x803494A0, 28))
            if count != frame or len(samples) != frame or "update" not in times:
                raise ValueError(f"Frame {frame} ended with counter {count}, {len(samples)} pad reads")
            interval, next_scene, scene, _, _, mode = struct.unpack(
                ">I5i", debug.read(controller + 0x54, 24))
            held, _, pressed, repeat, released = struct.unpack(">5I", debug.read(0x80341574, 20))
            screen = debug.word(0x803491B4)
            buffers = struct.unpack(">II", debug.read(screen, 8))
            current = debug.word(0x803497AC)  # VI CurrBufAddr after the wait
            fields = dict(frame=frame, vi=vi, scene=scene, mode=mode, next=next_scene, events=events,
                          elapsed_ms=elapsed, buttons=held, pressed=pressed, released=released,
                          repeat=repeat, interval=interval, vi_start=times["update"],
                          vi_copy=times["copy"], vi_next=times["next"], vi_pad=times["pad"],
                          xfb=buffers.index(current), rng=rng)
            # The script counter is uninitialized before the chapter starts.
            if opening and frame >= 1441:
                state = game_state(debug)
                fields.update(state)
                if state:
                    if route is Route.FIELD and frame >= 13941:
                        fields.update(field_state(debug))
                    if route is Route.SHIPPING and frame >= Route.BARN.value:
                        fields["bin_milk"] = dairy_bin(debug)
                    if route in ORDER_ROUTES and frame >= Route.BARN.value:
                        order = order_state(debug, route)
                        fields.update(order)
                        ordered |= order in (dict(money=2800, order_item=5, order_qty=1),
                                             dict(money=1500, order_animal=24, reserved_stall=1))
                    if route in BARN_ROUTES and "milk" in times:
                        milking = state["room"] == 7 and state["item"] == 0
                    if route is Route.SLEEP and "move" in times and 28 in entered:
                        resumed = scene == 6 and mode == 3
                    if route is Route.FARM and state["event"] == 403 and state["first"] == 7:
                        if (state["message"], state["reply"]) == (35, 153):
                            conversation_time = state["ticks"]
                        if "move" in times and conversation_time is not None:
                            resumed = not state["status"] and state["ticks"] > conversation_time
                    position = state["x"], state["y"], state["z"]
                    if "move" in times and movement_origin is None:
                        movement_origin = position
                    if movement_origin is not None and position != movement_origin:
                        moved = True
            print(" ".join(f"{name}={value}" for name, value in fields.items()), file=trace)
            if checkpoints is None:
                opening_shot = frame % 150 == 0 or frame in OPENING_SHOTS or "set_name" in times or "choice" in times
                take_picture = frame in shots or (opening and opening_shot)
            else:
                take_picture = frame in checkpoints
            if take_picture:
                save_xfb(debug, current, output / f"{frame:06}.png")

    with (output / "new-game.tape").open("w") as tape:
        print("# frames buttons stickX stickY cStickX cStickY triggerL triggerR", file=tape)
        for sample, run_samples in itertools.groupby(samples):
            print(sum(1 for _ in run_samples), sample, file=tape)
    expected = [41, 42, 43, 0, 2, 4]
    if opening:
        expected.extend([40, 4, 6, 6, 40, 6, 4, 4, 40, 4, 4, 40] + [4] * 11 + [6])
        if not moved:
            raise ValueError("Player position did not change after entering movement")
    if route is Route.FARM:
        expected.append(4)
        if conversation_time is None:
            raise ValueError("Takakura did not start the farm conversation. Check event 403 in events.tsv")
        if not resumed:
            raise ValueError("Movement did not resume after talking to Takakura. Check trace.txt")
    if route is Route.SLEEP:
        expected.extend([28, 6])
        if not resumed:
            raise ValueError("Movement did not resume in the house after sleeping. Check events.tsv")
    if route in BARN_ROUTES:
        expected.extend([4, 6])
        if not milking:
            raise ValueError("The player did not start milking by hand in the barn. Check events.tsv")
    if route is Route.BARN:
        if fields.get("room") != 7 or fields.get("item") != 8:
            raise ValueError("The player did not finish holding milk in the barn. Check trace.txt")
    if route is Route.SHIPPING:
        expected.extend([4, 6, 19, 6])
        if fields.get("room") != 10 or fields.get("bin_milk") != 2:
            raise ValueError("The player did not leave both bottles in the dairy bin. Check trace.txt")
    if route in ORDER_ROUTES:
        expected.extend([4, 6, 19, 6, 19, 6])
    if route is Route.ORDERS:
        if not ordered or (fields["money"], fields["order_item"], fields["order_qty"]) != (3000, 0, 0):
            raise ValueError("The order did not charge and refund one Animal Medicine. Check trace.txt")
    if route is Route.STALL:
        if not ordered or (fields["money"], fields["order_animal"], fields["reserved_stall"]) != (3000, 31, -1):
            raise ValueError("The sheep order did not reserve and release the second stall. Check trace.txt")
    if route is Route.FIELD:
        expected.extend([4, 6, 26, 6, 27, 6, 27, 6, 4])
        if fields.get("can") != 34 or fields.get("wet_crops") != 1:
            raise ValueError("The player did not water and plant a crop. Check trace.txt")
    if entered != expected:
        raise ValueError(f"Unexpected New Game scene sequence {entered}. Check {output / 'events.tsv'}")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="new directory for private captures")
    parser.add_argument("--iso", type=Path, default=ROOT / "orig/GYWEE9/game.iso")
    route = parser.add_mutually_exclusive_group()
    route.add_argument("--opening", action="store_const", dest="route", const=Route.OPENING,
                       help="continue through the opening and indoor movement")
    route.add_argument("--farm", action="store_const", dest="route", const=Route.FARM,
                       help="walk outside and talk to Takakura")
    route.add_argument("--sleep", action="store_const", dest="route", const=Route.SLEEP,
                       help="sleep without saving and return to the house")
    route.add_argument("--barn", action="store_const", dest="route", const=Route.BARN,
                       help="walk to the barn and milk the starter cow by hand")
    route.add_argument("--shipping", action="store_const", dest="route", const=Route.SHIPPING,
                       help="milk the cow, open the ledger and put both bottles in the dairy bin")
    route.add_argument("--orders", action="store_const", dest="route", const=Route.ORDERS,
                       help="buy Animal Medicine and cancel the order on a second visit")
    route.add_argument("--stall", action="store_const", dest="route", const=Route.STALL,
                       help="order a sheep, assign a stall and cancel the order")
    route.add_argument("--field", action="store_const", dest="route", const=Route.FIELD,
                       help="take a tomato seed, water a plot and plant the seed")
    parser.set_defaults(route=Route.BEACH)
    args = parser.parse_args()
    try:
        with args.iso.open("rb") as disc:
            extract(disc)  # Verify the entire revision before using its addresses.
        args.output.mkdir(parents=True, mode=0o700)
        with run(args.iso.resolve(), movie(args.route), args.output) as debug:
            capture(debug, args.output, args.route)
    except (OSError, ValueError, RuntimeError) as error:
        parser.exit(1, f"Reference capture failed. {error}\n")
    print(f"Captured {args.route.value} game frames in {args.output}")


if __name__ == "__main__":
    main()
