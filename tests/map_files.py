"""Repack verified map resources for MapResources::LoadAll on a host machine."""

import hashlib
import struct
import subprocess
import sys
from pathlib import Path

from spatial import native_tree
from tools.setup_disc import disc_files, read_at


def native_archive(blob: bytes) -> bytes:
    magic, table, length, start = struct.unpack_from(">4I", blob)
    root = struct.unpack_from(">3I", blob, table)
    result = bytearray(blob[:start])
    struct.pack_into("=4I", result, 0, magic, table, length, start)
    struct.pack_into("=3I", result, table, *root)
    for i in range(1, root[2]):
        tag, pos, size = struct.unpack_from(">3I", blob, table + i * 12)
        assert tag < 1 << 24 and pos + size <= len(blob)
        data = native_tree(blob[pos:pos + size])
        result.extend(bytes(-len(result) % 32))
        struct.pack_into("=3I", result, table + i * 12, tag, len(result), len(data))
        result.extend(data)
    return bytes(result)


def native_triggers(blob: bytes) -> bytes:
    magic, rooms = struct.unpack_from(">II", blob)
    word = struct.calcsize("P")
    result = bytearray(struct.pack("=II", magic, rooms) + bytes(rooms * word))
    for i, (offset,) in enumerate(struct.iter_unpack(">I", blob[8:8 + 4 * rooms])):
        count, = struct.unpack_from(">I", blob, offset)
        result.extend(bytes(-len(result) % word))
        address = len(result)
        struct.pack_into("@P", result, 8 + i * word, address)
        result.extend(struct.pack("=I", count) + bytes(word - 4 + count * word))
        for j in range(count):
            record, = struct.unpack_from(">I", blob, offset + 4 + j * 4)
            kind, points = struct.unpack_from(">II", blob, record)
            coords = struct.unpack_from(f">{points * 3}f", blob, record + 8)
            struct.pack_into("@P", result, address + (j + 1) * word, len(result))
            result.extend(struct.pack(f"=II{len(coords)}f", kind, points, *coords))
    return bytes(result)


def check(image: Path, program: Path) -> None:
    archives = (b"maperase.col.arc", b"mapse.col.arc", b"roomobj.col.arc")
    with image.open("rb") as disc:
        start, size = struct.unpack(">II", read_at(disc, 0x424, 8))
        files = {
            name: read_at(disc, pos, length)
            for name, pos, length in disc_files(read_at(disc, start, size))
            if name.endswith(b".col") or name in archives + (b"listener.oqt", b"trigger.spl")
        }
    if hashlib.sha1(b"".join(files.values())).hexdigest() != "d66a8f98111c93781a0234fef0c08c388cf504a4":
        raise ValueError("Map files differ from GYWEE9 revision 0. Check your disc")
    stream = bytearray(struct.pack("=II", struct.calcsize("P"), len(files)))
    for name, blob in files.items():
        if name in archives:
            data = native_archive(blob)
        elif name == b"trigger.spl":
            data = native_triggers(blob)
        else:
            data = native_tree(blob)
        stream.extend(struct.pack("=32sI", name, len(data)))
        stream.extend(data)
    subprocess.run([program, "--disc"], input=stream, check=True)


if __name__ == "__main__":
    check(Path(sys.argv[1]), Path(sys.argv[2]))
