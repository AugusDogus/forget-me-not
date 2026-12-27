"""Build Aurora's initial pipeline database from the game's draw settings.

Adapted from Jibolba's extern/pipelines.py. To refresh the text list, run
an unseeded player with --headless --no-card --frames 1124 in fresh private
profiles at 4:3 and 16:9. Pass their closed gx-v2 directories to collect.
The normal build only needs the checked-in list and staged Aurora sources.
"""

import argparse
import re
import sqlite3
import tempfile
from collections import Counter
from contextlib import closing
from pathlib import Path

LIST = Path(__file__).with_name("pipelines.txt")
NAME = "initial_pipeline_cache.db"
SCHEMA = 1
# ShaderType -> (PipelineConfig version, sizeof(PipelineConfig)).
FORMATS = {0: (5, 8), 1: (14, 2772)}
VERSIONS = (
    ("lib/gfx/pipeline_cache.cpp", "PipelineCacheSchema", SCHEMA),
    ("lib/gfx/clear.hpp", "ClearPipelineConfigVersion", FORMATS[0][0]),
    ("lib/gx/pipeline.hpp", "GXPipelineConfigVersion", FORMATS[1][0]),
)
TABLES = f"""
PRAGMA page_size=4096;
PRAGMA auto_vacuum=NONE;
PRAGMA secure_delete=ON;
CREATE TABLE aurora_schema(value INTEGER);
INSERT INTO aurora_schema VALUES({SCHEMA});
CREATE TABLE pipeline_cache(type INTEGER NOT NULL, hash INTEGER NOT NULL, config_version INTEGER NOT NULL,
    config_size INTEGER NOT NULL, config BLOB NOT NULL, first_frame_used INTEGER NOT NULL, PRIMARY KEY(type,hash));
"""
Row = tuple[int, int, bytes]


def check_config(kind: int, data: bytes) -> None:
    if not isinstance(data, bytes) or FORMATS.get(kind) != (int.from_bytes(data[:4], "little"), len(data)):
        raise ValueError(f"Invalid Aurora pipeline config for type {kind}. Capture fresh title settings.")


def check_title(rows: list[Row]) -> None:
    if len(rows) != 87 or len({r[:2] for r in rows}) != 87 or {r[0] for r in rows} != FORMATS.keys():
        raise ValueError("Expected 87 distinct boot and title configs. Collect both 4:3 and 16:9 without enhancements.")


def read_list(path: Path) -> list[Row]:
    bases: dict[int, bytes] = {}
    rows = []
    for number, line in enumerate(path.read_text().splitlines(), 1):
        if not line or line.startswith("#"):
            continue
        tag, key, *edits = line.split()
        if tag == "base":
            kind = int(key)
            data = bytes.fromhex("".join(edits))
            check_config(kind, data)
            bases[kind] = data
            continue
        kind = int(tag)
        if kind not in bases or not re.fullmatch("[0-9a-f]{16}", key):
            raise ValueError(f"{path}:{number} expected a known pipeline type and a 64-bit hash")
        config = bytearray(bases[kind])
        end = 0
        for edit in edits:
            offset, value = edit.split(":")
            start, patch = int(offset, 16), bytes.fromhex(value)
            if start < end or not patch or start + len(patch) > len(config):
                raise ValueError(f"{path}:{number} invalid pipeline config offset {offset}")
            end = start + len(patch)
            config[start:end] = patch
        data = bytes(config)
        check_config(kind, data)
        # SQLite stores Aurora's unsigned 64-bit hash as a signed integer.
        rows.append((kind, int.from_bytes(bytes.fromhex(key), "big", signed=True), data))
    check_title(rows)
    return rows


def seed() -> bytes:
    """Produce only the two Aurora tables, without machine-specific caches."""
    rows = read_list(LIST)
    with tempfile.TemporaryDirectory() as work:
        database = Path(work) / NAME
        with closing(sqlite3.connect(database)) as db:
            db.executescript(TABLES)
            db.executemany("INSERT INTO pipeline_cache VALUES(?,?,?,?,?,?)",
                           ((kind, key, *FORMATS[kind], data, i) for i, (kind, key, data) in enumerate(rows)))
            db.commit()
        # SQLite records the writer's library version in header bytes 96..99.
        # Leave it unspecified so the same settings give identical resources.
        contents = database.read_bytes()
        return contents[:96] + bytes(4) + contents[100:]


def write_seed(output: Path, contents: bytes) -> None:
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output.parent) as work:
        database = Path(work) / NAME
        database.write_bytes(contents)
        database.replace(output)


def make(output: Path, aurora: Path) -> None:
    for filename, symbol, version in VERSIONS:
        source = aurora / filename
        if not re.search(rf"\b{symbol}\s*=\s*{version};", source.read_text()):
            raise ValueError(f"{source} expected {symbol} = {version}. Update the pipeline format and title list.")
    write_seed(output, seed())


def _verified(path: Path) -> bytes:
    # Compare the entire file, including unused pages. Never open a candidate
    # as SQLite or package an extra table, journal or local driver cache.
    try:
        expected = seed()
        if path.is_symlink() or not path.is_file() or path.stat().st_size != len(expected):
            raise ValueError("missing file, link or unexpected size")
        if path.read_bytes() != expected:
            raise ValueError("contents differ from the boot and title settings")
        return expected
    except (OSError, ValueError, sqlite3.Error) as error:
        raise SystemExit(f"Invalid pipeline seed at {path}: {error}. Rebuild hmawl before packaging.") from error


def validate(path: Path) -> None:
    _verified(path)


def stage(build: Path, destination: Path) -> Path:
    target = destination / NAME
    try:
        write_seed(target, _verified(build / NAME))
    except OSError as error:
        raise SystemExit(f"Cannot stage the pipeline seed at {target}: {error}") from error
    return target


def collect(output: Path, folders: list[Path]) -> None:
    first: dict[Row, int] = {}
    for folder in folders:
        path = folder / "pipeline_cache.db"
        if any(path.with_name(path.name + suffix).exists() for suffix in ("-wal", "-journal")):
            raise ValueError(f"{path} has a pending journal. Please close the player before collecting.")
        with closing(sqlite3.connect(path.resolve().as_uri() + "?mode=ro&immutable=1", uri=True)) as db:
            if db.execute("SELECT value FROM aurora_schema").fetchall() != [(SCHEMA,)]:
                raise ValueError(f"{path} uses a different Aurora schema. Capture fresh title settings.")
            for kind, key, version, size, data, frame in db.execute(
                    "SELECT type, hash, config_version, config_size, config, first_frame_used FROM pipeline_cache"):
                check_config(kind, data)
                if (not isinstance(key, int) or (version, size) != FORMATS[kind] or
                        not isinstance(frame, int) or not 0 <= frame <= 1124):
                    raise ValueError(f"{path} has incompatible configs. Use a fresh profile and stop at the title.")
                row = kind, key, data
                first[row] = min(frame, first.get(row, frame))
    rows = sorted(first, key=lambda r: (first[r], r[0], r[1]))
    check_title(rows)

    # Store one common byte pattern per type, then only the changed byte ranges.
    lines = ["# Generated by pipelines.py collect. Each row gives type, hash and hex offset:bytes."]
    bases = {}
    for kind in FORMATS:
        configs = [data for t, _, data in rows if t == kind]
        base = bytes(Counter(column).most_common(1)[0][0] for column in zip(*configs))
        bases[kind] = base
        lines.append(f"base {kind} {base.hex()}")
    for kind, key, data in rows:
        changed = bytes(a != b for a, b in zip(data, bases[kind]))
        edits = [f"{m.start():x}:{data[m.start():m.end()].hex()}" for m in re.finditer(b"\x01+", changed)]
        lines.append(" ".join([str(kind), key.to_bytes(8, "big", signed=True).hex(), *edits]))
    output.write_text("\n".join(lines) + "\n", newline="\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    build = commands.add_parser("make")
    build.add_argument("output", type=Path)
    build.add_argument("aurora", type=Path)
    capture = commands.add_parser("collect")
    capture.add_argument("output", type=Path)
    capture.add_argument("folders", nargs="+", type=Path)
    package = commands.add_parser("stage")
    package.add_argument("build", type=Path)
    package.add_argument("destination", type=Path)
    commands.add_parser("validate").add_argument("path", type=Path)
    args = parser.parse_args()
    try:
        if args.command == "make":
            make(args.output, args.aurora)
        elif args.command == "collect":
            collect(args.output, args.folders)
        elif args.command == "stage":
            stage(args.build, args.destination)
        else:
            validate(args.path)
    except (OSError, sqlite3.Error, ValueError) as error:
        parser.exit(1, f"pipelines.py: {error}\n")
