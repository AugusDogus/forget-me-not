"""GYWEE9 animal record boundaries and unaligned fields."""

import struct
import unittest

from .animals import animals
from .stream import Cursor

START = 84157
# Offsets relative to the first byte after the type and slot ID. Each pair
# delimits a run of words. Flags and the final 40 bytes stay in byte order.
COW = ((84, 148), (150, 186), (195, 199), (200, 208), (213, 221))
HORSE = ((84, 120), (122, 166))
COMPANION = ((84, 112), (116, 176))
BIRD = ((84, 144), (148, 168))


def mixed_slot(order: str) -> bytearray:
    """Pack independent byte fixtures for every species and all five bird variants."""
    slot = bytearray(START)
    for index, (tag, kind, variant, size, runs) in enumerate((
        (4, 1, 6, 261, COW), (5, 27, 6, 208, HORSE), (3, 24, 6, 219, COMPANION),
        (2, 25, 6, 219, COMPANION), (2, 26, 6, 219, COMPANION), (6, 0, 0, 0, ()),
        (4, 0, 6, 261, COW), (4, 23, 6, 261, COW),
        (0, 29, 0, 208, BIRD), (0, 29, 1, 208, BIRD), (0, 29, 2, 208, BIRD),
        (1, 29, 3, 208, BIRD), (6, 0, 0, 0, ()), (6, 0, 0, 0, ()), (6, 0, 0, 0, ()),
        (1, 29, 4, 208, BIRD),
    ), 49):
        slot.extend(struct.pack(order + "II", tag, index))
        if tag == 6:
            continue
        record = bytearray(i % 256 for i in range(size))
        for start, end in ((16, 48), (55, 83), *runs):
            for offset in range(start, end, 4):
                struct.pack_into(order + "I", record, offset, 0x12340000 + offset)
        sex = kind % 2 if tag == 4 else int(kind == 26 or variant == 1)
        struct.pack_into(order + "4I", record, 0, kind, variant, index, sex)
        # Include an active follow target at the last valid position and idle records.
        mode, target = (19, 64) if index == 49 else (24, -1)
        struct.pack_into(order + "Ii", record, 40, mode, target)
        record[54] = index if tag == 1 else 255  # Ducks can retain their preset ID.
        record[83] = int(mode == 24)
        if tag == 5:
            record[166:168] = b"\x01\x00"
        if tag in (0, 1):
            struct.pack_into(order + "iI", record, 84, -1 if variant < 2 else 0, 2)
        slot.extend(record)
    return slot


class AnimalTests(unittest.TestCase):
    def test_converts_every_record_in_both_directions(self):
        for source, src, dst in (("little", "<", ">"), ("big", ">", "<")):
            with self.subTest(source=source):
                data = mixed_slot(src)
                end = len(data)
                data.extend(b"queue")
                c = Cursor(data, source, START)
                animals(c)
                self.assertEqual(c.offset, end)
                self.assertEqual(data[START:], mixed_slot(dst)[START:] + b"queue")

    def test_empty_slots_have_no_payload(self):
        data = bytearray(START)
        for index in range(49, 65):
            data.extend(struct.pack(">II", 6, index))
        c = Cursor(data, "big", START)
        animals(c)
        self.assertEqual(c.offset, START + 16 * 8)
        self.assertEqual(struct.unpack_from("<II", data, START + 15 * 8), (6, 64))

    def test_rejects_wrong_type_or_identity(self):
        for offset, value in ((0, 7), (0, 0), (4, 50), (8, 27), (16, 48), (20, 2)):
            with self.subTest(offset=offset, value=value):
                data = mixed_slot(">")
                struct.pack_into(">I", data, START + offset, value)
                with self.assertRaises(ValueError):
                    animals(Cursor(data, "big", START))

    def test_rejects_invalid_bird_record(self):
        for offset, value in ((0, 3), (4, 63), (8, 28), (12, 2), (16, 63), (92, 65)):
            with self.subTest(offset=offset, value=value):
                data = mixed_slot("<")
                struct.pack_into("<I", data, len(data) - 216 + offset, value)
                with self.assertRaises(ValueError):
                    animals(Cursor(data, "little", START))

    def test_active_movement_bounds(self):
        cow = START + 8
        for mode, target in ((23, 0), (24, -1), (18, -1), (19, 65)):
            with self.subTest(mode=mode, target=target):
                data = mixed_slot(">")
                struct.pack_into(">Ii", data, cow + 40, mode, target)
                with self.assertRaises(ValueError):
                    animals(Cursor(data, "big", START))

    def test_rejects_invalid_distances_and_bool_fields(self):
        cow = START + 8
        horse = cow + 261 + 8
        for offset in (cow + 52, cow + 83, horse + 166, horse + 167):
            with self.subTest(offset=offset):
                data = mixed_slot("<")
                data[offset] = 255
                with self.assertRaises(ValueError):
                    animals(Cursor(data, "little", START))

    def test_no_stall_is_a_valid_feeding_fallback(self):
        data = mixed_slot(">")
        cow = START + 8
        struct.pack_into(">I", data, cow + 40, 12)
        animals(Cursor(data, "big", START))
        self.assertEqual(data[cow + 54], 255)

    def test_rejects_truncated_reserved_tail(self):
        with self.assertRaises(ValueError):
            animals(Cursor(mixed_slot(">")[:-1], "big", START))
