"""Repack verified big-endian COL and OQT files for native pointer sizes."""

import hashlib
import struct
import subprocess
import sys
from pathlib import Path
from typing import BinaryIO, Iterator

from tools.setup_disc import disc_files, read_at

COL = 0xE7E3F1F4
OQT = 0xEDEFF1F4
DIGEST = "c0ddd0e6a77a5c107d5f992fffc033d46738617c"


def spatial_files(disc: BinaryIO) -> Iterator[bytes]:
    start, length = struct.unpack(">II", read_at(disc, 0x424, 8))
    for name, offset, size in disc_files(read_at(disc, start, length)):
        if name.endswith((b".col", b".oqt")):
            yield read_at(disc, offset, size)
        elif name.endswith(b".arc") and size >= 32:
            magic, table, length = struct.unpack(">III", read_at(disc, offset, 12))
            if magic != 0x55AA382D:
                continue
            assert table + length <= size
            for _, pos, count in disc_files(read_at(disc, offset + table, length)):
                # Many indoor archives call every file "@". Identify entries by magic.
                assert pos + count <= size
                if count >= 8 and int.from_bytes(read_at(disc, offset + pos, 4), "big") in (COL, OQT):
                    yield read_at(disc, offset + pos, count)


def native_tree(data: bytes) -> bytes:
    """Preserve tree order and relative pointers, expanding offsets on 64-bit hosts."""
    magic, version = struct.unpack_from(">II", data)
    assert magic in (COL, OQT)
    packed = magic == COL and data[4] == 1
    if magic == COL:
        assert data[4] in (0, 1) and data[5] < 31
        result = bytearray(struct.pack("@I4B", magic, *data[4:8]))
    else:
        assert version in (1, 2)
        result = bytearray(struct.pack("@II", magic, version))

    coords = "6h" if packed else "6f"
    source = struct.Struct(">" + coords + ("10I" if magic == COL else "5I"))
    target = struct.Struct("@" + coords + ("4P3I3P" if magic == COL else "4PI"))
    used = set()
    consumed = 8

    def records(start: int, count: int, fmt: str) -> None:
        nonlocal consumed
        end = start + count * struct.calcsize(">" + fmt)
        assert end <= len(data)
        for fields in struct.iter_unpack(">" + fmt, data[start:end]):
            result.extend(struct.pack("=" + fmt, *fields))
        consumed += end - start

    def visit(address: int) -> int:
        nonlocal consumed
        assert address not in used and address % 4 == 0
        used.add(address)
        fields = source.unpack_from(data, address)
        children = fields[6:10]
        count = fields[10]
        consumed += source.size
        result.extend(bytes(-len(result) % struct.calcsize("P")))
        dest = len(result)
        result.extend(bytes(target.size))
        if magic == COL:
            vertices, extra, faces_at, verts_at, extra_at = fields[11:]
            assert not any(children) or (all(children) and not count and not vertices)
            assert extra == extra_at == 0
            assert faces_at == source.size and verts_at == faces_at + 8 * count
            indices = data[address + faces_at:address + verts_at]
            for _, a, b, c in struct.iter_unpack(">4H", indices):
                assert max(a, b, c) < vertices
            records(address + faces_at, count, "4H")
            records(address + verts_at, vertices, "4h" if packed else "3f")
            payload = (count, vertices, 0, target.size, target.size + 8 * count, 0)
        else:
            if any(children):
                assert count == sum(source.unpack_from(data, p)[10] for p in children if p)
            else:
                records(address + source.size, count, "2H12f" if version == 1 else "2H3f")
            payload = (count,)
        offsets = [visit(child) if child else 0 for child in children]
        target.pack_into(result, dest, *fields[:6], *offsets, *payload)
        return dest

    assert visit(8) == 8 and consumed == len(data)
    return bytes(result)


def check_trees(image: Path, program: Path) -> None:
    with image.open("rb") as disc:
        files = list(spatial_files(disc))
    # The original in-place relocation routines expect trusted input.
    if hashlib.sha1(b"".join(files)).hexdigest() != DIGEST:
        raise ValueError("Tree files differ from GYWEE9 revision 0. Check your disc before testing")
    stream = bytearray(struct.pack("@I", struct.calcsize("P")))
    for data in files:
        tree = native_tree(data)
        stream.extend(struct.pack("@I", len(tree)))
        stream.extend(tree)
    subprocess.run([program, "--disc"], input=stream, check=True)


if __name__ == "__main__":
    check_trees(Path(sys.argv[1]), Path(sys.argv[2]))
