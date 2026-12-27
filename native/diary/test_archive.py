"""Run the standalone converter with no checkout on the import path."""

import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from .archive import write_archive
from .test_card import card, gci


class ArchiveTests(unittest.TestCase):
    def test_standalone_round_trip(self):
        with tempfile.TemporaryDirectory() as directory:
            work = Path(directory)
            tool = work / "Diary Transfer.pyz"
            write_archive(tool)
            command = [sys.executable, "-I", str(tool)]
            (work / "farm.gci").write_bytes(gci())
            subprocess.run([*command, "import", "farm.gci", "slot A"], cwd=work, check=True, capture_output=True)
            save = work / "slot A/GYWEE9.awlcard"
            self.assertEqual(save.read_bytes(), card())
            subprocess.run([*command, "export", save, "copy.gci"], cwd=work, check=True, capture_output=True)
            self.assertEqual((work / "copy.gci").read_bytes(), gci())
            existing = subprocess.run([*command, "export", save, "copy.gci"], cwd=work, capture_output=True)
            self.assertNotEqual(existing.returncode, 0)
            self.assertIn(b"already exists", existing.stderr)
            self.assertEqual((work / "copy.gci").read_bytes(), gci())
