"""Controller input runs for the gameplay tests."""

from collections.abc import Iterable

IDLE = "0x0 0 0 0 0"
UP = "0x0 0 1 0 0"
DOWN = "0x0 0 -1 0 0"
LEFT = "0x0 -1 0 0 0"
RIGHT = "0x0 1 0 0 0"
UP_LEFT = "0x0 -1 1 0 0"
UP_RIGHT = "0x0 1 1 0 0"
DOWN_LEFT = "0x0 -1 -1 0 0"
C_LEFT = "0x0 0 0 -1 0"
C_RIGHT = "0x0 0 0 1 0"
A = "0x100 0 0 0 0"
B = "0x200 0 0 0 0"
X = "0x400 0 0 0 0"
Y = "0x800 0 0 0 0"
Z = "0x10 0 0 0 0"
R = "0x20 0 0 0 0"
START = "0x1000 0 0 0 0"


def runs(route: Iterable[tuple[int, str]]) -> str:
    # A full R press also engages its analog trigger, as in the keyboard mapping.
    return "".join(f"{frames} {pad} 0 {int(pad == R)}\n" for frames, pad in route)
