#!/usr/bin/env python3
"""Verify a GYWEE9 revision 0 ISO, then link it for Linux or extract the four GameCube code files."""

import argparse
import hashlib
import struct
from pathlib import Path
from typing import BinaryIO, Iterator

ROOT = Path(__file__).resolve().parents[1]
DISC_SIZE = 1_459_978_240
DISC_SHA1 = "8d0f26063d0ebf2ea3e7a18e86de01b8cc1e5191"
MODULES = (b"wlp0.rel", b"wlp1.rel", b"wlp2.rel")


def read_at(disc: BinaryIO, offset: int, size: int) -> bytes:
    disc.seek(offset)
    data = disc.read(size)
    if len(data) != size:
        raise ValueError(f"Short read at 0x{offset:X}. Expected {size} bytes, got {len(data)}")
    return data


def disc_files(table: bytes) -> Iterator[tuple[bytes, int, int]]:
    """Yield file names, offsets and lengths from a GameCube file system table."""
    if len(table) < 12:
        raise ValueError("Missing GameCube file system table")
    count = struct.unpack_from(">I", table, 8)[0]
    names = 12 * count
    if not count or names > len(table):
        raise ValueError(f"Invalid file count {count} in the file system table")
    for tag, offset, size in struct.iter_unpack(">III", table[12:names]):
        if tag >> 24:
            continue  # directory
        start = names + tag
        end = table.find(b"\0", start)
        if end < 0:
            raise ValueError("Invalid file name in the file system table")
        yield table[start:end], offset, size


def module_ranges(table: bytes) -> dict[str, tuple[int, int]]:
    """Resolve the three modules by name in the GameCube file system table."""
    result = {}
    for name, offset, size in disc_files(table):
        if name in MODULES:
            key = "files/" + name.decode("ascii")
            if key in result:
                raise ValueError(f"Duplicate module {key}")
            result[key] = offset, size
    if len(result) != len(MODULES):
        raise ValueError("Expected wlp0.rel, wlp1.rel and wlp2.rel on the disc")
    return result


def verify(disc: BinaryIO) -> bytes:
    header = read_at(disc, 0, 0x440)
    if header[0x1C:0x20] != b"\xC2\x33\x9F\x3D":
        raise ValueError("Expected a GameCube ISO. Convert compressed images to ISO in Dolphin")
    if header[:8] != b"GYWEE9\0\0":
        raise ValueError("This project requires Harvest Moon: A Wonderful Life (USA), GYWEE9 revision 0")
    size = disc.seek(0, 2)
    if size != DISC_SIZE:
        raise ValueError(f"Expected a full {DISC_SIZE:,}-byte ISO, got {size:,} bytes")
    disc.seek(0)
    digest = hashlib.sha1()
    while block := disc.read(1024 * 1024):
        digest.update(block)
    if digest.hexdigest() != DISC_SHA1:
        raise ValueError(f"Disc SHA-1 {digest.hexdigest()} differs from {DISC_SHA1}. Check your dump")
    return header


def link_iso(source: Path, output: Path) -> None:
    """Link the verified disc in place, preserving existing images and broken links."""
    target = output / "game.iso"
    source = source.resolve(strict=True)
    output.mkdir(exist_ok=True, parents=True)
    try:
        target.symlink_to(source)
    except FileExistsError:
        if not target.exists() or not target.samefile(source):
            raise ValueError(f"Preserved {target}. Move it aside or pass --iso to the game") from None


def extract(disc: BinaryIO) -> dict[str, bytes]:
    header = verify(disc)
    dol, fst, length = struct.unpack_from(">III", header, 0x420)
    ranges = module_ranges(read_at(disc, fst, length))
    # In this revision main.dol ends at the start of the file system table.
    ranges["sys/main.dol"] = dol, fst - dol
    return {name: read_at(disc, start, size) for name, (start, size) in ranges.items()}


def install(files: dict[str, bytes], output: Path) -> None:
    checks = (ROOT / "config/GYWEE9/build.sha1").read_text().splitlines()
    expected = {Path(path).name: digest for digest, path in (line.split() for line in checks)}
    for name, data in files.items():
        path = output / name
        if hashlib.sha1(data).hexdigest() != expected[path.name]:
            raise ValueError(f"{name} does not match the USA executable. Check your dump")
        if path.exists() and path.read_bytes() != data:
            raise ValueError(f"Preserved a different file at {path}. Move it aside and retry")
    for name, data in files.items():
        path = output / name
        path.parent.mkdir(exist_ok=True, parents=True)
        if not path.exists():
            with path.open("xb") as file:
                file.write(data)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("iso", type=Path, nargs="?", default=ROOT / "orig/GYWEE9/game.iso")
    parser.add_argument("--out", type=Path, default=ROOT / "orig/GYWEE9")
    parser.add_argument("--link-only", action="store_true", help="Link game.iso without extracting any files")
    args = parser.parse_args()
    try:
        with args.iso.open("rb") as disc:
            if args.link_only:
                verify(disc)
                link_iso(args.iso, args.out)
                print(f"Verified GYWEE9 revision 0 at {args.out / 'game.iso'}")
                return
            files = extract(disc)
        install(files, args.out)
    except (OSError, ValueError) as error:
        parser.exit(1, f"Disc setup failed. {error}\n")
    print(f"Verified GYWEE9 revision 0 and all four executables in {args.out}")


if __name__ == "__main__":
    main()
