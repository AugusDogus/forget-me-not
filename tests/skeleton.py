"""Convert retail skeletons for host tests and pair them with local geometry."""

import hashlib
import struct
import subprocess
import sys
from bisect import bisect_right
from collections import defaultdict, deque
from pathlib import Path

from animation import MAGIC as ANM, native_clip
from skin import native_skin
from gpl import MAGIC as GPL, native_palette
from resources import resources
from tools.setup_disc import disc_files, read_at

MAGIC = 0x007B7960
DIGEST = "b08bb648b1b95cd804f85c45c7dde53997dc7684"


def native_skeleton(data: bytes, word: int) -> tuple[bytes, bytes]:
    version, field, count, field8, root, name, section, pad, size, attach = struct.unpack_from(">IHHIIIHHII", data)
    assert version == MAGIC and count and (field, field8, pad) == (0, 12, 0)
    header = struct.Struct("@IHHIPPHHIP" if word == 8 else "=IHHIIIHHII")
    bone = struct.Struct("@PPPPPHHBBH" if word == 8 else "=IIIIIHHBBH")
    start = 32 + 28 * count
    poses = header.size + bone.size * count
    shift = poses - start
    assert name == start + count * 52
    assert (not size and not attach) or (size == 4 and attach + size == len(data))

    def link(offset: int) -> int:
        if offset == 0:
            return 0
        assert 32 <= offset < start and (offset - 32) % 28 == 0
        return header.size + bone.size * ((offset - 32) // 28)

    image = bytearray(header.pack(version, field, count, field8, link(root), name + shift,
                                  section, pad, size, attach + shift if attach else 0))
    records = struct.iter_unpack(">IIIIIHHBBH", data[32:start])
    for index, (pose, prev, nxt, parent, child, obj, node, mode, priority, tail) in enumerate(records):
        assert pose == start + index * 52 and index == node
        image.extend(bone.pack(pose + shift, link(prev), link(nxt), link(parent), link(child),
                               obj, node, mode, priority, tail))
    for flags, *values in struct.iter_unpack(">B3x12f", data[start:name]):
        assert flags in (8, 12, 13)
        image.extend(struct.pack("=B3x12f", flags, *values))
    image.extend(data[name:])
    if attach:
        struct.pack_into("=HH", image, attach + shift, *struct.unpack_from(">HH", data, attach))
    palette = data[name:data.index(0, name)]
    assert palette.lower().endswith(b".gpl") and len(image) == len(data) + shift
    return palette.lower(), struct.pack("=I", len(image)) + image


def check(image: Path, program: Path) -> None:
    word = int(subprocess.check_output([program, "--pointer-size"]))
    if word not in (4, 8) or word > struct.calcsize("P"):
        raise ValueError(f"Unsupported pointer size {word}")
    with image.open("rb") as disc:
        files = list(resources(disc))
        palettes = {(base, name.lower()): (pos, length) for base, name, pos, length, kind in files if kind == GPL}
        skins = {(base, name.lower()): (pos, size) for base, name, pos, size, _ in files
                 if name.lower().endswith(b".skn")}
        fst, length = struct.unpack(">II", read_at(disc, 0x424, 8))
        roots = sorted((pos, name.lower().split(b".")[0]) for name, pos, size
                       in disc_files(read_at(disc, fst, length)) if size)
        starts = [pos for pos, _ in roots]

        def archive(pos: int) -> bytes:
            return roots[bisect_right(starts, pos) - 1][1]

        clips = defaultdict(deque)
        for _, _, pos, size, kind in files:
            if kind == ANM:
                clips[archive(pos)].append((pos, size))
        # The separate rare crop bank is indexed by effect. Species 20
        # uses above-ground variant 4. Species 59 and 60 use root variant 7.
        pulse, second, first = clips[b"farm-rare"]
        clips[b"tin2"].append(pulse)
        clips[b"tin24"].extend((first, second))
        skeletons = [(base, name, pos, read_at(disc, pos, size))
                     for base, name, pos, size, kind in files if kind == MAGIC]
        digest = hashlib.sha1(b"".join(data for _, _, _, data in skeletons)).hexdigest()
        if len(skeletons) != 380 or digest != DIGEST:
            raise ValueError("Unexpected skeleton data. Check the GYWEE9 revision 0 disc")
        stream = bytearray(struct.pack("=II", word, len(skeletons)))
        tested = set()
        for base, filename, pos, data in skeletons:
            name, skeleton = native_skeleton(data, word)
            stream.extend(skeleton)
            entry = palettes.get((base, name))
            # Anonymous map objects may reference a section of a shared palette.
            if entry is None:
                stream.extend(struct.pack("=I", 0))
            else:
                palette = native_palette(read_at(disc, *entry), word)
                size = struct.unpack_from("=I", palette)[0]
                stream.extend(palette[:4])
                stream.extend(palette[8:8 + size])
                entry = skins.get((base, name[:-4] + b".skn"))
                stream.extend(native_skin(read_at(disc, *entry), word) if entry else struct.pack("=I", 0))
            # Shared model variants reuse a named bank. Anonymous map and
            # accessory records are paired by their order within each bank.
            if filename == b"@":
                bank = archive(pos).replace(b"_subact", b"_subanm")
                selected = [clips[bank].popleft()]
            else:
                selected = clips[filename.lower()[:-4]]
            stream.extend(struct.pack("=I", len(selected)))
            for start, size in selected:
                tested.add(start)
                clip = native_clip(read_at(disc, start, size), word)
                length, = struct.unpack_from("=I", clip)
                stream.extend(clip[:4 + length])
        assert len(tested) == 1432
    subprocess.run([program, "--skeletons"], input=stream, check=True)


if __name__ == "__main__":
    check(Path(sys.argv[1]), Path(sys.argv[2]))
