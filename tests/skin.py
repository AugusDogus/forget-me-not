"""Translate SKN records and compute a fixed-point reference for a test pose."""

import hashlib
import struct
import subprocess
import sys
from pathlib import Path

from gpl import MAGIC as GPL, native_palette
from resources import resources
from tools.setup_disc import read_at

DIGEST = "c68e49bd52839090da4888152efcbbf9418b1e8f"


def aligned(n: int) -> int:
    return (n + 31) & ~31


def native_skin(data: bytes, word: int) -> bytes:
    """Resize pointer tables. Payload references and vertex offsets use different bases."""
    a, b, c, scale, flag, first, second, third, clear, size, flush, count = struct.unpack_from(">HHHBB7I", data)
    assert not flag and 12 <= scale <= 14
    header = struct.Struct("@HHHBBPPPPIPI0P" if word == 8 else "=HHHBB7I")
    single = struct.Struct("@48xPPHHB0P" if word == 8 else "=48xIIHHB3x")
    dual = struct.Struct("@96xPPPHHHB0P" if word == 8 else "=96xIIIHHHBx")
    acc = struct.Struct("@48xPPPPHH0P" if word == 8 else "=48xIIIIHH")
    start = header.size
    middle = start + a * single.size
    end = middle + b * dual.size
    payload = aligned(36 + a * 64 + b * 116 + c * 68)
    shift = aligned(end + c * acc.size) - payload
    image = bytearray(len(data) + shift)
    image[payload + shift:] = data[payload:]
    header.pack_into(image, 0, a, b, c, scale, flag, start if a else 0, middle if b else 0,
                     end if c else 0, clear, size, flush + shift if count else 0, count)

    def shorts(offset: int, length: int) -> int:
        assert payload <= offset and offset + length * 2 <= len(data)
        values = struct.unpack_from(f">{length}H", data, offset)
        struct.pack_into(f"={length}H", image, offset + shift, *values)
        return offset + shift

    if count:
        shorts(flush, count)
    for i in range(a):
        src, dst, bone, n, pad = struct.unpack_from(">IIHHB", data, first + i * 64 + 48)
        single.pack_into(image, start + i * single.size, shorts(src, 6 * n + pad // 2), dst, bone, n, pad)
    for i in range(b):
        src, w, dst, j, k, n, pad = struct.unpack_from(">IIIHHHB", data, second + i * 116 + 96)
        dual.pack_into(image, middle + i * dual.size, shorts(src, 6 * n + pad // 2), w + shift, dst, j, k, n, pad)
    for i in range(c):
        src, indices, dst, w, bone, n = struct.unpack_from(">IIIIHH", data, third + i * 68 + 48)
        acc.pack_into(image, end + i * acc.size, shorts(src, 6 * n), shorts(indices, n),
                      dst, w + shift, bone, n)
    return struct.pack("=I", len(image)) + image


def reference(data: bytes, palette: bytes) -> bytes:
    """Rotate positions and normals 90 degrees, translating positions by bone ID."""
    a, b, c, scale, _, first, second, third, clear, size, _, _ = struct.unpack_from(">HHHBB7I", data)
    sections, entries = struct.unpack_from(">II", palette, 12)
    for i in range(sections):
        section, = struct.unpack_from(">I", palette, entries + i * 8)
        positions, = struct.unpack_from(">I", palette, section)
        if positions:
            base, count, fmt, components = struct.unpack_from(">IHBB", palette, section + positions)
            if components == 6:
                break
    else:
        raise ValueError("Missing interleaved position and normal array")
    assert fmt == 0x30 + scale
    vertices = palette[section + base:section + base + count * 12]
    output = bytearray(aligned(len(vertices)))

    def transform(src: int, dst: int, weight: int, offset: int, add: bool) -> None:
        x, y, z, nx, ny, nz = struct.unpack_from(">6h", data, src)
        old = struct.unpack_from("=6h", output, dst) if add else (0,) * 6
        values = (-y * weight + offset, x * weight, z * weight, -ny * weight, nx * weight, nz * weight)
        row = (max(-32768, min(32767, int(start + new / 256))) for start, new in zip(old, values))
        struct.pack_into("=6h", output, dst, *row)

    for i in range(a + b):
        if i < a:
            src, dst, bone, n, pad = struct.unpack_from(">IIHHB", data, first + i * 64 + 48)
        else:
            src, w, j, k, l, n, pad = struct.unpack_from(">IIIHHHB", data, second + (i - a) * 116 + 96)
            dst = j
        assert pad in (0, 4, 8) and dst % 32 == 0 and src % 32 == 0
        assert data[src + pad:src + pad + 12*n] == vertices[dst + pad:dst + pad + 12*n]
        for v in range(n):
            if i < a:
                weight, translation = 256, bone * 256
            else:
                left, right = data[w + v*2:w + v*2 + 2]
                weight, translation = left + right, k * left + l * right
            transform(src + pad + v*12, dst + pad + v*12, weight, translation * 8, False)
    # dcbz clears complete cache lines, rounding the base down.
    start = clear & ~31
    assert start + size <= len(output) and size % 32 == 0
    output[start:start + size] = bytes(size)
    for i in range(c):
        src, ids, dst, w, bone, n = struct.unpack_from(">IIIIHH", data, third + i * 68 + 48)
        for v in range(n):
            index, = struct.unpack_from(">H", data, ids + 2*v)
            assert index < count
            weight = data[w + v]
            transform(src + 12*v, dst + 12*index, weight, weight * bone * 8, True)
    return struct.pack("=I", len(output)) + output


def check(image: Path, program: Path) -> None:
    word = int(subprocess.check_output([program, "--pointer-size"]))
    if word not in (4, 8) or word > struct.calcsize("P"):
        raise ValueError(f"Unsupported pointer size {word}")
    with image.open("rb") as disc:
        files = list(resources(disc))
        palettes = {(base, name.lower()): (pos, size) for base, name, pos, size, kind in files if kind == GPL}
        skins = [(base, name.lower(), read_at(disc, pos, size))
                 for base, name, pos, size, _ in files if name.lower().endswith(b".skn")]
        digest = hashlib.sha1(b"".join(data for _, _, data in skins)).hexdigest()
        if len(skins) != 161 or digest != DIGEST:
            raise ValueError("Unexpected skin data. Check the GYWEE9 revision 0 disc")
        stream = bytearray(struct.pack("=II", word, len(skins)))
        for base, name, data in skins:
            palette = read_at(disc, *palettes[base, name[:-4] + b".gpl"])
            converted = native_palette(palette, word)
            size, = struct.unpack_from("=I", converted)
            stream.extend(converted[:4])
            stream.extend(converted[8:8 + size])
            stream.extend(native_skin(data, word))
            stream.extend(reference(data, palette))
    subprocess.run([program, "--skins"], input=stream, check=True)


if __name__ == "__main__":
    check(Path(sys.argv[1]), Path(sys.argv[2]))
