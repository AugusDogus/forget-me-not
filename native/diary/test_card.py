"""Complete two-slot fixtures, checksum boundaries and safe file creation."""

import struct
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from .__main__ import convert
from .card import checksum, export_gci, import_gci
from .test_animals import mixed_slot
from .test_farm import slot
from .test_ledger import fixture


def seal(buf: bytearray, order: str, start: int, length: int) -> None:
    struct.pack_into(order + "I", buf, start, checksum(buf[start + 4:start + length]))


def payload(order: str, used: int) -> bytearray:
    # Leave recognizable data in unoccupied slots and outside the records.
    buf = bytearray(b"\x9d" * 0x5e000)
    struct.pack_into(order + "4IBBH", buf, 0x2004, used, 3, 5, 19,
                     32 if used & 1 else 0, 33 if used & 2 else 1, 0x4567)
    seal(buf, order, 0x2000, 24)
    for i in range(2):
        if not used & (1 << i):
            continue
        start = 0x4000 + i * 0x28000
        body = slot(order)[:84157] + mixed_slot(order)[84157:] + fixture(order)
        struct.pack_into(order + "I15s15s2sI", body, 4, 19 - i, b"Farmer",
                         b"Spring" if i else b"Valley", b"ab", 182120 + i)
        buf[start:start + len(body)] = body
        seal(buf, order, start, 0x28000)
    seal(buf, order, 0, len(buf))
    return buf


def gci(used: int = 3) -> bytes:
    header = struct.pack(">6sBB32sIIHHBBHHHI", b"GYWEE9", 255, 5, b"bokujyoA.dat",
                         0x12345678, 68, 21, 42, 4, 0, 5, 47, 65535, 4)
    return header + payload(">", used)


def card(used: int = 3) -> bytes:
    fmt = "<32sIIIIHHHBB"
    first = struct.pack(fmt, b"bokujyoA.dat", 385024, 0x12345678, 68, 4, 21, 42, 5, 5, 4)
    empty = struct.pack(fmt, b"", 0, 0, 0xffffffff, 0xffffffff, 0, 0, 0, 0, 4)
    return b"AWLCARD\x01" + first + empty * 126 + payload("<", used) + bytes(12 * 8192)


class CardTests(unittest.TestCase):
    def test_non_reflected_crc32(self):
        self.assertEqual(checksum(b"123456789"), 0xfc891918)

    def test_converts_only_occupied_slots_in_both_directions(self):
        for used in range(4):
            with self.subTest(used=used):
                original, native = gci(used), card(used)
                self.assertEqual(import_gci(original), native)
                self.assertEqual(export_gci(native), original)

    def test_checks_inner_crcs_even_with_valid_outer_crc(self):
        original = gci()
        for offset, label in ((8, "Save file"), (0x200c, "File header"),
                              (0x4020, "Diary 1"), (0x2c000 + 0x27fff, "Diary 2")):
            with self.subTest(offset=offset):
                data = bytearray(original)
                data[64 + offset] ^= 1
                if offset >= 0x2000:
                    seal(data, ">", 64, 385024)
                with self.assertRaisesRegex(ValueError, label + " checksum"):
                    import_gci(data)

    def test_rejects_unknown_slots_and_invalid_records(self):
        with self.assertRaisesRegex(ValueError, "slot mask"):
            import_gci(gci(4))
        data = bytearray(card())
        start = 7120 + 0x2c000
        data[start + 60] = 99
        seal(data, "<", start, 0x28000)
        seal(data, "<", 7120, 385024)
        with self.assertRaisesRegex(ValueError, "Diary 2 .*boolean"):
            export_gci(data)

    def test_rejects_wrong_formats_lengths_and_metadata(self):
        for read, data, offsets in ((import_gci, gci(), (0, 7, 8, 47, 49, 51, 57, 63)),
                                    (export_gci, card(), (7, 8, 40, 48, 52, 56, 58, 60, 62))):
            for offset in offsets:
                with self.subTest(read=read, offset=offset), self.assertRaises(ValueError):
                    damaged = bytearray(data)
                    damaged[offset] ^= 1
                    read(damaged)
            for damaged in (data[:-1], data + b"x"):
                with self.subTest(read=read, size=len(damaged)), self.assertRaises(ValueError):
                    read(damaged)

    def test_cli_preserves_sources_and_refuses_existing_destinations(self):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            source, profile, dest = root / "original.gci", root / "new farm", root / "copy.gci"
            original = gci(2)
            source.write_bytes(original)
            save = convert("import", source, profile)
            self.assertEqual(save, profile / "GYWEE9.awlcard")
            self.assertEqual(convert("export", save, dest).read_bytes(), original)
            for action, path, target in (("import", source, profile), ("export", save, source),
                                         ("export", save, save)):
                with self.subTest(action=action, target=target), self.assertRaisesRegex(ValueError, "exists"):
                    convert(action, path, target)
            self.assertEqual(source.read_bytes(), original)
            self.assertEqual(save.read_bytes(), card(2))

    def test_invalid_input_creates_no_output(self):
        with tempfile.TemporaryDirectory() as work:
            source, profile = Path(work) / "bad.gci", Path(work) / "profile"
            source.write_bytes(b"broken")
            with self.assertRaises(ValueError):
                convert("import", source, profile)
            self.assertFalse(profile.exists())

    def test_failed_write_leaves_no_partial_save(self):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            source = root / "save.gci"
            source.write_bytes(gci(1))
            with patch("os.fsync", side_effect=OSError("disk full")), self.assertRaisesRegex(OSError, "disk full"):
                convert("import", source, root)
            self.assertEqual(list(root.iterdir()), [source])
