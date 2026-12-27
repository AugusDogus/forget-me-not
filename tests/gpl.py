"""Check geometry and texture palette relocation against verified retail assets."""

import hashlib
import struct
import subprocess
import sys
from pathlib import Path

from resources import resources
from tools.setup_disc import read_at

MAGIC = 0x005BBC61
DIGEST = "c4b85e71400dc0559d504744171bc974f6539e60"
TPL = 0x0020AF30
TPL_DIGEST = "ced164c556357589f09bdd138172f3872bf1549d"


def native_texture(data: bytes, word: int) -> bytes:
    """Retain shared headers, using aligned stand-ins for GPU-only pixel buffers."""
    version, count, table = struct.unpack_from(">III", data)
    assert version == TPL and 0 < count <= 0xFFFF
    entries = list(struct.iter_unpack(">II", data[table:table + 8 * count]))
    scale = word // 4
    images = {image for image, _ in entries}
    cluts = {clut for _, clut in entries if clut}
    end = max(table + count * 8, max(images) + 36, max(cluts, default=0) + 12)
    assert 0 not in images and end <= len(data)
    image = bytearray((end * scale + 31) & ~31)
    checks = bytearray()
    buffers: dict[int, int] = {}

    def pointer(at: int, offset: int, pixels: bool = False) -> None:
        assert offset < len(data)
        target = offset * scale
        if pixels:
            assert offset and not offset % 32
            if offset not in buffers:
                buffers[offset] = len(image)
                image.extend(bytes(32))
            target = buffers[offset]
        struct.pack_into("=I" if word == 4 else "=Q", image, at, target)
        checks.extend(struct.pack("=II", at, target))

    struct.pack_into("=II", image, 0, version, count)
    pointer(8, table)
    for i, (header, clut) in enumerate(entries):
        at = (table + 8 * i) * scale
        pointer(at, header)
        pointer(at + word, clut)
    for header in sorted(images):
        at = header * scale
        height, width, fmt, pixels = struct.unpack_from(">HHII", data, header)
        mode = struct.unpack_from(">IIIIfBBBB", data, header + 12)
        assert height and width and not mode[-1]
        struct.pack_into("=HHI", image, at, height, width, fmt)
        pointer(at + 8, pixels, True)
        struct.pack_into("=IIIIfBBBB", image, at + 8 + word, *mode)
    for clut in sorted(cluts):
        at = clut * scale
        colors, unpacked, pad, fmt, pixels = struct.unpack_from(">HBBII", data, clut)
        assert colors and not unpacked
        struct.pack_into("=HBBI", image, at, colors, unpacked, pad, fmt)
        pointer(at + 8, pixels, True)
    return struct.pack("=II", len(image), len(checks) // 8) + image + checks


def native_palette(data: bytes, word: int) -> bytes:
    """Expand the pointer fields and keep a separate list of expected targets."""
    command = "@BBHIPI0P" if word == 8 else "=BBHIII"
    scale = word // 4
    image = bytearray(len(data) * scale)
    checks = bytearray()

    def pointer(at: int, base: int, offset: int, inset: int = 0) -> None:
        assert not offset or base + offset < len(data)
        struct.pack_into("=I" if word == 4 else "=Q", image, at, (offset - inset) * scale + inset)
        expected = (base + offset - inset) * scale + inset if offset else 0
        checks.extend(struct.pack("=II", at, expected))

    def payload(at: int, length: int) -> None:
        assert at + length <= len(data)
        image[at * scale:at * scale + length] = data[at:at + length]

    def string(at: int) -> None:
        payload(at, data.index(0, at) - at + 1)

    def attribute(at: int, section: int, source: int, slot: int) -> None:
        offset, count, fmt, components = struct.unpack_from(">IHBB", data, source)
        struct.pack_into("=HBB", image, at + word, count, fmt, components)
        if slot == 3 and components == 6:
            # Normals start halfway into the same 12-byte records already copied for positions.
            positions, = struct.unpack_from(">I", data, section)
            start, total, encoding, width = struct.unpack_from(">IHBB", data, section + positions)
            assert (offset, count, fmt, components) == (start + 6, total, encoding, width)
            pointer(at, section, offset, inset=6)
            return
        pointer(at, section, offset)
        if offset:
            start = section + offset
            kind = fmt >> 4
            if slot == 1:
                size = (2, 3, 4, 2, 3, 4)[kind]
                if count == 1:
                    # Constant colors are unpacked by the CPU. Other arrays go straight to GX.
                    code = "H" if size == 2 else "I"
                    value, = struct.unpack_from(">" + code, data, start)
                    struct.pack_into("=" + code, image, start * scale, value)
                    return
            else:
                size = (1, 1, 2, 2, 4)[kind] * components
            payload(start, count * size)

    version, size, aux, count, entries = struct.unpack_from(">5I", data)
    assert version == MAGIC and 0 < count <= 0xFFFF
    struct.pack_into("@IIPIP" if word == 8 else "=5I", image, 0, version, size, 0, count, 0)
    pointer(8, 0, aux)
    pointer(struct.calcsize("@IIPI0P" if word == 8 else "=4I"), 0, entries)
    for i in range(count):
        record = entries + 8 * i
        section, name = struct.unpack_from(">II", data, record)
        pointer(record * scale, 0, section)
        pointer(record * scale + word, 0, name)
        string(name)
        offsets = struct.unpack_from(">5I", data, section)
        textures = data[section + 20]
        image[section * scale + 5 * word] = textures
        for slot, offset in enumerate(offsets):
            pointer(section * scale + slot * word, section, offset)
            if not offset:
                continue
            source = section + offset
            if slot == 2:
                for j in range(textures):
                    header = source + 16 * j
                    attribute(header * scale, section, header, slot)
                    path, = struct.unpack_from(">I", data, header + 8)
                    pointer(header * scale + 2 * word, section, path)
                    if path:
                        string(section + path)
            elif slot == 4:
                lists, commands, total = struct.unpack_from(">IIH", data, source)
                pointer(source * scale, section, lists)
                pointer(source * scale + word, section, commands)
                struct.pack_into("=H", image, source * scale + 2 * word, total)
                for j in range(total):
                    original = section + commands + 16 * j
                    kind, slot_id, flags, value, ptr, length = struct.unpack_from(">BBHIII", data, original)
                    dest = (section + commands) * scale + j * struct.calcsize(command)
                    struct.pack_into(command, image, dest, kind, slot_id, flags, value, 0, length)
                    pointer(dest + 8, section, ptr)
                    if ptr:
                        payload(section + ptr, length)
            else:
                attribute(source * scale, section, source, slot)

    return struct.pack("=II", len(image), len(checks) // 8) + image + checks


def check(image: Path, program: Path) -> None:
    word = int(subprocess.check_output([program, "--pointer-size"]))
    if word not in (4, 8) or word > struct.calcsize("P"):
        raise ValueError(f"Unsupported pointer size {word}")
    stream = bytearray(struct.pack("=I", word))
    with image.open("rb") as disc:
        files = list(resources(disc))
        for kind, total, expected in ((TPL, 787, TPL_DIGEST), (MAGIC, 292, DIGEST)):
            selected = [record for record in files if record[4] == kind]
            digest = hashlib.sha1()
            stream.extend(struct.pack("=I", len(selected)))
            for archive, name, pos, length, _ in selected:
                data = read_at(disc, pos, length)
                digest.update(data)
                stream.extend(struct.pack("=II", archive, len(name)))
                stream.extend(name)
                convert = native_texture if kind == TPL else native_palette
                stream.extend(convert(data, word))
            if len(selected) != total or digest.hexdigest() != expected:
                raise ValueError(f"Unexpected palettes of type {kind:#x}. Check the GYWEE9 revision 0 disc")
    subprocess.run([program, "--disc"], input=stream, check=True)


if __name__ == "__main__":
    check(Path(sys.argv[1]), Path(sys.argv[2]))
