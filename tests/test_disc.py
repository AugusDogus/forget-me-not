import io
import os
import struct
import tempfile
import unittest
from pathlib import Path

from tools.setup_disc import extract, link_iso, module_ranges


class DiscTests(unittest.TestCase):
    def test_link_disc_without_replacing_files(self):
        with tempfile.TemporaryDirectory() as directory:
            folder = Path(directory)
            source = folder / "my disc.iso"
            source.write_bytes(b"source")
            output = folder / "orig/GYWEE9"
            link = output / "game.iso"
            link_iso(Path(os.path.relpath(source)), output)
            self.assertEqual(link.readlink(), source.resolve())
            link_iso(source, output)
            link_iso(link, output)
            self.assertEqual(link.read_bytes(), b"source")
            link.unlink()
            link.symlink_to(folder / "missing.iso")
            with self.assertRaisesRegex(ValueError, "Preserved"):
                link_iso(source, output)
            self.assertEqual(link.readlink(), folder / "missing.iso")
            link.unlink()
            link.write_bytes(b"other")
            with self.assertRaisesRegex(ValueError, "Preserved"):
                link_iso(source, output)
            self.assertEqual(link.read_bytes(), b"other")

    def test_module_table(self):
        names = b"wlp2.rel\0wlp0.rel\0wlp1.rel\0"
        table = struct.pack(">III", 0x1000000, 0, 5)
        table += struct.pack(">III", 0x1000000, 0, 2)  # skip directory
        table += struct.pack(">III", 0, 40, 6)
        table += struct.pack(">III", 9, 100, 8)
        table += struct.pack(">III", 18, 200, 9)
        self.assertEqual(module_ranges(table + names), {
            "files/wlp0.rel": (100, 8),
            "files/wlp1.rel": (200, 9),
            "files/wlp2.rel": (40, 6),
        })
        with self.assertRaisesRegex(ValueError, "Duplicate"):
            module_ranges(table + names.replace(b"wlp1", b"wlp0"))
        with self.assertRaisesRegex(ValueError, "Invalid file name"):
            module_ranges(table + names[:-1])
        with self.assertRaisesRegex(ValueError, "Invalid file count"):
            module_ranges(table[:24])

    def test_reject_before_extraction(self):
        header = bytearray(0x440)
        with self.assertRaisesRegex(ValueError, "Short read"):
            extract(io.BytesIO(b""))
        with self.assertRaisesRegex(ValueError, "GameCube ISO"):
            extract(io.BytesIO(header))
        header[0x1C:0x20] = b"\xC2\x33\x9F\x3D"
        with self.assertRaisesRegex(ValueError, "GYWEE9 revision 0"):
            extract(io.BytesIO(header))
        header[:6] = b"GYWEE9"
        with self.assertRaisesRegex(ValueError, "full"):
            extract(io.BytesIO(header))
