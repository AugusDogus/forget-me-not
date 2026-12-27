"""Check player command objects, icon groups and dispatch targets against a GYWEE9 disc."""

import argparse
import struct
from pathlib import Path

from retail import Dol, dol_function_names
from tools.elf import SHF_ALLOC, STB_WEAK, ObjectFile


# Addresses and compiler-emitted sizes. Linker alignment is outside each object.
REGIONS = {
    "PlayerCommands": {".rodata": (0x80292A78, 31 * 2 * 86)},
    "methods/InteractionDirections": {".rodata": (0x8023DF88, 8 * 4)},
    "methods/InteractionAreas": {".rodata": (0x8023DFA8, 16 * 4 + 42 * 8 + 16 * 36)},
    "methods/InteractionRange": {".sdata2": (0x80349E88, 16)},
    "methods/InteractionFacing": {".sdata2": (0x80349E98, 8)},
    "methods/InteractionBoundaries": {".sdata2": (0x80349EA0, 24)},
    "methods/PlayerCommandDispatch": {
        ".rodata": (0x8024ECE8, 28),
        ".data": (0x802A73E8, (34 + 101) * 4),
        ".sdata2": (0x8034A268, 48),
    },
    "methods/PlayerDropPose": {".rodata": (0x8024ED08, 28)},
    "methods/RestrictedCommandDispatch": {
        ".data": (0x802A7680, (34 + 51) * 4),
        ".sdata2": (0x8034A310, 16),
    },
    "methods/PlayerDismountOffsets": {".sdata2": (0x8034A3B8, 12)},
    "methods/PlayerCommandSwitches": {
        ".data": (0x802A7B08, (31 + 51) * 4),
        ".sdata2": (0x8034A3C8, 4),
    },
    "methods/PlayerCommandClock": {".sdata2": (0x8034A5C0, 32)},
    "methods/PlayerCommandIcons": {
        ".rodata": (0x8024F638, 224),
        ".sdata2": (0x8034A5E0, 32),
    },
}

# Y and A dispatch, restricted dispatch, item categories and target kinds.
SWITCHES = {
    0x802A73E8: (34, 0x80043120),
    0x802A7470: (101, 0x80043120),
    0x802A7680: (34, 0x80048A5C),
    0x802A7708: (51, 0x80048A5C),
    0x802A7B08: (31, 0x8004EFDC),
    0x802A7B84: (51, 0x8004F2EC),
}

# These units also emit the direction vectors, their initializer and a weak
# TargetEvent vtable. MWLD keeps the earlier definition at 0x802971C8.
DIRECTIONS = {
    "methods/PlayerCommandDispatch": (0x800454E4, 0x8023DDCC),
    "methods/RestrictedCommandDispatch": (0x80049D64, 0x8023DDD4),
}


def check_directions(dol: Dol, obj: ObjectFile, sections: dict[str, int], unit: str,
                     functions: dict[int, str]) -> None:
    function, ctor = DIRECTIONS[unit]
    text = sections.pop(".text")
    ctors = sections.pop(".ctors")
    init, = obj.members(text)
    assert init.name == f"__sinit_Directions_{function:08X}_cpp" and init.size == 176
    ref, = obj.relocations[ctors]
    assert (ref.offset, ref.kind, ref.addend) == (0, 1, 0) and obj.symbols[ref.symbol] == init
    assert obj.sections[ctors].data == bytes(4) and dol.read(ctor, 4) == struct.pack(">I", function)

    index = sections[".data"]
    base, size = REGIONS[unit][".data"]
    members = obj.members(index)
    for i, direction in enumerate(("North", "South", "West", "East")):
        vector = members[i]
        assert (vector.value, vector.size, vector.name) == (12 * i, 12, "direction" + direction)
    assert dol.read(base - 48, 48) == bytes(48)
    table = members[-1]
    assert table.binding == STB_WEAK and table.name == "lbl_802971C8"
    assert (table.value, table.size) == (48 + size, 12)
    assert dol.read(base + size, 12) == bytes(12)
    dtor, = [r for r in obj.relocations[index] if r.offset >= table.value]
    assert (dtor.offset, dtor.kind, dtor.addend) == (table.value + 8, 1, 0)
    assert obj.symbols[dtor.symbol].name == functions[0x800063F4]
    assert dol.read(0x802971C8, 12) == struct.pack(">III", 0, 0, 0x800063F4)


def check_objects(dol: Dol, objects: Path) -> None:
    functions = dol_function_names()
    seen = set()
    exports = set()
    for unit, regions in REGIONS.items():
        obj = ObjectFile(objects / f"{unit}.o")
        sections = {s.name: i for i, s in enumerate(obj.sections) if s.flags & SHF_ALLOC and s.data}
        if unit in DIRECTIONS:
            check_directions(dol, obj, sections, unit, functions)
        assert sections.keys() == regions.keys(), unit
        for section, (base, size) in regions.items():
            index = sections[section]
            actual = obj.sections[index].data
            expected = dol.read(base, size)
            refs = sorted(obj.relocations.get(index, []), key=lambda r: r.offset)
            members = obj.members(index)
            start = 0
            if section == ".data" and unit in DIRECTIONS:
                start = 48
                assert len(actual) == start + size + 12 and not any(actual)
                members = members[4:-1]
                refs = refs[:-1]
                actual = actual[start:start + size]
            for symbol in members:
                if symbol.binding:
                    assert symbol.name.endswith(f"_{base + symbol.value - start:08X}"), (unit, symbol)
                    exports.add(symbol.name)
            assert len(actual) == size, (unit, section)
            if section != ".data":
                assert not refs and actual == expected, (unit, section)
                continue
            assert actual == bytes(size)
            assert [r.offset for r in refs] == list(range(start, start + size, 4))
            for table in members:
                address = base + table.value - start
                count, function = SWITCHES[address]
                assert table.name == f"jumptable_{address:08X}" and table.size == count * 4
                seen.add(address)
                for offset in range(address - base, address - base + table.size, 4):
                    ref = refs[offset // 4]
                    symbol = obj.symbols[ref.symbol]
                    assert ref.kind == 1 and symbol.name == functions[function], (unit, table.name, offset)
                    target, = struct.unpack_from(">I", expected, offset)
                    assert function + ref.addend == target, (unit, table.name, offset)
    assert seen == SWITCHES.keys()
    assert len(exports) == 59


def check_icons(dol: Dol) -> None:
    groups = dol.read(0x8024F694, 105)
    assert groups[0] == 0 and groups[101:] == bytes((24, 35, 36, 37))
    for a, y in struct.iter_unpack(">86s86s", dol.read(0x80292A78, 31 * 172)):
        assert max(a) <= 100 and max(y) <= 39
        assert all(groups[command] for command in a + y if command)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path, nargs="?", default=Path("orig/GYWEE9/game.iso"))
    parser.add_argument("objects", type=Path, nargs="?", default=Path("build/GYWEE9/src/game"))
    args = parser.parse_args()
    with args.image.open("rb") as disc:
        executable = Dol(disc)
        check_objects(executable, args.objects)
        check_icons(executable)
    print("Verified 31 player command rows, 105 icon groups and 302 switch targets")
