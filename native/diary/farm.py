"""Fixed GYWEE9 records from SaveGame::Transfer through the last map drop."""

from .stream import Cursor

_LAST_ITEM = 1324  # ItemId::LastItem


def _flags(c: Cursor, count: int) -> None:
    for _ in range(count):
        value = c.u8()
        if value > 1:
            raise ValueError(f"Invalid boolean flag {value} at {c.offset - 1:#x}")


def _marker(c: Cursor, expected: int, name: str) -> None:
    # The native reader ignores saved vtable words. Only write known GYWEE9
    # addresses to a console save, where these words become live pointers.
    value = c.u32()
    if c.source == "little" and value != expected:
        raise ValueError(f"Invalid {name} marker {value:#x} at {c.offset - 4:#x}, expected {expected:#x}")


def _barn(c: Cursor) -> None:
    c.fields("I")  # Feed amount
    for index in range(8):
        animal = c.u32()
        c.skip(4)  # Enabled and alignment
        mode, count = c.u32(), c.u8()
        if count > 2:
            # FeedBarn::Transfer accepts unset counts in old unused stalls.
            if animal != 0xffffffff and mode != 3:
                raise ValueError(f"Invalid feed count {count} in barn stall {index}")
            if c.source == "little":
                c.data[c.offset - 1] = 0
        c.fields("3s2I")  # Alignment and both feed slots
    c.fields("2I")  # Coop feed and incubator deadline
    _flags(c, 1)


def _crops(c: Cursor) -> None:
    for index in range(210):
        seed, stage = c.u16(), c.u8()
        if seed > _LAST_ITEM or (stage > 8 and stage != 0xff):
            raise ValueError(f"Invalid crop {index} seed {seed} or stage {stage}")
        # Water, fertilizer, growth, timers, and two packed flag arrays.
        c.fields("2B2H3I2H2B4s")
        for _ in range(32):
            c.fields("2BH")
            _marker(c, 0x80297CCC, "CropSlot")


def _map_records(c: Cursor, *, drops: bool) -> None:
    name, capacity = ("drop", 24) if drops else ("item", 300)
    count = c.u32()
    if count != capacity:
        raise ValueError(f"Invalid map {name} count {count} at {c.offset - 4:#x}, expected {capacity}")
    for index in range(count):
        item = c.u32()
        if item > _LAST_ITEM:
            raise ValueError(f"Invalid map {name} ID {item} at entry {index}, offset {c.offset - 4:#x}")
        if drops:
            c.fields("5I")  # Room, position, stamp
        else:
            c.fields("8I")  # Room, position, rotation, expiry ticks
            _marker(c, 0x802971D4, "GameTime")


def farm(c: Cursor) -> None:
    """Convert the fixed section following SaveSlot::Header in transfer order."""
    c.expect(44)
    c.fields("6HI")  # Counters and spouse
    _flags(c, 13)
    c.fields("7I5I")  # Timestamps, seed, link data and flags
    _flags(c, 2)
    c.fields("4I2H")
    c.fields("195I195I65I")  # Positions, directions, rooms

    # PlayerStatus saves three points/level pairs, tool gauges, and timestamps.
    c.fields("4IHBHBHB24I66H5I5B")
    _barn(c)
    c.fields("HB" * 572)  # Grass
    _crops(c)

    for _ in range(33):
        c.fields("2BI8B2H3I2B5H4I155s")  # Resident data, 154 flag bytes and options
    c.fields("2H2IH2s" * 6)  # Child stats include two alignment bytes per entry
    c.skip(5 + 2)  # Child fields and packed flags
    c.skip(3 * 3)  # Partner affection

    c.expect(71573)
    _map_records(c, drops=False)
    _map_records(c, drops=True)
    c.expect(84157)
