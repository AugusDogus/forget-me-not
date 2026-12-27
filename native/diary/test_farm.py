"""Independent byte fixtures for the fixed farm section of a GYWEE9 slot."""

import struct
import unittest

from .farm import farm
from .stream import Cursor


def slot(order: str) -> bytearray:
    data = bytearray(84157)
    data[:44] = bytes(range(44))
    data.extend(b"animals")
    # Sample unaligned scalar fields at the game, player and farm boundaries.
    for offset in (44, 54, 139, 141, 1979, 1982, 1985, 2084, 2214, 2446, 4159):
        struct.pack_into(order + "H", data, offset, 0x1234)
    for offset in (56, 73, 97, 101, 117, 123, 135, 143, 923, 1703, 1959, 1963,
                   1988, 2080, 2216, 2232, 2241, 2437, 2441):
        struct.pack_into(order + "I", data, offset, 0x12345678)
    data[60:73] = bytes(i % 2 for i in range(13))
    data[2445] = 1
    # Both three-byte gaps in Barn::Stall may contain nonzero retail padding.
    struct.pack_into(order + "IB3sIB3sII", data, 2245, 49, 1, b"abc", 0, 2, b"DEF", 7, 8)
    for crop in range(210):
        base = 4162 + crop * 287
        struct.pack_into(order + "HB", data, base, 0 if not crop else 283, 255 if not crop else 8)
        struct.pack_into(order + "HHIIIHH", data, base + 5, 12, 34, 56, 78, 90, 123, 456)
        data[base + 25:base + 31] = b"\x55\x99\x80\x01\x7f\x02"
        for index in range(32):
            struct.pack_into(order + "BBHI", data, base + 31 + index * 8, 1, index, 678, 0x80297CCC)

    for index in range(33):
        base = 64432 + index * 213
        struct.pack_into(order + "I", data, base + 2, 789)
        struct.pack_into(order + "HHIII", data, base + 14, 4, 8, 15, 16, 23)
        struct.pack_into(order + "5H4I", data, base + 32, 7, 8, 9, 10, 11, 12, 13, 14, 15)
        data[base + 58:base + 213] = bytes(range(155))
    for index in range(6):
        struct.pack_into(order + "HHIIH2s", data, 71461 + index * 16, 1, 2, 3, 4, 5, b"ab")
    data[71557:71573] = bytes(range(16))

    struct.pack_into(order + "I", data, 71573, 300)
    for index in range(300):
        # Keep the signaling NaN and negative zero bit patterns in the vectors.
        struct.pack_into(order + "10I", data, 71577 + index * 40, 1324 if index == 299 else 0, 4,
                         0x7FA12345, 0x80000000, 30, 4, 5, 6, 123456, 0x802971D4)
    struct.pack_into(order + "I", data, 83577, 24)
    struct.pack_into(order + "6I", data, 83581 + 23 * 24, 12, 5, 10, 20, 30, 987654)
    return data


class FarmTests(unittest.TestCase):
    def test_converts_both_directions_without_touching_adjacent_sections(self):
        for source, src, dst in (("little", "<", ">"), ("big", ">", "<")):
            with self.subTest(source=source):
                data = slot(src)
                cursor = Cursor(data, source, 44)
                farm(cursor)
                self.assertEqual(cursor.offset, 84157)
                self.assertEqual(data, slot(dst))

    def test_rejects_invalid_map_counts_and_ids_including_last_record(self):
        for offset, value in (
            (71573, 299), (83577, 25), (71577 + 299 * 40, 1325), (83581 + 23 * 24, 0xffffffff),
        ):
            with self.subTest(offset=offset):
                data = slot(">")
                struct.pack_into(">I", data, offset, value)
                with self.assertRaisesRegex(ValueError, "map"):
                    farm(Cursor(data, "big", 44))

    def test_only_unused_legacy_stalls_can_have_an_oversized_count(self):
        data = slot("<")
        data[2257] = 3
        with self.assertRaisesRegex(ValueError, "stall"):
            farm(Cursor(data, "little", 44))
        for animal, mode in ((-1, 0), (66, 3)):
            with self.subTest(animal=animal, mode=mode):
                data = slot("<")
                struct.pack_into("<i4sIB", data, 2245, animal, b"\x01abc", mode, 67)
                farm(Cursor(data, "little", 44))
                self.assertEqual(data[2257:2261], b"\x00DEF")

    def test_checks_console_markers_before_export(self):
        for offset in (64428, 71577 + 36, 71577 + 299 * 40 + 36):
            with self.subTest(offset=offset):
                data = slot("<")
                struct.pack_into("<I", data, offset, 0x12345678)
                with self.assertRaisesRegex(ValueError, "marker"):
                    farm(Cursor(data, "little", 44))

    def test_rejects_invalid_flags_and_crop_indices(self):
        for offset, layout, value in (
            (60, "B", 2), (72, "B", 2), (121, "B", 2), (122, "B", 2), (2445, "B", 2),
            (4162, "H", 1325), (4164, "B", 9), (4164, "B", 0xfe),
        ):
            with self.subTest(offset=offset, value=value):
                data = slot("<")
                struct.pack_into("<" + layout, data, offset, value)
                with self.assertRaises(ValueError):
                    farm(Cursor(data, "little", 44))

    def test_rejects_truncated_drop(self):
        with self.assertRaises(ValueError):
            farm(Cursor(slot(">")[:84156], "big", 44))
