"""Synthetic inputs for the Dolphin first-morning diary replay."""

import struct
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from .capture import Route, movie
from .diary import Diary, read_save


def first_slot() -> bytearray:
    gci = bytearray(0x5E040)
    gci[:6] = b"GYWEE9"
    gci[8:20] = b"bokujyoA.dat"
    struct.pack_into(">H", gci, 0x38, 47)
    struct.pack_into(">I", gci, 0x2044, 1)
    struct.pack_into(">I", gci, 0x2050, 2)
    struct.pack_into(">I15s15s2xI", gci, 0x4044, 2, b"Alex", b"Farm", 182120)
    struct.pack_into(">3f", gci, 0x4040 + 143, -0.75, 0, -6.5)
    struct.pack_into(">I", gci, 0x4040 + 1703, 3)
    return gci


class DiaryTests(unittest.TestCase):
    def test_read_first_entry(self):
        self.assertEqual(Diary.read(bytes(first_slot())), Diary(2, b"Alex", b"Farm", 182120, (-0.75, 0, -6.5)))

    def test_requires_a_bedroom_save(self):
        gci = first_slot()
        struct.pack_into(">I", gci, 0x4040 + 1703, 4)
        with self.assertRaisesRegex(ValueError, "room 4"):
            Diary.read(bytes(gci))

    def test_next_write_uses_the_file_sequence_when_slot_two_is_newer(self):
        gci = first_slot()
        struct.pack_into(">I", gci, 0x2044, 3)
        struct.pack_into(">I", gci, 0x2050, 3)
        self.assertEqual(Diary.read(bytes(gci)).sequence, 3)

    def test_reject_incomplete_other_game_and_blank_files(self):
        for index in (0, 8, 0x39, 0x2047):
            with self.subTest(index=index):
                gci = first_slot()
                gci[index] = 0
                with self.assertRaises(ValueError):
                    Diary.read(bytes(gci))
        with self.assertRaises(ValueError):
            Diary.read(bytes(first_slot()[:-1]))

    def test_replay_uses_a_nonempty_card_only_for_continue(self):
        self.assertEqual(movie(Route.DIARY)[151:153], bytes((1, 1)))
        self.assertEqual(movie(Route.CONTINUE)[151:153], bytes((1, 0)))

    def test_reject_wrong_return_position_even_if_the_write_finished(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory)
            image = first_slot()
            expected = Diary.read(bytes(image))
            struct.pack_into(">f", image, 0x4040 + 143, -1.0)
            (path / "GYWEE9.gci").write_bytes(image)
            with self.assertRaisesRegex(ValueError, "position"):
                read_save(path, expected, image[0x40:])

    def test_require_final_card_write_before_copying_the_diary(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory)
            image = first_slot()
            save = path / "GYWEE9.gci"
            image[0x40:0x44] = b"done"
            # Under load the first block may still have erased icon sectors
            # even after the new checksum and the complete slot reach disk.
            partial = image.copy()
            partial[0x1a40:0x2040] = b"\xff" * 0x600
            save.write_bytes(partial)
            expected = Diary.read(bytes(image))
            with patch("time.sleep", side_effect=lambda _: save.write_bytes(image)) as flush, \
                    patch("time.monotonic", side_effect=(0, 0, 1, 16)):
                self.assertEqual(read_save(path, expected, image[0x40:]), image)
                flush.assert_called_once()
