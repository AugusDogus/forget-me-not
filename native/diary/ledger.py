"""Fixed-size GYWEE9 slot data from the livestock queue through the dig total."""

from .stream import Cursor

# OrderList::Data includes padding after both the sale name and purchase byte.
_ORDER = "16sH22s5H"
_STOCK = 662  # 529 ten-bit quantities packed least-significant bit first
_GAME_TIME = 0x802971D4  # __vt__8GameTime in GYWEE9


def _queue(c: Cursor) -> None:
    c.fields("8I")  # Return rooms
    # LivestockQueue::Transfer stores six entrance IDs in the arrival bytes.
    for i in range(14):
        animal = c.u32() if i < 8 else c.u8()
        empty = 0xffffffff if i < 8 else 0xff
        if animal != empty and not 49 <= animal <= 56:
            raise ValueError(f"Invalid livestock queue ID {animal} at entry {i}")
    c.fields("2BI")  # Remaining arrival flags and timer


def _item(c: Cursor, *, wide: bool = False) -> None:
    offset = c.offset
    item = c.u32() if wide else c.u16()
    if item > 1324:  # ItemId::LastItem
        raise ValueError(f"Invalid item ID {item} at {offset:#x}")


def _item_slots(c: Cursor, count: int) -> None:
    for _ in range(count):
        _item(c)
        c.skip(2)  # Signed quantity and ItemSlot::field03


def _statement(c: Cursor) -> None:
    c.skip(_STOCK)
    c.fields(_ORDER + "4I")  # Orders, ticks, income, expenses, total


def _motion(c: Cursor, *, dog: bool) -> None:
    # TransferDogMotionRecord and PetSave::Serialize both repeat a 0x34-byte
    # span starting at the collider, then write the hidden flag and counters again.
    c.fields("15I2B4I")
    collider = c.u32()
    if c.source == "little" and collider:
        raise ValueError(f"Unexpected native collider at {c.offset - 4:#x}")
    # Each actor attaches its own collider at runtime. Never export an address.
    c.data[c.offset - 4:c.offset] = bytes(4)
    # Retail's hidden byte and padding occupy the same bytes as the native
    # little-endian hidden word. Swapping it would move the flag into padding.
    c.fields("4I4s7I")
    c.fields("B7I2BI")  # Hidden, counters, two flags and GameTime ticks
    marker = c.u32()
    if marker != (_GAME_TIME if dog or c.source == "big" else 0):
        raise ValueError(f"Invalid GameTime marker {marker:#x} at {c.offset - 4:#x}")
    if not dog:
        # Only PetSave writes a zero placeholder instead of the retail vtable.
        value = _GAME_TIME if c.target == "big" else 0
        c.data[c.offset - 4:c.offset] = value.to_bytes(4, c.target)
    c.skip(1)  # Variant
    if dog:
        c.fields("2IB")  # Delay, interval, choice


def ledger(c: Cursor) -> None:
    """Convert the final sections in TransferGameSaveSections order."""
    start = c.offset
    _queue(c)
    c.skip(64)  # Signed regrowth timers
    c.skip(16 + 128 + 64 + 8 + 4)  # EventFlags bit masks
    c.fields("128I")  # Event counters
    c.fields("7IB3I2s")  # Schedule choices, timestamps, previous event and mask
    c.skip(58 * 15)  # SavedNames
    c.fields("3I")  # Money records

    _item_slots(c, 350)
    # Rucksack pages 0, 1, 3, 4, 5, 2, 6, 8 contain signed slot indices.
    for _ in range(350 + 350 + 225 + 50 + 75 + 350 + 125 + 350):
        slot = c.u16()
        if slot != 0xffff and slot >= 350:
            raise ValueError(f"Invalid rucksack slot {slot} at {c.offset - 2:#x}")
    _item_slots(c, 330 + 330 + 1080)  # Refrigerator, food stock, shelf
    for _ in range(12):
        _item(c)
        c.fields("2H")  # Seed maker time remaining and quantity
    c.skip(22)  # Tool rack

    for _ in range(10):
        _statement(c)
    c.skip(40 * _STOCK)  # Seasonal stock, including the six unused bits per season
    for _ in range(400):
        c.fields(_ORDER)
    c.fields("120I")  # Forty season balances
    _item_slots(c, 50 + 510)  # Products and crops
    for _ in range(3):
        _item(c, wide=True)
        c.fields("H2s")  # OrderSelection quantity and alignment
    c.fields(_ORDER)
    _statement(c)
    _statement(c)  # Active statement
    _item_slots(c, 50)  # Dig finds
    c.skip(3 + 4)  # Supplies and collection flags
    _item_slots(c, 4)
    for _ in range(40):
        _item(c, wide=True)  # ProductQueue
    head, tail = c.u8(), c.u8()
    if head >= 40 or tail >= 40:
        raise ValueError(f"Invalid product queue head {head} or tail {tail}")

    c.fields("IHB")  # Upgrade order
    c.fields("16s2I32s3IH2s5I")  # AnimalOrders::Data includes name and kind padding
    c.fields("7I8B")  # Order schedule
    c.skip(21)  # Pending order
    c.fields("11s5IB")  # CropLedger species mask, amounts, timer, active
    c.fields("128H23s")  # Report counts, fields and results
    c.skip(10)  # Dishes
    _motion(c, dog=True)
    _motion(c, dog=False)
    c.skip(3)  # Calendar
    record, enabled = c.u32(), c.u8()
    if (record != 0xffffffff and record >= 12) or enabled > 1:
        raise ValueError(f"Invalid record player selection {record} or enabled flag {enabled}")
    c.fields("6I2B2I")  # Weather
    for name, limit in (("speed", 4), ("direction", 8)):
        current, target = c.u32(), c.u32()
        if current >= limit or target >= limit:
            raise ValueError(f"Invalid wind {name} indices {current} and {target}")
        c.fields("3I" if name == "speed" else "4I")
    c.fields("H")  # TransferSavedReportTotal
    c.expect(start + 73310)
