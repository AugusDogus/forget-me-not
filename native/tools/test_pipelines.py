"""Exercise the title settings without a game disc, graphics device or driver cache."""

import sqlite3
import tempfile
import unittest
from contextlib import closing
from pathlib import Path

from . import pipelines


class PipelineTests(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.root = Path(work.name)
        self.db = self.root / "pipeline_cache.db"
        self.source = self.root / "pipelines.txt"
        for path, symbol, version in pipelines.VERSIONS:
            header = self.root / path
            header.parent.mkdir(parents=True, exist_ok=True)
            header.write_text(f"constexpr int {symbol} = {version};\n")

    def test_round_trip(self):
        pipelines.make(self.db, self.root)
        with closing(sqlite3.connect(self.db)) as db:
            rows = db.execute("SELECT type, hash, config_version, config_size, length(config), first_frame_used "
                              "FROM pipeline_cache ORDER BY first_frame_used").fetchall()
            self.assertEqual(db.execute("SELECT value FROM aurora_schema").fetchall(), [(1,)])
        self.assertEqual([r[5] for r in rows], list(range(87)))
        self.assertEqual(len({r[:2] for r in rows}), 87)
        self.assertEqual({(r[0], *r[2:5]) for r in rows}, {(0, 5, 8, 8), (1, 14, 2772, 2772)})
        self.assertLess(min(r[1] for r in rows), 0)
        pipelines.collect(self.source, [self.root, self.root])
        self.assertEqual(self.source.read_text(), pipelines.LIST.read_text())
        before = self.db.read_bytes()
        pipelines.make(self.db, self.root)
        self.assertEqual(self.db.read_bytes(), before)

    def test_stale_aurora_keeps_previous_file(self):
        self.db.write_bytes(b"keep")
        (self.root / "lib/gx/pipeline.hpp").write_text("constexpr int GXPipelineConfigVersion = 13;")
        with self.assertRaisesRegex(ValueError, "GXPipelineConfigVersion"):
            pipelines.make(self.db, self.root)
        self.assertEqual(self.db.read_bytes(), b"keep")

    def test_stage_only_the_generated_resource(self):
        source = self.root / pipelines.NAME
        pipelines.make(source, self.root)
        self.db.write_bytes(b"personal pipeline cache")
        (self.root / "dawn_cache.db").write_bytes(b"driver cache")
        folder = self.root / "package"
        target = pipelines.stage(self.root, folder)
        self.assertEqual(list(folder.iterdir()), [folder / "initial_pipeline_cache.db"])
        pipelines.validate(target)
        self.assertEqual(target.read_bytes(), source.read_bytes())

    def test_invalid_seed_preserves_existing_package(self):
        source = self.root / pipelines.NAME
        original = pipelines.seed()
        folder = self.root / "package"
        folder.mkdir()
        target = folder / pipelines.NAME
        target.write_bytes(b"keep")
        for data in (None, original + b"extra", original[:-1] + bytes([original[-1] ^ 1])):
            if data:
                source.write_bytes(data)
            with self.assertRaisesRegex(SystemExit, "Rebuild hmawl"):
                pipelines.stage(self.root, folder)
            self.assertEqual(target.read_bytes(), b"keep")

    def test_seed_must_be_a_regular_file(self):
        self.db.write_bytes(pipelines.seed())
        source = self.root / pipelines.NAME
        try:
            source.symlink_to(self.db)
        except OSError as error:
            self.skipTest(f"Cannot create a symlink on this platform: {error}")
        with self.assertRaisesRegex(SystemExit, "Invalid pipeline seed"):
            pipelines.validate(source)

    def test_reject_unfinished_or_invalid_cache(self):
        pipelines.make(self.db, self.root)
        self.source.write_text("keep")
        wal = self.root / "pipeline_cache.db-wal"
        wal.write_bytes(b"pending changes")
        with self.assertRaisesRegex(ValueError, "close"):
            pipelines.collect(self.source, [self.root])
        wal.unlink()
        with closing(sqlite3.connect(self.db)) as db:
            db.execute("UPDATE pipeline_cache SET config = x'00' WHERE type = 1")
            db.commit()
        with self.assertRaisesRegex(ValueError, "config"):
            pipelines.collect(self.source, [self.root])
        self.assertEqual(self.source.read_text(), "keep")

    def test_bad_delta(self):
        self.source.write_text("base 0 0500000001000100\n0 0000000000000000 8:01\n")
        with self.assertRaisesRegex(ValueError, "offset"):
            pipelines.read_list(self.source)

    def test_missing_or_duplicate_config(self):
        lines = pipelines.LIST.read_text().splitlines()
        for replacement in ("", lines[-2]):
            self.source.write_text("\n".join([*lines[:-1], replacement]))
            with self.assertRaisesRegex(ValueError, "87 distinct"):
                pipelines.read_list(self.source)
