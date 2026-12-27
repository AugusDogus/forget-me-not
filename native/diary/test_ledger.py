"""Check the fixed tail of both empty and populated GYWEE9 diary slots."""

import struct
import unittest

from .ledger import ledger
from .stream import Cursor


def fixture(order: str) -> bytearray:
    # The WLP1 empty slot measures 0x2679b, with the queue after 16 empty
    # animal records. Offsets below are relative to the queue in either slot.
    data = bytearray(0x2679b - (84157 + 16 * 8))

    def put(offset: int, layout: str, *values: int | bytes) -> None:
        struct.pack_into(order + layout, data, offset, *values)

    put(0, "I", 7)
    put(32, "8i", 49, 56, -1, -1, -1, -1, -1, -1)
    put(64, "8sI", b"\xff\x32\x33\x34\x35\x36\x00\x01", 0x2728292a)
    put(139, "5s", b"\xfe\x01\x23\x45\x67")
    put(868, "II", 0x31323334, 6)
    put(900, "B3I2s", 1, 3, 0x34567890, 0x45678901, b"\x98\xba")
    put(1740, "15s", b"Janice")
    put(1785, "3I", 0x01020304, 6000, 99)
    for offset in (3193, 8263, 9583, 13903, 68437, 70477, 72207, 72230):
        put(offset, "HBB", 1324, 1, 0xab)
    put(6943, "hh", -1, 349)
    put(13973, "3H", 1234, 999, 23)
    put(14001, "4s", b"\x23\xe1\x45\x67")  # Packed 10-bit stock entries
    put(21265, "4I", 0x01234567, 1000, 400, 600)
    put(47759, "2s", b"\xff\xd3")  # Includes unused high bits
    # First/last historical orders, selection and two live daily statements.
    for offset in (47761, 67711, 70505, 71217, 71945):
        put(offset, "15sBH", b"Milk", 0xc3, 0x1112)
        put(offset + 38, "2s5H", b"\x1f\xb5", 10, 20, 30, 0x1314, 0x1516)
    put(68237, "I", 0x14151617)
    put(70497, "IH2s", 1305, 72, b"\x99\x55")
    put(72390, "IBB", 1308, 39, 0)
    put(72396, "IHB", 5, 3, 1)
    put(72419, "II", 22, 0x12131415)
    put(72471, "H2s5I", 3, b"\x03\xb7", 1, 2, 3, 0x12345678, 0x23242526)
    put(72519, "I", 0x41424344)
    put(72550, "2s", b"\x03\x01")
    put(72579, "I", 0x51525354)
    put(72838, "H", 0x6162)
    put(72872, "B", 88)
    for pose in (72873, 73052):
        put(pose, "II", 1, 0x7fc12345)  # Retain float bits
        put(pose + 74, "I", 0x22334455)
        put(pose + 94, "I4sI", 0x22334455, b"\x01\x93\x83\x73", 37)
        put(pose + 130, "BI", 1, 37)
    put(73034, "IIBIIB", 0x12345678, 0x802971d4, 1, 2, 3, 4)
    put(73213, "IIB", 0x87654321, 0x802971d4 if order == ">" else 0, 1)
    put(73222, "3BiB", 6, 0, 38, 11, 1)
    put(73230, "I", 0x12345678)
    put(73264, "2I", 3, 0)
    put(73284, "IIi", 7, 2, -1)
    put(73308, "H", 0x4142)
    return data


class LedgerTests(unittest.TestCase):
    def test_layout_in_both_directions_at_unaligned_offsets(self):
        for source, src, dst in (("little", "<", ">"), ("big", ">", "<")):
            with self.subTest(source=source):
                data = b"cow" + fixture(src) + b"end"
                c = Cursor(bytearray(data), source, 3)
                ledger(c)
                self.assertEqual(c.offset, len(data) - 3)
                self.assertEqual(c.data, b"cow" + fixture(dst) + b"end")

    def test_import_discards_runtime_colliders(self):
        data = fixture(">")
        for offset in (72951, 73130):
            struct.pack_into(">I", data, offset, 0x81234560)
        ledger(Cursor(data, "big"))
        self.assertEqual(data, fixture("<"))

    def test_export_rejects_native_addresses(self):
        for offset in (72951, 73038, 73130, 73217):
            with self.subTest(offset=offset):
                data = fixture("<")
                struct.pack_into("<I", data, offset, 0x12345678)
                with self.assertRaises(ValueError):
                    ledger(Cursor(data, "little"))

    def test_rejects_invalid_indices_and_clock_markers(self):
        for offset, width, value in (
            (32, "I", 57), (64, "B", 48), (3193, "H", 1325), (6945, "H", 350),
            (13973, "H", 1325), (70497, "I", 1325), (72390, "I", 1325),
            (72394, "B", 40), (73038, "I", 0), (73217, "I", 1), (73225, "I", 12),
            (73229, "B", 2), (73264, "I", 4), (73288, "I", 8),
        ):
            with self.subTest(offset=offset):
                data = fixture(">")
                struct.pack_into(">" + width, data, offset, value)
                with self.assertRaises(ValueError):
                    ledger(Cursor(data, "big"))

    def test_rejects_truncated_report_total(self):
        with self.assertRaises(ValueError):
            ledger(Cursor(fixture("<")[:-1], "little"))
