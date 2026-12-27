"""Traverse GameCube disc and nested ARC file tables in retail entry order."""

import struct
from typing import BinaryIO, Iterator

from tools.setup_disc import disc_files, read_at

ARC = 0x55AA382D


def resources(disc: BinaryIO) -> Iterator[tuple[int, bytes, int, int, int]]:
    """Return archive base, local name, absolute offset, length and file magic."""
    def visit(base: int, size: int, table: int, length: int, depth: int):
        if table + length > size or depth > 8:
            raise ValueError(f"Invalid ARC table or nesting at 0x{base:X}")
        for name, offset, count in disc_files(read_at(disc, base + table, length)):
            if offset + count > size:
                raise ValueError(f"{name!r} extends past the archive at 0x{base:X}")
            if count < 12:
                continue
            start = base + offset
            magic, index, span = struct.unpack(">III", read_at(disc, start, 12))
            if magic == ARC:
                yield from visit(start, count, index, span, depth + 1)
            else:
                yield base, name, start, count, magic

    fst, length = struct.unpack(">II", read_at(disc, 0x424, 8))
    yield from visit(0, disc.seek(0, 2), fst, length, 0)
