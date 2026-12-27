"""Check the shared rucksack button table and cursor routes against a GYWEE9 disc."""

import argparse
import struct
from pathlib import Path

from retail import dol_function_names, read_dol_regions
from tools.elf import ObjectFile


def check_navigation(image: Path, path: Path) -> None:
    functions = dol_function_names()
    table = read_dol_regions(image, {"buttons": (0x802BB308, 35 * 56)})["buttons"]
    obj = ObjectFile(path)
    section, = (i for i, s in enumerate(obj.sections) if s.name == ".data")
    symbol, = obj.members(section)
    assert symbol.name == "lbl_802BB308" and symbol.value == 0 and symbol.size == len(table)
    data = obj.sections[section].data
    assert len(data) == len(table)
    refs = {r.offset: r for r in obj.relocations[section]}
    assert len(refs) == len(obj.relocations[section]) == 35 * 9
    edges = []
    for i in range(35):
        base = 56 * i
        assert data[base:base + 12] == table[base:base + 12]
        assert data[base + 48:base + 56] == table[base + 48:base + 56]
        assert data[base] == i and data[base + 4:base + 8] == bytes(4)
        edges.append(data[base + 8:base + 12])
        for offset in range(base + 12, base + 48, 4):
            ref = refs.pop(offset)
            assert ref.kind == 1 and ref.addend == 0 and data[offset:offset + 4] == bytes(4)
            address, = struct.unpack_from(">I", table, offset)
            assert obj.symbols[ref.symbol].name == functions[address], (i, offset - base)
    assert not refs

    # The rucksack attaches seven tabs and the hand. The other menus attach
    # only the hand or neither. Every direction must reach an attached widget.
    for hand, tabs in ((True, 7), (True, 0), (False, 0)):
        active = set(range(25 + tabs))
        if hand:
            active.add(32)
        for category in range(7):
            for start in active:
                for direction in range(4):
                    target = start
                    for _ in range(35):
                        index = edges[target][direction]
                        target = 25 + category if index == 37 else index
                        assert 0 <= target < 35
                        if target in active:
                            break
                    else:
                        raise AssertionError((hand, tabs, category, start, direction))
                    if start < 25 and direction >= 2:
                        column = (start + (-1 if direction == 2 else 1)) % 5
                        assert target == start // 5 * 5 + column
                    if tabs and start == 25 and direction == 2:
                        assert target == 31
                    if tabs and start == 31 and direction == 3:
                        assert target == 25
    print("Verified 35 rucksack buttons, 315 callbacks and cursor movement on all three layouts")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path, nargs="?", default=Path("orig/GYWEE9/game.iso"))
    parser.add_argument("object", type=Path, nargs="?",
                        default=Path("build/GYWEE9/src/game/RucksackNavigation.o"))
    args = parser.parse_args()
    check_navigation(args.image, args.object)
