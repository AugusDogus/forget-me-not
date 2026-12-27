"""Verify the resident motion object and its command ranges against a GYWEE9 disc."""

import argparse
import struct
from pathlib import Path

from tools.elf import ObjectFile
from retail import read_dol_regions


# Start address and byte count in the original executable.
REGIONS = {
    ".rodata": (0x80295340, 34 * 40),
    ".data": (0x802CF550, 0xE2A0),
    ".sdata": (0x80348A88, 0xD8),
}


def check_schedule(slot: int, count: int, tables: list[bytes]) -> int:
    rules, commands, moves, branches, targets, groups, actions, weights, locations = tables
    assert len(rules) == count * 12, slot
    for entry in struct.iter_unpack(">HHBbBBHH", rules):
        flags, condition, chapters, _, places, steps, place, first = entry
        assert flags & ~0x7F == 0 and condition <= 17 and 0 < chapters <= 63
        assert 2 * (place + places) <= len(locations)
        assert steps and 4 * (first + steps) <= len(commands)
        for i in range(first, first + steps):
            kind, reserved, index = struct.unpack_from(">BBH", commands, i * 4)
            assert reserved == 0 and kind in (0, 1, 2)
            if kind == 0:
                facing, _, _, _, low, high, group, offset, _ = struct.unpack_from(
                    ">BBBBHHhHI", moves, index * 16)
                assert 1 <= facing <= 4 and low <= high
                assert group == -1 or 0 <= group < len(groups) // 4
                offsets = (offset,)
            elif kind == 1:
                offsets = struct.unpack_from(">HH", branches, index * 4)
            else:
                facing, _, offset, _ = struct.unpack_from(">BBHi", targets, index * 8)
                assert facing in (0, 1)
                offsets = (offset,)
            for offset in offsets:
                assert offset + steps <= len(weights), (slot, i)
    for length, first, offset in struct.iter_unpack(">BBH", groups):
        assert length and first + length <= len(actions)
        assert offset + length <= len(weights)
    return len(commands) // 4


def check_motion(image: Path, path: Path) -> None:
    expected = read_dol_regions(image, REGIONS)
    obj = ObjectFile(path)
    sections = {s.name: i for i, s in enumerate(obj.sections)}
    for name in (".data", ".sdata"):
        i = sections[name]
        assert obj.sections[i].data == expected[name], f"{name} differs from the disc"
        assert not obj.relocations.get(i)

    directory = sections[".rodata"]
    data = obj.sections[directory].data
    assert len(data) == len(expected[".rodata"])
    # Compare the pointer targets without changing the compiler object.
    references = {r.offset: r for r in obj.relocations[directory]}
    assert len(references) == len(obj.relocations[directory]) == 266
    rules = commands = 0
    for slot, row in enumerate(struct.iter_unpack(">10I", expected[".rodata"])):
        count = row[0]
        base = slot * 40
        assert struct.unpack_from(">I", data, base)[0] == count
        tables = []
        for field, address in enumerate(row[1:], 1):
            offset = base + 4 * field
            assert data[offset:offset + 4] == bytes(4)
            if address == 0:
                assert offset not in references
                tables.append(b"")
                continue
            ref = references.pop(offset)
            assert ref.kind == 1 and ref.addend == 0
            symbol = obj.symbols[ref.symbol]
            section = obj.sections[symbol.section]
            assert section.name in (".data", ".sdata")
            assert REGIONS[section.name][0] + symbol.value == address, (slot, field)
            tables.append(section.data[symbol.value:symbol.value + symbol.size])
        rules += count
        commands += check_schedule(slot, count, tables)
    assert not references and (rules, commands) == (805, 3074)
    print(f"Verified 34 resident slots, {rules} rules and {commands} commands against the disc")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path, nargs="?", default=Path("orig/GYWEE9/game.iso"))
    parser.add_argument("object", type=Path, nargs="?",
                        default=Path("build/GYWEE9/src/game/ResidentMotion.o"))
    args = parser.parse_args()
    check_motion(args.image, args.object)
