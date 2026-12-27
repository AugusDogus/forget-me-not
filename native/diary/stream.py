"""Walk one packed WLP1 save slot and swap byte order without changing its size."""

import struct
from typing import Literal

ByteOrder = Literal["little", "big"]


class Cursor:
    def __init__(self, data: bytearray, source: ByteOrder, offset: int = 0):
        if source not in ("little", "big"):
            raise ValueError(f"Unknown diary byte order {source!r}")
        self.data = data
        self.source = source
        self.target: ByteOrder = "big" if source == "little" else "little"
        self.offset = 0
        self.skip(offset)

    def expect(self, offset: int) -> None:
        if self.offset != offset:
            raise ValueError(f"Diary layout ended at {self.offset:#x}, expected {offset:#x}")

    def skip(self, size: int) -> None:
        if size < 0 or self.offset + size > len(self.data):
            raise ValueError(f"Diary record at {self.offset:#x} needs {size} bytes, "
                             f"only {len(self.data) - self.offset} remain")
        self.offset += size

    def fields(self, layout: str) -> None:
        # Use integer fields for floats too, preserving their exact bit patterns.
        # Names, bit arrays and padding stay byte strings in either byte order.
        read, write = ("<", ">") if self.source == "little" else (">", "<")
        start = self.offset
        self.skip(struct.calcsize(read + layout))
        values = struct.unpack_from(read + layout, self.data, start)
        struct.pack_into(write + layout, self.data, start, *values)

    def _number(self, width: int) -> int:
        start = self.offset
        self.skip(width)
        value = int.from_bytes(self.data[start:self.offset], self.source)
        self.data[start:self.offset] = value.to_bytes(width, self.target)
        return value

    def u8(self) -> int:
        self.skip(1)
        return self.data[self.offset - 1]

    def u16(self) -> int:
        return self._number(2)

    def u32(self) -> int:
        return self._number(4)
