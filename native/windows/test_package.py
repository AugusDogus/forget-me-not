"""Check the Windows ZIP contents without a cross-compiler, player profile or disc."""

import shutil
import tempfile
import unittest
import zipfile
from pathlib import Path
from unittest.mock import patch

from ..tools import pipelines
from . import package


class PackageTests(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.build = Path(work.name)
        self.archive = self.build / "Forget-Me-Not-windows-x86_64.zip"
        self.archive.write_bytes(b"previous")
        self.seed = self.build / "initial_pipeline_cache.db"
        self.seed.write_bytes(pipelines.seed())
        self.notices = package.NOTICES.copy()
        for name in ("hmawl.exe", *package.RUNTIME, "pipeline_cache.db", "game.iso", "GYWEE9.awlcard"):
            (self.build / name).write_bytes(name.encode())

    def build_zip(self, nod=False):
        dlls = package.RUNTIME if nod else package.FFMPEG
        notices = self.notices | package.NOD_NOTICES if nod else self.notices
        (self.build / "CMakeCache.txt").write_text(
            f"LLVM_MINGW:PATH=/tools\nAWL_AURORA:BOOL=ON\nAWL_NOD:BOOL={'ON' if nod else 'OFF'}\n")

        def run(args, *, check):
            if args[0] == "cmake":
                for name in notices:
                    path = args[args.index("--prefix") + 1] / name
                    path.parent.mkdir(parents=True, exist_ok=True)
                    path.write_bytes(b"notice")
            else:
                self.assertEqual(args[0].name, "llvm-objcopy")
                shutil.copyfile(*args[-2:])

        imports = patch.object(package, "runtime_dlls", return_value=sorted(dlls))
        with imports, patch.object(package.subprocess, "run", run):
            package.package(self.build)

    def test_only_the_generated_seed_is_packaged_beside_the_player(self):
        for nod in (False, True):
            with self.subTest(nod=nod):
                self.build_zip(nod)
                expected = {"hmawl.exe", "README.txt", "initial_pipeline_cache.db", *package.FFMPEG, *package.NOTICES}
                if nod:
                    expected.update({"nod.dll", "licenses/nod/LICENSE-APACHE", "licenses/nod/LICENSE-MIT"})
                with zipfile.ZipFile(self.archive) as archive:
                    self.assertEqual(archive.namelist(), sorted(f"Forget-Me-Not/{path}" for path in expected))
                    self.assertEqual(archive.read("Forget-Me-Not/initial_pipeline_cache.db"), self.seed.read_bytes())
                    self.assertIn(b"initial_pipeline_cache.db", archive.read("Forget-Me-Not/README.txt"))

    def test_missing_or_changed_seed_preserves_previous_archive(self):
        original = self.seed.read_bytes()
        self.seed.unlink()
        for contents in (None, b"local cache", original[:-1] + bytes([original[-1] ^ 1])):
            if contents is not None:
                self.seed.write_bytes(contents)
            with self.subTest(size=self.seed.stat().st_size if self.seed.exists() else None):
                with self.assertRaisesRegex(SystemExit, self.seed.name):
                    self.build_zip()
                self.assertEqual(self.archive.read_bytes(), b"previous")

    def test_missing_notice_preserves_previous_archive(self):
        self.notices.remove("licenses/FFmpeg/LICENSE.md")
        with self.assertRaisesRegex(SystemExit, "licenses/FFmpeg/LICENSE.md"):
            self.build_zip()
        self.assertEqual(self.archive.read_bytes(), b"previous")

    def test_unexpected_installed_files_preserve_previous_archive(self):
        for name in ("pipeline_cache.db", "initial_pipeline_cache.db-wal", "GYWEE9.awlcard",
                     "licenses/SDL/game.iso", "licenses/nod/LICENSE-MIT"):
            with self.subTest(name=name):
                self.notices = package.NOTICES | {name}
                with self.assertRaisesRegex(SystemExit, name):
                    self.build_zip()
                self.assertEqual(self.archive.read_bytes(), b"previous")
