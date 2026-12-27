"""Save the first morning in Dolphin or continue from a private copy of a GCI."""

import argparse
import struct
import time
from dataclasses import dataclass
from pathlib import Path

from tools.setup_disc import ROOT, verify

from .capture import STOPS, Route, game_state, movie, save_xfb
from .dolphin import Debugger, run

GCI_SIZE = 0x40 + 47 * 0x2000


@dataclass(frozen=True)
class Diary:
    sequence: int
    farmer: bytes
    farm: bytes
    ticks: int
    position: tuple[float, float, float]

    @classmethod
    def read(cls, gci: bytes) -> "Diary":
        # A 64-byte GCI directory entry, followed by 47 blocks of game data.
        if (len(gci) != GCI_SIZE or gci[:6] != b"GYWEE9" or int.from_bytes(gci[0x38:0x3A], "big") != 47
                or gci[8:40].partition(b"\0")[0] != b"bokujyoA.dat"):
            raise ValueError("Expected a 47-block GYWEE9 bokujyoA.dat GCI. Check the exported game file.")
        # SaveDataManager::Header starts in block 1, SaveSlot::Header in block 2.
        if not struct.unpack_from(">I", gci, 0x2044)[0] & 1:
            raise ValueError("This route needs a diary entry in the first slot.")
        sequence, = struct.unpack_from(">I", gci, 0x2050)
        farmer, farm, ticks = struct.unpack_from(">15s15s2xI", gci, 0x4048)
        # Player zero in SavedPositions, immediately before the other 64 actors.
        position = struct.unpack_from(">3f", gci, 0x4040 + 143)
        room, = struct.unpack_from(">I", gci, 0x4040 + 1703)
        if room != 3:
            raise ValueError(f"This route needs a bedroom save in slot one. Found room {room}.")
        return cls(sequence, farmer.rstrip(b"\0"), farm.rstrip(b"\0"), ticks, position)

    @classmethod
    def live(cls, debug: Debugger, sequence: int, state: dict[str, int | float]) -> "Diary":
        # SavedNames at SaveGame + 0x11D00 holds 15-byte names at indices 0 and 3.
        names = debug.word(0x803491CC) + 0x11D08
        return cls(sequence, debug.read(names, 15).rstrip(b"\0"),
                   debug.read(names + 45, 15).rstrip(b"\0"), int(state["ticks"]),
                   (state["x"], state["y"], state["z"]))


def read_save(slot_a: Path, expected: Diary, payload: bytearray) -> bytes:
    # Dolphin 2609's GCI directory writer waits for one second without writes.
    # A partial flush can already have the right length, checksum and slot but
    # leave erased sectors in the icon. Wait for the whole CARDWriteAsync image.
    deadline = time.monotonic() + 15
    while time.monotonic() < deadline:
        for path in slot_a.glob("*.gci"):
            data = path.read_bytes()
            if len(data) == GCI_SIZE and data[0x40:] == payload:
                if Diary.read(data) != expected:
                    raise ValueError("The written diary differs from the live names, position, clock or sequence.")
                return data
        time.sleep(0.1)
    raise RuntimeError(f"Dolphin did not flush diary {expected.sequence} at tick {expected.ticks}. "
                       "Check events.tsv and dolphin.log. The source GCI is unchanged.")


def play(debug: Debugger, output: Path, source: tuple[Diary, bytes] | None) -> bytes:
    original, initial = source if source else (None, bytes(GCI_SIZE - 0x40))
    payload = bytearray(initial)
    route = Route.DIARY if original is None else Route.CONTINUE
    stops = {pc: name for pc, name in STOPS.items() if name in ("enter", "complete")}
    stops[0x801CA6C8] = "CARDWriteAsync"
    debug.watch(stops)
    scene = -1
    start = None
    saved_ticks = None
    final_block_written = False
    moved = False
    with (output / "events.tsv").open("w") as log:
        print("frame\tevent\tvalue", file=log)
        for frame in range(1, route.value + 1):
            while True:
                pc, _ = debug.resume()
                if stops[pc] == "complete":
                    break
                if stops[pc] == "enter":
                    scene = debug.register(4)
                    print(frame, "scene", scene, sep="\t", file=log, flush=True)
                elif scene == 31:
                    size, offset = debug.register(5), debug.register(6)
                    if not 0 < size <= len(payload) - offset:
                        raise ValueError(f"Invalid CARDWriteAsync size {size} at offset {offset}.")
                    payload[offset:offset + size] = debug.read(debug.register(4), size)
                    # The last write updates block zero with the final file checksum.
                    final_block_written = offset == 0 and size == 0x2000
                    print(frame, "write_offset", offset, sep="\t", file=log, flush=True)
            # Skip the scripted indoor scenes before the player takes control.
            if (original is None and frame < 13406) or scene not in (6, 31):
                continue
            if debug.word(0x8034157C):  # HSD pad 0 pressed
                save_xfb(debug, debug.word(0x803497AC), output / f"{frame:06}.png")
            if scene == 31:
                if saved_ticks is None:
                    if not moved or start is None:
                        raise ValueError("The farmer did not walk to the diary. Check events.tsv.")
                    saved_ticks = debug.word(debug.word(0x80349218))
                    if saved_ticks <= start.ticks:
                        raise ValueError("The game clock did not advance before saving.")
                    print(frame, "save_ticks", saved_ticks, sep="\t", file=log, flush=True)
                continue
            state = game_state(debug)
            if state.get("room") != 3:
                raise ValueError(f"Expected the farmhouse bedroom on frame {frame}. Check the first slot.")
            if start is None:
                start = Diary.live(debug, original.sequence if original else 1, state)
                if original is not None and start != original:
                    raise ValueError("The game loaded different names, position or clock data from the first slot.")
                print(frame, "start_ticks", start.ticks, sep="\t", file=log, flush=True)
                print(frame, "start_position", start.position, sep="\t", file=log, flush=True)
            elif saved_ticks is not None:
                if not final_block_written:
                    raise ValueError("The game left the diary without writing slot one. Check events.tsv.")
                saved = Diary.live(debug, (start.sequence + 1) & 0xFFFFFFFF, state)
                if (saved.farmer, saved.farm, saved.ticks) != (start.farmer, start.farm, saved_ticks):
                    raise ValueError("The names or clock changed while the game was saving. Check events.tsv.")
                print(frame, "return_ticks", saved.ticks, sep="\t", file=log, flush=True)
                print(frame, "return_position", saved.position, sep="\t", file=log, flush=True)
                return read_save(debug.slot_a, saved, payload)
            elif not moved and abs(state["z"] - start.position[2]) > 0.5:
                moved = True
                print(frame, "walk_z", state["z"], sep="\t", file=log, flush=True)
                save_xfb(debug, debug.word(0x803497AC), output / "walk.png")
    raise ValueError(f"Did not return from the diary within {route.value} frames. Check {output / 'events.tsv'}.")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="new private output directory")
    parser.add_argument("--iso", type=Path, default=ROOT / "orig/GYWEE9/game.iso")
    parser.add_argument("--gci", type=Path, help="continue from the first diary slot in this GCI")
    args = parser.parse_args()
    try:
        gci = None
        if args.gci:
            with args.gci.open("rb") as source:
                gci = source.read(GCI_SIZE + 1)
        original = (Diary.read(gci), gci[0x40:]) if gci is not None else None
        iso = args.iso.resolve()
        with iso.open("rb") as stream:
            verify(stream)
        output = args.output.resolve()
        output.mkdir(mode=0o700, parents=True)
        route = Route.CONTINUE if original else Route.DIARY
        with run(iso, movie(route), output, gci=gci) as debug:
            data = play(debug, output, original)
        target = output / "GYWEE9.gci"
        with target.open("xb") as stream:
            stream.write(data)
        print(f"Saved diary at tick {Diary.read(data).ticks} in {target}")
    except (OSError, ValueError, RuntimeError) as error:
        parser.exit(1, f"Dolphin diary failed. {error}\n")


if __name__ == "__main__":
    main()
