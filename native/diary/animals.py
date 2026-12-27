"""Variable-length GYWEE9 animal records between map items and the livestock queue."""

from .stream import Cursor

# GetLivestockSlotType uses the kind, GetBirdSlotType uses the variant.
_LIVESTOCK = {2: (25, 26), 3: (24,), 4: range(24), 5: (27,)}
_BIRDS = {0: (0, 1, 2), 1: (3, 4)}


def _movement(c: Cursor, animal: int) -> None:
    # AnimalMovement::Serialize omits the live object pointer. Vectors and
    # speed are stored as unaligned 32-bit floats, including after the stall.
    c.fields("4I")
    mode, target = c.u32(), c.u32()
    c.skip(4)  # Turn weights
    minimum, maximum = c.u8(), c.u8()
    c.skip(1)  # Stall, including -1 for automatic selection and bird preset IDs.
    c.fields("7I")  # Position, direction, room
    arrived = c.u8()
    if arrived > 1:
        raise ValueError(f"Animal {animal} has invalid arrival flag {arrived}")
    if minimum > maximum:
        raise ValueError(f"Animal {animal} has reversed wander distances {minimum} and {maximum}")
    # AdvanceAnimalMovement indexes 23 arrival limits and 65 saved positions.
    # A stopped animal can retain an idle mode of 24 and an unused target.
    if not arrived and mode >= 23:
        raise ValueError(f"Animal {animal} has invalid active movement mode {mode}")
    if not arrived and mode in (18, 19) and target >= 65:
        raise ValueError(f"Animal {animal} has invalid follow target {target}")


def animals(c: Cursor) -> None:
    """Convert all 16 slots in SaveAnimalRecords order, including empty IDs."""
    c.expect(84157)
    for animal in range(49, 65):
        tag, slot = c.u32(), c.u32()
        if slot != animal:
            raise ValueError(f"Animal slot {animal} has ID {slot}")
        if tag == 6:
            continue
        bird = animal >= 57
        if tag not in (_BIRDS if bird else _LIVESTOCK):
            raise ValueError(f"Animal slot {animal} has invalid type {tag}")

        # SerializeAnimalRecord transfers dates as ticks without vtable words.
        kind, variant, record, sex = c.u32(), c.u32(), c.u32(), c.u32()
        if record != animal:
            raise ValueError(f"Animal slot {animal} contains record ID {record}")
        if sex > 1:
            raise ValueError(f"Animal {animal} has invalid sex {sex}")
        if bird:
            if kind != 29 or variant not in _BIRDS[tag]:
                raise ValueError(f"Bird {animal} has invalid kind {kind} or variant {variant}")
        elif kind not in _LIVESTOCK[tag]:
            raise ValueError(f"Livestock {animal} has kind {kind} incompatible with type {tag}")
        c.fields("2I")
        _movement(c, animal)

        # Each species transfers stats and timestamps as words. TransferFlag
        # passes individual bytes, including ages and other non-boolean values.
        if bird:  # SerializeBirdRecord
            parent = c.u32()
            if parent != 0xffffffff and parent >= 65:
                raise ValueError(f"Bird {animal} has invalid parent ID {parent}")
            c.fields("14I4B5I")
        elif tag in (2, 3):  # SerializeCompanionRecord
            c.fields("7I4B15I3B")
        elif tag == 4:  # SerializeCowRecord
            c.fields("16I2B9I9B")  # Care stats, ages, calving and pregnancy flags
            c.fields("IB2I5B2I")  # Remaining timers, interactions and breeding data
        else:  # SerializeHorseRecord
            c.fields("9I2B11I")
            talked, petted = c.u8(), c.u8()
            if talked > 1 or petted > 1:
                raise ValueError(f"Horse {animal} has invalid talk and pet flags ({talked}, {petted})")
        c.skip(40)  # Opaque reserved tail in every occupied record
