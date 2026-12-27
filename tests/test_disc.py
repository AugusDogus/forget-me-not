import io
import struct
import unittest

from tools.setup_disc import extract, module_ranges


class DiscTests(unittest.TestCase):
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
