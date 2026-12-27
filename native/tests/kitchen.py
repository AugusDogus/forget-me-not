"""Collect a wild herb and milk, cancel a recipe, then confirm the same ingredients."""

import barn
import field
from new_game import check_frames
from pad import A, B, DOWN, IDLE, LEFT, RIGHT, START, UP, UP_LEFT

GATHER = (
    # Pick the herb by the farmhouse and stow it.
    (28, RIGHT), (10, IDLE), (65, UP), (10, IDLE), (2, A), (85, IDLE), (2, B), (55, IDLE),
    # Reenter the house to start the barn trip from the front door.
    (53, DOWN), (10, IDLE), (27, LEFT), (10, IDLE), (12, UP), (10, IDLE), (2, A), (170, IDLE),
    (5, DOWN), (12, IDLE), (2, A), (165, IDLE), *barn.MILK, *barn.COLLECT,
    # Leave the barn and walk to the stove.
    (77, UP), (10, IDLE), (14, RIGHT), (10, IDLE), (12, UP), (10, IDLE), (2, A), (176, IDLE),
    (40, LEFT), (48, UP_LEFT), (12, IDLE), (2, A), (170, IDLE),
    (30, UP), (10, IDLE), (31, RIGHT), (10, IDLE), (7, UP), (11, IDLE),
)
SELECT = (
    # Read both prompts, choose Salad, select the herb and one bottle, then press Start.
    (2, A), (160, IDLE), (2, A), (50, IDLE), (2, A), (75, IDLE), (2, A), (50, IDLE),
    (2, A), (65, IDLE), (2, RIGHT), (12, IDLE), (2, A), (68, IDLE), (2, START), (90, IDLE),
)
CANCEL = ((2, DOWN), (12, IDLE), (2, A), (90, IDLE), (2, UP), (12, IDLE), (2, A), (180, IDLE))
ROUTE = field.LEAVE + GATHER + SELECT + CANCEL + SELECT + ((2, A), (240, IDLE))


def verify(trace: str) -> None:
    check_frames(trace, {
        1822: dict(room=1, item=1075, herbs=0),
        1935: dict(item=0, herbs=1),
        3273: dict(room=7, item=0, herbs=1, milk=2),
        4018: dict(scene=37, room=3, cooking_xp=0),
        4329: dict(herbs=0, milk=2),
        4410: dict(herbs=0, milk=1),
        4714: dict(scene=37, herbs=1, milk=2, cooking_xp=0),
        4717: dict(scene=6, item=0),
        4906: dict(scene=37, herbs=1, milk=2),
        5298: dict(herbs=0, milk=1),
        5482: dict(scene=37, cooking_xp=6),
        # The herb and milk are an invalid recipe. The game returns the failed dish.
        5517: dict(scene=6, item=1151),
        5700: dict(scene=6, room=3, item=1151, herbs=0, milk=1, cooking_xp=6, ticks=227620),
    })
