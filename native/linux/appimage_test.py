"""Exercise AppDir staging without downloading tools or starting the game."""

import io
import tarfile
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from . import appimage


class AppImageTests(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.work = Path(work.name)
        self.archive = self.work / "Player.tar.gz"
        self.files = {name: name.encode() for name in appimage.REQUIRED}
        self.files["hmawl"] = b"\x7fELF\x02\x01" + bytes(12) + b"\x3e\x00"
        self.files["initial_pipeline_cache.db"] = b"seed"
        self.files["licenses/SDL/LICENSE.txt"] = b"notice"

    def write_archive(self, link=False):
        with tarfile.open(self.archive, "w:gz") as archive:
            for name, data in self.files.items():
                entry = tarfile.TarInfo(f"Forget-Me-Not/{name}")
                entry.size = len(data)
                entry.mode = 0o755 if name in ("AppRun", "hmawl") else 0o644
                archive.addfile(entry, io.BytesIO(data))
            if link:
                entry = tarfile.TarInfo("Forget-Me-Not/licenses/link")
                entry.type = tarfile.SYMTYPE
                entry.linkname = "../../outside"
                archive.addfile(entry)

    def stage(self, link=False):
        self.write_archive(link)
        return appimage.stage(self.archive, self.work)

    def test_keeps_player_files_and_adds_runtime_terms_and_icon(self):
        folder = self.stage()
        for name, data in self.files.items():
            self.assertEqual((folder / name).read_bytes(), data)
        self.assertTrue((folder / "AppRun").stat().st_mode & 0o111)
        self.assertEqual((folder / ".DirIcon").readlink(), Path("org.forget-me-not.hmawl.png"))
        self.assertIn(b"VHSgunzo", (folder / "licenses/uruntime/LICENSE").read_bytes())

    def test_rejects_unexpected_payload(self):
        self.files["GYWEE9.awlcard"] = b"save"
        with self.assertRaisesRegex(SystemExit, "GYWEE9.awlcard"):
            self.stage()

    def test_rejects_links_and_path_traversal(self):
        with self.assertRaisesRegex(SystemExit, "link"):
            self.stage(link=True)
        self.files["licenses/../../outside"] = b"unexpected"
        with self.assertRaisesRegex(SystemExit, "outside"):
            self.stage()
        self.assertFalse((self.work / "outside").exists())

    def test_rejects_other_architectures(self):
        self.files["hmawl"] = self.files["hmawl"][:-2] + b"\xb7\x00"
        with self.assertRaisesRegex(SystemExit, "x86-64"):
            self.stage()

    def test_missing_scene_keeps_previous_image(self):
        del self.files["libwlp1.so"]
        self.write_archive()
        output = self.work / "Player.AppImage"
        output.write_bytes(b"previous")
        with self.assertRaisesRegex(SystemExit, "libwlp1.so"):
            appimage.package(self.archive, self.work, None)
        self.assertEqual(output.read_bytes(), b"previous")

    def test_checksum_failure_never_runs_a_tool_or_replaces_the_output(self):
        self.write_archive()
        output = self.work / "Player.AppImage"
        output.write_bytes(b"previous")
        (self.work / appimage.RUNTIME[0]).write_bytes(b"wrong runtime")
        with patch.object(appimage.subprocess, "run") as run, self.assertRaisesRegex(SystemExit, "Checksum"):
            appimage.package(self.archive, self.work, None)
        run.assert_not_called()
        self.assertEqual(output.read_bytes(), b"previous")
