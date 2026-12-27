"""GYWEE9 card directory entries and the three levels of WLP1 checksums."""

from __future__ import annotations

import struct
from binascii import crc32

from .animals import animals
from .farm import farm
from .ledger import ledger
from .stream import ByteOrder, Cursor

GAME = b"GYWEE9"
NAME = b"bokujyoA.dat"
MAGIC = b"AWLCARD\x01"
BLOCK = 0x2000
FILE_SIZE = 47 * BLOCK
SLOT_SIZE = 20 * BLOCK
GCI = struct.Struct(">6sBB32sIIHHBBHHHI")
ENTRY = struct.Struct("<32sIIIIHHHBB")  # native/sdk/card_image.h
DATA = len(MAGIC) + 127 * ENTRY.size
CARD_SIZE = DATA + 59 * BLOCK
GCI_SIZE = GCI.size + FILE_SIZE
_REVERSE = bytes(int(f"{b:08b}"[::-1], 2) for b in range(256))


def checksum(data: bytes | bytearray) -> int:
    # ComputeSaveCrc32 in src/wlp1/SaveFile.cpp uses the same polynomial
    # and complements as crc32, but consumes each byte most significant bit first.
    reflected = crc32(data.translate(_REVERSE))
    return int.from_bytes(reflected.to_bytes(4, "big").translate(_REVERSE), "little")


def _verify(data: bytearray, order: ByteOrder, label: str) -> None:
    if int.from_bytes(data[:4], order) != checksum(data[4:]):
        raise ValueError(f"{label} checksum failed. Use a complete, undamaged copy of the save.")


def _seal(data: bytearray, order: ByteOrder) -> None:
    data[:4] = checksum(data[4:]).to_bytes(4, order)


def _convert(payload: bytes, source: ByteOrder) -> bytearray:
    data = bytearray(payload)
    _verify(data, source, "Save file")
    # Block zero contains the original artwork. Block one begins with a
    # 24-byte header. Only occupied slots have valid record streams.
    header = data[BLOCK:BLOCK + 24]
    _verify(header, source, "File header")
    c = Cursor(header, source, 4)
    used = c.u32()
    if used & ~3:
        raise ValueError(f"Invalid diary slot mask {used:#x}")
    c.fields("3I2BH")
    _seal(header, c.target)
    data[BLOCK:BLOCK + 24] = header
    for index in range(2):
        if not used & (1 << index):
            continue
        start = 2 * BLOCK + index * SLOT_SIZE
        slot = data[start:start + SLOT_SIZE]
        _verify(slot, source, f"Diary {index + 1}")
        stream = Cursor(slot, source, 4)
        stream.fields("I32sI")  # Sequence, two 15-byte names, padding and clock
        try:
            farm(stream)
            animals(stream)
            ledger(stream)
        except ValueError as error:
            raise ValueError(f"Diary {index + 1} at {stream.offset:#x}: {error}") from error
        _seal(slot, c.target)
        data[start:start + SLOT_SIZE] = slot
    _seal(data, c.target)
    return data


def _check_entry(name: bytes, banner: int, icon: int, formats: int, speeds: int, comment: int) -> None:
    if name.split(b"\0", 1)[0] != NAME:
        raise ValueError("The file is not the GYWEE9 diary bokujyoA.dat")
    # SetCardIcons in src/wlp1/methods/Logic00041F3C.cpp.
    if (banner & 7, icon, formats, speeds, comment) != (5, 0x44, 0x15, 0x2a, 4):
        raise ValueError("Unexpected GYWEE9 memory card artwork layout")


def import_gci(gci: bytes) -> bytes:
    """Build a new single-game image, never modifying an existing card."""
    if len(gci) != GCI_SIZE:
        raise ValueError(f"Expected a {GCI_SIZE}-byte GCI, got {len(gci)} bytes")
    (game, _, banner, name, time, icon, formats, speeds, flags, _, _, blocks, _,
     comment) = GCI.unpack_from(gci)
    if game != GAME or blocks * BLOCK != FILE_SIZE:
        raise ValueError("Choose a 47-block Harvest Moon: A Wonderful Life US (GYWEE9) GCI")
    _check_entry(name, banner, icon, formats, speeds, comment)
    save = _convert(gci[GCI.size:], "big")
    first = ENTRY.pack(NAME, FILE_SIZE, time, icon, comment, formats, speeds, 5, banner, flags)
    empty = ENTRY.pack(b"", 0, 0, 0xffffffff, 0xffffffff, 0, 0, 0, 0, 4)
    return MAGIC + first + empty * 126 + save + bytes(CARD_SIZE - DATA - FILE_SIZE)


def export_gci(card: bytes) -> bytes:
    """Extract the port's game file as a standalone GameCube directory entry."""
    if len(card) != CARD_SIZE or not card.startswith(MAGIC):
        raise ValueError("Choose a complete native GYWEE9.awlcard file")
    (name, size, time, icon, comment, formats, speeds, block, banner,
     flags) = ENTRY.unpack_from(card, len(MAGIC))
    if size != FILE_SIZE or block != 5:
        raise ValueError("The native card does not contain a 47-block diary at block 5")
    _check_entry(name, banner, icon, formats, speeds, comment)
    save = _convert(card[DATA:DATA + size], "little")
    entry = GCI.pack(GAME, 0xff, banner, NAME, time, icon, formats, speeds, flags,
                     0, block, size // BLOCK, 0xffff, comment)
    return entry + save
