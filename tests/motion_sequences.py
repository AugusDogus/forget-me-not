"""Verify the compiled motion catalog and every sequence against a GYWEE9 disc."""

import struct
from collections import Counter
from pathlib import Path
from typing import Callable

from retail import Dol
from tools.analysis.export import OBJECT
from tools.elf import ObjectFile, SHF_ALLOC

Read = Callable[[int, int], bytes]

REGIONS = [
    {
        ".rodata": (0x8023EC38, 0x80248B40),
        ".data": (0x8029BE40, 0x8029D4A8),
        ".sdata": (0x80346A10, 0x80346A28),
    },
    {
        ".rodata": (0x80248B40, 0x80249A0C),
        ".data": (0x8029D4A8, 0x8029E45F),
        ".sdata2": (0x8034A0E0, 0x8034A104),
    },
]


def compare(paths: list[Path], retail: Read) -> dict[int, int]:
    objects = [ObjectFile(p) for p in paths]
    assert len(objects) == len(REGIONS)
    # Verify each external name against its DTK address, including named motion banks.
    config = Path("config/GYWEE9/symbols.txt").read_text()
    labels = {name: int(offset, 16) for name, _, offset, _, _ in OBJECT.findall(config)}
    symbols = {}
    sizes = {}
    for obj, layout in zip(objects, REGIONS):
        for i, sec in enumerate(obj.sections):
            if not (sec.flags & SHF_ALLOC and sec.data):
                continue
            start, end = layout[sec.name]
            assert start % sec.align == 0 and len(sec.data) == end - start
            for s in obj.members(i):
                if not s.binding:
                    continue
                assert s.name not in symbols
                address = start + s.value
                assert labels[s.name] == address and address not in sizes
                symbols[s.name] = address
                sizes[address] = s.size
    assert len(sizes) == 96
    total = pointers = 0
    for obj, layout in zip(objects, REGIONS):
        for i, sec in enumerate(obj.sections):
            if not (sec.flags & SHF_ALLOC and sec.data):
                continue
            start, end = layout[sec.name]
            expected = retail(start, end - start)
            cursor = 0
            fields = sorted(obj.relocations.get(i, []), key=lambda r: r.offset)
            for r in fields:
                assert r.kind == 1 and r.offset >= cursor and r.offset % 4 == 0
                assert sec.data[cursor:r.offset] == expected[cursor:r.offset]
                assert sec.data[r.offset:r.offset + 4] == bytes(4)
                target = obj.symbols[r.symbol]
                if target.section:
                    base, _ = layout[obj.sections[target.section].name]
                    addr = base + target.value
                else:
                    addr = symbols[target.name]
                assert addr + r.addend == struct.unpack_from(">I", expected, r.offset)[0]
                cursor = r.offset + 4
            assert sec.data[cursor:] == expected[cursor:]
            total += len(sec.data)
            pointers += len(fields)
    assert (total, pointers) == (54319, 1740)
    # The terminated cache key is followed by one byte of linker alignment.
    assert sizes[0x8029E44C] == 19
    assert retail(0x8029E44C, 20) == b"@wildanimal-motion\0\0"
    return sizes


def validate(sizes: dict[int, int], retail: Read) -> None:
    # The catalog is terminated. Chapter loading runs over the preceding 73 rows.
    groups = list(struct.iter_unpack(">4IB3x", retail(0x80248B40, 0x5C8)))
    assert groups[-1] == (0, 0, 0, 0, 0)
    tables = {}
    for bank, (motion, subact, subanm, table, chapters) in enumerate(groups[:-1]):
        assert 0 <= chapters < 64
        paths = [retail(addr, 32).split(b"\0")[0].decode() for addr in (motion, subact, subanm)]
        root = paths[0].removesuffix(".anm.arc")
        assert paths == [root + s for s in (".anm.arc", "_subact.arc", "_subanm.arc")]
        size = sizes[table]
        assert size % 4 == 0
        if table in tables:
            assert bank == 65 and groups[64][3] == table
        tables[table] = list(struct.unpack(f">{size // 4}I", retail(table, size)))
    assert len(tables) == 72
    assert groups[0][3] == 0x8029BECC and len(tables[0x8029BECC]) == 283
    paths = struct.unpack(">5I", retail(0x8029E438, 20))
    assert list(paths) == [groups[i][0] for i in (67, 68, 69, 70, 72)]
    sequences = sorted(addr for table in tables.values() for addr in table)
    assert len(sequences) == len(set(sequences)) == 1440
    assert sequences[0] == 0x8023EC94
    modes = Counter()
    residents = 0
    for start, end in zip(sequences, sequences[1:] + [0x80248B40]):
        steps = list(struct.iter_unpack(">III", retail(start, end - start)))
        assert len(steps) >= 2 and steps[-1] == (0xFFFFFFFF, 0xFFFFFFFF, 0)
        for clip, options, action in steps[:-1]:
            assert clip >> 25 < 73 and clip & 1023 != 1023
            assert not options & 0xF8040000
            modes[(clip >> 10) & 3] += 1
            if action & 0x10000000:
                residents += 1
                assert action >> 28 == 1
                assert 0 <= (action & 31) - 9 <= 3
                assert -9 <= ((action >> 5) & 31) - 9 <= 8
                assert (action >> 18) & 7 <= 6
                assert (action >> 21) & 127 <= 99
            else:
                assert action <= 110
    assert [modes[i] for i in range(4)] == [745, 651, 498, 51]
    assert residents == 1132

    # Offsets from the shared page used by the two matching selector functions.
    page = 0x8023EC38 + 0x10000
    assert max(retail(page - 0x5B30, 49 * 6)) <= 72
    for offset, rows, width in ((0x5A08, 18, 4), (0x5978, 7, 11), (0x58DC, 6, 3),
                                (0x58B8, 2, 3), (0x58AC, 4, 2), (0x589C, 20, 11)):
        values = struct.unpack(f">{rows * width}H", retail(page - offset, rows * width * 2))
        assert all(v < 283 or v == 0xFFFF for v in values)
    assert all(v < 73 or v == 74 for v in retail(page - 0x543C, 37 * 6))
    assert list(struct.iter_unpack(">bb", retail(page - 0x535C, 14))) == [(i, i + 1) for i in range(7)]
    for bank, row in enumerate(struct.iter_unpack(">7B", retail(page - 0x534C, 21)), 1):
        assert all(v < len(tables[groups[bank][3]]) or v == 255 for v in row)
    for i, (count, ptr) in enumerate(struct.iter_unpack(">II", retail(0x802499F4, 24)), 1):
        assert sizes[ptr] == count * 16
        for row in struct.iter_unpack(">6B5h", retail(ptr, count * 16)):
            assert all(v == 255 or v < len(tables[groups[i][3]]) for v in row[:5])
            assert 0 < row[5] <= 5 and all(v == 0 for v in row[6 + row[5]:])
    assert retail(0x80249A0C, 4) == bytes(4)


if __name__ == "__main__":
    directory = Path("build/GYWEE9/src/game")
    with Path("orig/GYWEE9/game.iso").open("rb") as image:
        dol = Dol(image)
        paths = [directory / "MotionSequences.o", directory / "MotionData.o"]
        validate(compare(paths, dol.read), dol.read)
    print("Verified 1,440 motion sequences, 1,945 playable steps and 1,740 pointer relocations")
