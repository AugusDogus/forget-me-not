"""Check ZIP metadata and safe handling of local files without a game disc."""

import hashlib
import os
import plistlib
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from ..tools import pipelines
from .archive import APP, ARCHIVE, archive, check_app, check_layout, extract, snapshot, write_zip


class ArchiveTests(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.work = Path(work.name)
        self.app = self.work / APP
        self.launcher = self.app / "Contents/MacOS/hmawl"
        self.launcher.parent.mkdir(parents=True)
        self.launcher.write_bytes(b"player")
        self.launcher.chmod(0o755)

    def test_round_trip_preserves_modes_and_relative_links(self):
        link = self.launcher.with_name("link")
        link.symlink_to("hmawl")
        original = snapshot(self.app)
        archive = self.work / "one.zip"
        write_zip(archive, original)
        extract(archive, self.work / "after")
        self.assertEqual(snapshot(self.work / "after" / APP), original)
        self.assertTrue((self.work / "after" / APP / "Contents/MacOS/link").is_symlink())
        os.utime(self.launcher, (1700000000, 1700000000))
        again = self.work / "two.zip"
        write_zip(again, snapshot(self.app))
        self.assertEqual(archive.read_bytes(), again.read_bytes())

    def test_external_link_is_refused(self):
        (self.work / "card").write_bytes(b"private")
        (self.app / "card").symlink_to("../card")
        with self.assertRaisesRegex(SystemExit, "link"):
            snapshot(self.app)

    def test_personal_paths_are_refused(self):
        self.launcher.write_bytes(b"debug\0" + os.fsencode(Path.home() / "player.o"))
        with self.assertRaisesRegex(SystemExit, "path"):
            snapshot(self.app)

    @patch.object(Path, "home", return_value=Path("/Users/runner"))
    def test_runner_only_allows_public_dependency_paths(self, _home):
        self.launcher.write_bytes(b"/Users/runner/work/dawn/dawn/src/a.cpp\0/Users/runner/.cargo/registry/src/b.rs")
        snapshot(self.app)
        for name in ("work/forget-me-not/player.o", ".cargo/config.toml", "Documents/card"):
            self.launcher.write_bytes(os.fsencode(Path.home() / name))
            with self.subTest(name=name), self.assertRaisesRegex(SystemExit, "path"):
                snapshot(self.app)

    def test_mac_plist_uses_sdl_resource_directory(self):
        info = plistlib.loads(Path(__file__).with_name("Info.plist.in").read_bytes())
        self.assertEqual(info.get("SDL_FILESYSTEM_BASE_DIR_TYPE", "resource"), "resource")

    def signed_layout(self, *, seed: bytes | None = None):
        contents = self.app / "Contents"
        (contents / "Info.plist").write_bytes(plistlib.dumps({
            "CFBundleIdentifier": "org.forget-me-not.hmawl",
            "CFBundleExecutable": "hmawl",
            "CFBundleIconFile": "Forget-Me-Not.icns",
        }))
        files = {}
        for name in ("Forget-Me-Not.icns", "initial_pipeline_cache.db", "LICENSE", "THIRD_PARTY.md",
                     "licenses/Dawn/LICENSE", "licenses/FFmpeg/COPYING.LGPLv2.1", "licenses/FFmpeg/LICENSE.md"):
            resource = contents / "Resources" / name
            resource.parent.mkdir(parents=True, exist_ok=True)
            data = b"resource"
            if name == pipelines.NAME:
                data = pipelines.seed() if seed is None else seed
            resource.write_bytes(data)
            files[f"Resources/{name}"] = {"hash2": hashlib.sha256(data).digest()}
        (contents / "Frameworks").mkdir()
        for name in ("libavcodec.63.dylib", "libavutil.61.dylib"):
            (contents / "Frameworks" / name).write_bytes(b"decoder")
            files[f"Frameworks/{name}"] = {"cdhash": bytes(20)}
        (contents / "_CodeSignature").mkdir()
        (contents / "_CodeSignature/CodeResources").write_bytes(plistlib.dumps({"files2": files}))

    def test_signed_layout_requires_the_startup_seed(self):
        self.signed_layout()
        check_layout(self.app)
        contents = self.app / "Contents"
        manifest = contents / "_CodeSignature/CodeResources"
        data = plistlib.loads(manifest.read_bytes())
        name = "Resources/initial_pipeline_cache.db"
        (contents / name).unlink()
        del data["files2"][name]
        manifest.write_bytes(plistlib.dumps(data))
        with self.assertRaisesRegex(SystemExit, "initial_pipeline_cache"):
            check_layout(self.app)

    def test_rejects_signed_substitute_for_the_seed(self):
        self.signed_layout(seed=b"runtime cache")
        with self.assertRaisesRegex(SystemExit, "initial_pipeline_cache"):
            check_layout(self.app)

    def test_rejects_signed_runtime_cache_and_sidecars(self):
        self.signed_layout()
        contents = self.app / "Contents"
        manifest = contents / "_CodeSignature/CodeResources"
        original = manifest.read_bytes()
        for extra in ("pipeline_cache.db", "initial_pipeline_cache.db-wal", "initial_pipeline_cache.db-shm",
                      "initial_pipeline_cache.db-journal"):
            name = f"Resources/{extra}"
            (contents / name).write_bytes(b"runtime")
            data = plistlib.loads(original)
            data["files2"][name] = {"hash2": hashlib.sha256(b"runtime").digest()}
            manifest.write_bytes(plistlib.dumps(data))
            with self.subTest(name=name), self.assertRaisesRegex(SystemExit, extra):
                check_layout(self.app)
            (contents / name).unlink()

    def test_rejects_bundle_that_looks_outside_resources_for_seed(self):
        self.signed_layout()
        path = self.app / "Contents/Info.plist"
        info = plistlib.loads(path.read_bytes())
        info["SDL_FILESYSTEM_BASE_DIR_TYPE"] = "parent"
        path.write_bytes(plistlib.dumps(info))
        with self.assertRaisesRegex(SystemExit, "Resources"):
            check_app(self.app)

    def test_refuses_user_data_and_preserves_existing_archive(self):
        self.signed_layout()
        previous = self.work / ARCHIVE
        previous.write_bytes(b"previous")
        for name in ("game.iso", "GYWEE9.awlcard", ".DS_Store"):
            extra = self.app / "Contents/Resources" / name
            extra.write_bytes(b"private")
            with self.subTest(name=name), self.assertRaisesRegex(SystemExit, name):
                archive(self.work)
            self.assertEqual(previous.read_bytes(), b"previous")
            extra.unlink()

    def test_changed_signed_resource_is_refused(self):
        self.signed_layout()
        (self.app / "Contents/Resources/LICENSE").write_bytes(b"changed")
        with self.assertRaisesRegex(SystemExit, "LICENSE"):
            archive(self.work)
        self.assertFalse((self.work / ARCHIVE).exists())

    def test_extracted_launcher_must_be_executable_before_replacement(self):
        self.signed_layout()
        self.launcher.chmod(0o644)
        previous = self.work / ARCHIVE
        previous.write_bytes(b"previous")
        with self.assertRaisesRegex(SystemExit, "executable"):
            archive(self.work)
        self.assertEqual(previous.read_bytes(), b"previous")
        self.assertEqual(set(self.work.iterdir()), {self.app, previous})

    def test_malformed_resource_manifest_is_refused(self):
        self.signed_layout()
        manifest = self.app / "Contents/_CodeSignature/CodeResources"
        data = plistlib.loads(manifest.read_bytes())
        data["files2"]["Resources/LICENSE"] = b"invalid"
        manifest.write_bytes(plistlib.dumps(data))
        with self.assertRaisesRegex(SystemExit, "CodeResources"):
            archive(self.work)
