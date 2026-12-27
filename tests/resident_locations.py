"""Check the resident table objects against a GYWEE9 disc."""

import argparse
import struct
from pathlib import Path

from tools.elf import SHF_ALLOC, ObjectFile
from retail import Dol


# Address and compiler-emitted byte count, excluding linker alignment.
REGIONS = {
    "ResidentLocations": {
        ".rodata": (0x80294140, 44 * 8 + 194 * 20 + 47 * 8),
        ".data": (0x802CEBA0, 0x9B0),
        ".sdata": (0x80348A80, 8),
    },
    "ResidentSchedules": {
        ".rodata": (0x80294018, 37 * 8),
        ".data": (0x802CB7F0, 0x33AC),
        ".sdata": (0x80348A10, 0x6C),
    },
    "ResidentTargetActions": {
        ".rodata": (0x80295890, 34 * 16),
        ".data": (0x802DE918, 33 * 12),
    },
    "methods/ResidentScheduleFilters": {".rodata": (0x8024F0C0, 436)},
    "ResidentScheduleKeys": {".sdata2": (0x8034A458, 17)},
    "ResidentHomes": {".data": (0x802C44E0, 30 * 4)},
    "ResidentLocationTargets": {".rodata": (0x80255660, 45 * 4)},
    "ResidentTraitSlots": {".rodata": (0x802551D8, 33 * 8)},
    "ResidentPreferences": {".rodata": (0x8024EF3C, 54 * 2 + 8 * 4 + 18)},
    "ResidentStatOrder": {".sdata2": (0x8034A420, 6)},
    "ResidentChapterPercent": {".sdata2": (0x8034A438, 6)},
    "ResidentTravel": {".sdata": (0x80346BC0, 103 * 4)},
    "ResidentRuleChecks": {".sdata": (0x80346D60, 14 * 4)},
}


def check_objects(dol: Dol, objects: Path) -> None:
    references = 0
    for unit, regions in REGIONS.items():
        obj = ObjectFile(objects / f"{unit}.o")
        sections = {s.name: i for i, s in enumerate(obj.sections) if s.flags & SHF_ALLOC and s.data}
        assert sections.keys() == regions.keys(), unit
        for section, (address, size) in regions.items():
            index = sections[section]
            actual = obj.sections[index].data
            expected = dol.read(address, size)
            assert len(actual) == len(expected), (unit, section)
            # Check each pointer against its symbol and addend, leaving the object intact.
            start = 0
            for ref in sorted(obj.relocations.get(index, []), key=lambda r: r.offset):
                assert ref.kind == 1 and start <= ref.offset <= size - 4
                assert actual[start:ref.offset] == expected[start:ref.offset], (unit, section, start)
                assert actual[ref.offset:ref.offset + 4] == bytes(4)
                symbol = obj.symbols[ref.symbol]
                base, length = regions[obj.sections[symbol.section].name]
                pointer, = struct.unpack_from(">I", expected, ref.offset)
                offset = symbol.value + ref.addend
                assert 0 <= offset < length and base + offset == pointer, (unit, symbol, ref)
                start = ref.offset + 4
                references += 1
            assert actual[start:] == expected[start:], (unit, section, start)
    assert references == 43 + 36 + 283 + 33


def check_locations(dol: Dol) -> None:
    records = list(struct.iter_unpack(">18sBB", dol.read(0x802942A0, 194 * 20)))
    for i, (flags, kind, category) in enumerate(records):
        assert flags[16:] == bytes(2) and flags[15] < 4
        assert category in (0, 1, 3) and kind <= 4
        if 2 <= i <= 35:
            assert kind == 1 and int.from_bytes(flags, "little") == 3 | (1 << i)
        elif 172 <= i <= 189:
            assert kind == 2 and category == 0
        elif kind == 3:
            assert flags[0] & 3 == 2
        elif kind == 4:
            assert flags[0] & 3 == 1
    assert records[36] == (bytes(18), 0, 0)
    visited = []
    for slot, (count, address) in enumerate(struct.iter_unpack(">II", dol.read(0x80294140, 44 * 8))):
        if not slot:
            assert count == address == 0
            continue
        ids = struct.unpack(f">{count}h", dol.read(address, 2 * count))
        assert all(38 <= i <= 171 for i in ids)
        visited.extend(ids)
    assert (len(visited), len(set(visited))) == (1220, 117)
    targets = list(struct.iter_unpack(">hh", dol.read(0x80255660, 45 * 4)))
    assert [actor for actor, location in targets if location == 182] == [39, 40]
    for hour, baseline, a, b, c, days in struct.iter_unpack(">5BxH", dol.read(0x802951C8, 47 * 8)):
        assert hour < 24 and max(baseline, a, b, c) <= 100 and days < 1 << 10


def check_schedules(dol: Dol) -> None:
    # Each child stat selects four requirements by activity and weather.
    filters = dol.read(0x8024F0C0 + 276, 24)
    requirements = list(struct.iter_unpack(">4B", dol.read(0x8024F0C0 + 300, 34 * 4)))
    for i, index in enumerate(filters):
        count, stat, activity, weather = requirements[index]
        assert stat == 6 + i // 4 and activity == 13 - (i % 4) // 2
        if i % 2:
            assert count == 3 and weather == 0
        else:
            assert count == 2

    day_count = visit_count = after_midnight = 0
    reversed_visits = []
    for slot, (count, address) in enumerate(struct.iter_unpack(">II", dol.read(0x80294018, 37 * 8))):
        if not slot:
            assert count == address == 0
            continue
        day_count += count
        for day, row in enumerate(struct.iter_unpack(">HBBI", dol.read(address, count * 8))):
            flags, chapters, visits, table = row
            assert flags <= 0x3FFF and chapters <= 0x3F and visits > 0
            visit_count += visits
            for word, in struct.iter_unpack(">I", dol.read(table, visits * 4)):
                start, end, location = word >> 21, (word >> 10) & 2047, word & 1023
                assert 0 < location < 194
                after_midnight += end > 1440
                if start > end:
                    reversed_visits.append((slot, day, start, end, location))
    assert (day_count, visit_count, after_midnight) == (283, 2768, 56)
    assert reversed_visits == [(33, 1, 1740, 1500, 160)]


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path, nargs="?", default=Path("orig/GYWEE9/game.iso"))
    parser.add_argument("objects", type=Path, nargs="?", default=Path("build/GYWEE9/src/game"))
    args = parser.parse_args()
    with args.image.open("rb") as disc:
        executable = Dol(disc)
        check_objects(executable, args.objects)
        check_locations(executable)
        check_schedules(executable)
    print("Verified 194 resident locations, 283 daily schedules and 2,768 visits")
