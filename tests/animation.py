"""Convert the retail animation tracks to the host byte order and pointer width."""

import array
import hashlib
import struct
import subprocess
import sys
from pathlib import Path

from resources import resources
from tools.setup_disc import read_at

MAGIC = 0x00AC7472
DIGEST = "65de27c245fcac760be8370eeaaf161cbff6e737"


def native_clip(data: bytes, word: int) -> bytes:
    version, count, field = struct.unpack_from(">IHH", data)
    assert version == MAGIC and count
    header = struct.Struct("@fPHHBBBB0P" if word == 8 else "=fIHHBBBB")
    old_end = 8 + count * 16
    new_end = 8 + count * header.size
    image = bytearray(struct.pack("=IHH", version, count, field))
    checks = bytearray()
    for duration, offset, keys, node, fmt, flags, modes, fixed in struct.iter_unpack(">fIHHBBBB", data[8:old_end]):
        # All retail tracks use signed halfwords, with step/linear vectors
        # and either a constant rotation or a spherical curve with one control.
        assert fmt >> 4 == 3 and not ((flags | fixed) & 0x14)
        assert modes & 3 < 2 and (modes >> 2) & 3 < 2
        assert modes >> 4 == (7 if flags & 8 else 0)
        assert keys and old_end <= offset < len(data) and offset % 2 == 0
        rotation = 2 * (4 - (flags >> 5).bit_count())
        constants = 6 * (fixed & 3).bit_count() + (rotation if fixed & 8 else 0)
        values = 6 * (flags & 3).bit_count() + (rotation if flags & 8 else 0)
        stride = 2 + values + (rotation if flags & 8 else 0)
        assert offset + constants + stride * keys <= len(data)
        start = offset - old_end + new_end
        image.extend(header.pack(duration, start, keys, node, fmt, flags, modes, fixed))
        checks.extend(struct.pack("=IIII", start, constants, values, stride))

    payload = array.array("h", data[old_end:])
    if sys.byteorder == "little":
        payload.byteswap()
    image.extend(payload.tobytes())
    return struct.pack("=I", len(image)) + image + checks


def check(image: Path, program: Path) -> None:
    word = int(subprocess.check_output([program, "--pointer-size"]))
    if word not in (4, 8) or word > struct.calcsize("P"):
        raise ValueError(f"Unsupported pointer size {word}")
    with image.open("rb") as disc:
        clips = [read_at(disc, pos, length) for _, _, pos, length, magic in resources(disc) if magic == MAGIC]
    if len(clips) != 1432 or hashlib.sha1(b"".join(clips)).hexdigest() != DIGEST:
        raise ValueError("Unexpected animation data. Check the GYWEE9 revision 0 disc")
    stream = bytearray(struct.pack("=II", word, len(clips)))
    for clip in clips:
        stream.extend(native_clip(clip, word))
    subprocess.run([program, "--disc"], input=stream, check=True)


if __name__ == "__main__":
    check(Path(sys.argv[1]), Path(sys.argv[2]))
