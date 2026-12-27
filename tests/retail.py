"""Cross-check the reconstructed formats against a verified local disc."""

import hashlib
import re
import struct
import subprocess
import sys
from pathlib import Path
from typing import BinaryIO

from tools.setup_disc import disc_files, read_at


def dol_function_names() -> dict[int, str]:
    """Resolve retail callback addresses even after their DTK labels change."""
    symbols = Path(__file__).resolve().parents[1] / "config/GYWEE9/symbols.txt"
    pattern = r"^(\S+) = \.text:0x([0-9A-F]+); // type:function\b"
    return {int(address, 16): name for name, address in
            re.findall(pattern, symbols.read_text(), re.MULTILINE)}


class Dol:
    def __init__(self, disc: BinaryIO):
        if read_at(disc, 0, 8) != b"GYWEE9\0\0":
            raise ValueError("Expected a GYWEE9 revision 0 GameCube ISO")
        self.disc = disc
        self.start, = struct.unpack(">I", read_at(disc, 0x420, 4))
        header = struct.unpack(">54I", read_at(disc, self.start, 216))
        self.sections = list(zip(header[:18], header[18:36], header[36:]))

    def read(self, address: int, size: int) -> bytes:
        for offset, base, length in self.sections:
            if base <= address and address + size <= base + length:
                start = offset + address - base
                return read_at(self.disc, self.start + start, size)
        raise ValueError(f"No DOL section contains 0x{address:X} through 0x{address + size:X}")


def read_dol_regions(image: Path, regions: dict[str, tuple[int, int]]) -> dict[str, bytes]:
    with image.open("rb") as disc:
        dol = Dol(disc)
        return {name: dol.read(address, size) for name, (address, size) in regions.items()}


def check_animation(data: bytes, textures: int) -> tuple[int, int, int, int]:
    def records(offset: int, count: int, size: int) -> range:
        end = offset + count * size
        assert end <= len(data)
        return range(offset, end, size)

    magic, roots, start = struct.unpack_from(">III", data)
    assert magic == 0xC1C7C3C6
    groups = frames = quads = 0
    for root in records(start, roots, 8):
        n, first = struct.unpack_from(">II", data, root)
        groups += n
        for group in records(first, n, 20):
            m, second, flags, _, duration, _ = struct.unpack_from(">IIHHII", data, group)
            assert duration > 0
            if flags & 0x8000:
                assert flags & 0xFFF < n
            frames += m
            for frame in records(second, m, 12):
                k, third = struct.unpack_from(">II", data, frame)
                quads += k
                for quad in records(third, k, 44):
                    texture, = struct.unpack_from(">I", data, quad)
                    assert texture < textures
    return roots, groups, frames, quads


def check_disc(image: Path, cooking: Path, events: Path) -> None:
    with image.open("rb") as disc:
        dol, start, length = struct.unpack(">III", read_at(disc, 0x420, 12))
        signatures = read_at(disc, dol + 0x2BAF00, 225 * 36)
        if hashlib.sha1(signatures).hexdigest() != "caafa8094de1fe239040d6c009cf1f931a50b4d9":
            raise ValueError("Unexpected event signatures, check your GYWEE9 revision 0 disc")
        subprocess.run([events, "--disc"], input=signatures, check=True)

        files = {
            name: (offset, size)
            for name, offset, size in disc_files(read_at(disc, start, length))
            if name.endswith((b".agc", b".tpl")) or name == b"cooking.bin"
        }

        recipes = read_at(disc, *files[b"cooking.bin"])
        # Only pass known, well-formed game data to the original unchecked reader.
        if hashlib.sha1(recipes).hexdigest() != "a7c092325566cb2d44cfd6b3ce458a864c291d55":
            raise ValueError("Unexpected cooking.bin, check your GYWEE9 revision 0 disc")
        subprocess.run([cooking, "--disc"], input=recipes, check=True)

        counts = []
        for name, (offset, size) in files.items():
            if name.endswith(b".agc"):
                palette, _ = files[name[:-4] + b".tpl"]
                magic, textures = struct.unpack(">II", read_at(disc, palette, 8))
                assert magic == 0x20AF30
                counts.append(check_animation(read_at(disc, offset, size), textures))
        assert len(counts) == 38
        assert tuple(map(sum, zip(*counts))) == (276, 1186, 1222, 1497)
    print("Verified 225 event signatures, 93 recipes and 38 animation files against the local disc")


if __name__ == "__main__":
    check_disc(Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3]))
