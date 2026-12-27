"""Check the matched CLZ decoder against the full set of compressed game resources."""

import hashlib
import struct
import subprocess
import sys
from pathlib import Path
from typing import BinaryIO, Iterator

from tools.setup_disc import disc_files, read_at


def compressed(disc: BinaryIO) -> Iterator[bytes]:
    start, length = struct.unpack(">II", read_at(disc, 0x424, 8))
    for _, pos, size in disc_files(read_at(disc, start, length)):
        if size < 16:
            continue
        magic, table, length = struct.unpack(">III", read_at(disc, pos, 12))
        if magic == 0x434C5A00:
            yield read_at(disc, pos, size)
        elif magic == 0x55AA382D:
            assert table + length <= size
            for _, offset, count in disc_files(read_at(disc, pos + table, length)):
                assert offset + count <= size
                if count >= 16 and read_at(disc, pos + offset, 4) == b"CLZ\0":
                    yield read_at(disc, pos + offset, count)


def check(image: Path, program: Path) -> None:
    with image.open("rb") as disc:
        files = list(compressed(disc))
    # Only exercise the unchecked console routine with the known-good inputs.
    if len(files) != 436 or hashlib.sha1(b"".join(files)).hexdigest() != "a3167c4e7f1d0e5c2050559f433ba7cddd7fbb6d":
        raise ValueError("Unexpected CLZ resources. Check the GYWEE9 revision 0 disc")
    stream = bytearray()
    for data in files:
        magic, total, stride, block = struct.unpack_from(">4sIII", data)
        assert stride == 0 and total == block
        stream.extend(struct.pack("=I4sIII", len(data), magic, total, stride, block))
        stream.extend(data[16:])
    result = subprocess.run([program, "--disc"], input=stream, stdout=subprocess.PIPE, check=True)
    # Reference digest from an independent, bounds-checked LZ decoder.
    assert len(result.stdout) == 53_750_487
    assert hashlib.sha1(result.stdout).hexdigest() == "2521ba5e6a43dd7fb718db22038e8ee5e0ffaeef"
    print(f"Verified {len(files)} CLZ files ({len(result.stdout):,} bytes)")


if __name__ == "__main__":
    check(Path(sys.argv[1]), Path(sys.argv[2]))
