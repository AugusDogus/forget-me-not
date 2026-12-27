"""Small ELF32 reader for the big-endian PowerPC objects used by the build."""

from dataclasses import dataclass
from pathlib import Path
from struct import Struct

HEADER = Struct(">16sHHIIIIIHHHHHH")
SECTION = Struct(">10I")
SYMBOL = Struct(">IIIBBH")
RELA = Struct(">IIi")

SHT_PROGBITS = 1
SHT_SYMTAB = 2
SHT_STRTAB = 3
SHT_RELA = 4
SHT_NOBITS = 8
SHF_ALLOC = 2
SHF_EXECINSTR = 4
STB_LOCAL = 0
STB_GLOBAL = 1
STB_WEAK = 2
STT_OBJECT = 1
STT_FUNC = 2
STT_SECTION = 3


@dataclass(frozen=True)
class Symbol:
    name: str
    value: int
    size: int
    binding: int
    kind: int
    section: int


@dataclass(frozen=True)
class Relocation:
    offset: int
    kind: int
    symbol: int
    addend: int


@dataclass(frozen=True)
class Section:
    name: str
    kind: int
    flags: int
    align: int
    data: bytes


def read_string(table: bytes, offset: int) -> str:
    return table[offset:table.index(b"\0", offset)].decode("latin-1")


class ObjectFile:
    def __init__(self, path: Path):
        data = path.read_bytes()
        header = HEADER.unpack_from(data)
        if (header[0][:7] != b"\x7fELF\x01\x02\x01" or header[1:3] != (1, 20)
                or header[11] != SECTION.size):
            raise ValueError(f"{path} is not a big-endian PowerPC ELF32 object")
        self.header = header
        headers = [SECTION.unpack_from(data, header[6] + i * SECTION.size)
                   for i in range(header[12])]

        def contents(index: int) -> bytes:
            _, kind, _, _, offset, size, *_ = headers[index]
            if kind == SHT_NOBITS:
                return bytes(size)
            if offset + size > len(data):
                raise ValueError(f"Section {index} extends past the end of {path}")
            return data[offset:offset + size]

        names = contents(header[13])
        self.sections = [
            Section(read_string(names, h[0]), h[1], h[2], h[8], contents(i))
            for i, h in enumerate(headers)
        ]
        self.symbols: list[Symbol] = []
        self.relocations: dict[int, list[Relocation]] = {}
        for i, section in enumerate(self.sections):
            if section.kind == SHT_SYMTAB:
                strings = contents(headers[i][6])
                for name, value, size, info, _, idx in SYMBOL.iter_unpack(section.data):
                    self.symbols.append(Symbol(read_string(strings, name), value, size,
                                               info >> 4, info & 15, idx))
            elif section.kind == SHT_RELA:
                self.relocations[headers[i][7]] = [
                    Relocation(off, info & 255, info >> 8, addend)
                    for off, info, addend in RELA.iter_unpack(section.data)
                ]

    def members(self, index: int) -> list[Symbol]:
        return sorted((s for s in self.symbols if s.section == index and s.size
                       and s.kind in (STT_FUNC, STT_OBJECT)), key=lambda s: s.value)
