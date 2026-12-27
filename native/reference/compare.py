"""Compare a native --trace log with a Dolphin capture in game-frame order."""

import argparse
import math
import struct
from itertools import zip_longest
from pathlib import Path
from typing import Iterator

BASE = ("frame", "scene", "mode", "next", "events", "elapsed_ms", "buttons",
        "pressed", "released", "repeat", "interval")
SCRIPT = ("event", "trigger", "first", "second", "state", "pc", "status",
          "message", "reply", "ticks", "room", "x", "y", "z")
OPTIONAL = ("item", "rng", "can", "tilled", "wet", "planted", "wet_crops", "water",
            "bin_milk", "money", "order_item", "order_qty", "order_animal", "reserved_stall")


def frames(path: Path) -> Iterator[dict[str, str]]:
    with path.open() as stream:
        index = 0
        for line in stream:
            if not line.startswith("frame="):
                continue
            index += 1
            fields = dict(item.split("=") for item in line.split())
            if fields["frame"] != str(index):
                raise ValueError(f"{path} expected frame {index}, got {fields['frame']}")
            yield fields


def coordinate(value: str) -> float:
    # Native uses nine significant digits, Dolphin prints the expanded float.
    number, = struct.unpack("f", struct.pack("f", float(value)))
    if not math.isfinite(number):
        raise ValueError(f"Non-finite player coordinate {value}")
    return number


def compare(reference: Path, native: Path, *, expected_frames: int | None = None) -> str:
    count = drift = max_drift = 0
    for expected, actual in zip_longest(frames(reference), frames(native)):
        if expected is None or actual is None:
            shorter = reference if expected is None else native
            raise ValueError(f"{shorter} ended after {count} matching frames, the other trace continues")
        count += 1
        fields = BASE + SCRIPT if "event" in expected else BASE
        # Keep older captures usable while requiring every recorded field.
        fields += tuple(name for name in OPTIONAL if name in expected)
        for name in (*fields, "vi"):
            if name not in expected or name not in actual:
                path = native if name in expected else reference
                raise ValueError(f"Frame {count} missing {name} in {path}")
            parse = coordinate if name in ("x", "y", "z") else int
            if name != "vi" and parse(expected[name]) != parse(actual[name]):
                raise ValueError(f"Frame {count} differs on {name}. Dolphin {expected[name]}, native {actual[name]}")
        drift = int(actual["vi"]) - int(expected["vi"])
        max_drift = max(max_drift, abs(drift))
    if not count:
        raise ValueError("Both traces are empty. Use --trace and redirect stdout to the native log.")
    if expected_frames is not None and count != expected_frames:
        raise ValueError(f"Both traces span {count} frames. Expected {expected_frames} for this route.")
    return f"Matched {count} game frames. Native VI difference {drift:+d} at end, maximum absolute difference {max_drift}."


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("native", type=Path)
    args = parser.parse_args()
    try:
        print(compare(args.reference, args.native))
    except (OSError, ValueError, OverflowError) as error:
        parser.exit(1, f"{error}\n")
