"""Load the first morning, take one tomato seed and plant it on a watered plot."""

import sys
from pathlib import Path

from new_game import check_frames
from pad import A, B, C_RIGHT, DOWN, IDLE, LEFT, RIGHT, UP, UP_LEFT, UP_RIGHT, X, Y, runs

SLEEP_SIX_HOURS = (
    (2, A), (5, IDLE), (2, A), (5, IDLE), (3, DOWN), (6, IDLE), (2, A), (370, IDLE),
)
LEAVE = (
    (11, DOWN), (10, IDLE), (6, LEFT), (10, IDLE), (25, DOWN), (12, IDLE), (2, A), (165, IDLE),
)
ENTER_INN = (
    (164, DOWN), (10, IDLE), (69, LEFT), (8, IDLE), (76, UP), (8, IDLE),
    (73, UP_RIGHT), (8, IDLE), (52, UP_LEFT), (10, IDLE), (2, A), (160, IDLE),
)
GATHER_HERB = (
    # Pick the mugwort by the farmhouse and stow it.
    (28, RIGHT), (10, IDLE), (65, UP), (10, IDLE), (2, A), (85, IDLE), (2, B), (55, IDLE),
    # Reenter the house to resume the walk from the front door.
    (53, DOWN), (10, IDLE), (27, LEFT), (10, IDLE), (12, UP), (10, IDLE), (2, A), (170, IDLE),
    (5, DOWN), (12, IDLE), (2, A), (165, IDLE),
)
TAKE_TOOL = ((2, A), (40, IDLE)) * 3 + ((2, B), (120, IDLE))
SELECT_SEEDS = (
    # Open the shelf, read the seed description and choose the rucksack.
    (21, UP), (10, IDLE), (8, RIGHT), (10, IDLE), (2, A), (125, IDLE),
    *((2, DOWN), (10, IDLE)) * 2, (2, Y), (80, IDLE), (2, B), (60, IDLE),
    (2, A), (30, IDLE), (2, A), (30, IDLE),
)
TAKE_SEEDS_AND_TOOLS = (
    (2, A), (60, IDLE), (2, B), (120, IDLE),
    # Take the hoe, put it away and return to the rack for the starter can.
    (15, LEFT), (10, IDLE), (13, DOWN), (10, IDLE), (3, LEFT), (10, IDLE), (2, A), (125, IDLE),
    *((2, RIGHT), (8, IDLE)) * 6, (2, RIGHT), (12, IDLE), *TAKE_TOOL,
    (2, B), (65, IDLE), (2, A), (125, IDLE), (2, RIGHT), (12, IDLE), *TAKE_TOOL,
    # Leave the shed and refill the can.
    (8, RIGHT), (10, IDLE), (9, DOWN), (10, IDLE), (2, A), (175, IDLE),
    (29, LEFT), (8, IDLE), (126, UP), (10, IDLE), (2, A), (90, IDLE),
)
TO_PLOT = ((57, DOWN), (8, IDLE), (33, LEFT), (8, IDLE), (16, UP), (10, IDLE))
ROUTE = (
    # Enter the shed and reduce the seed transfer quantity from two to one.
    (51, DOWN), (10, IDLE), (12, RIGHT), (12, IDLE), (2, A), (160, IDLE),
    *SELECT_SEEDS, (2, DOWN), (10, IDLE), *TAKE_SEEDS_AND_TOOLS,
    *TO_PLOT, (2, A), (95, IDLE),
    # Select the hoe by slot, then the seed by category on the shortcut menu.
    (2, B), (65, IDLE), (2, X), (44, IDLE), *((2, RIGHT), (14, IDLE)) * 2,
    (2, A), (80, IDLE), (2, A), (125, IDLE),
    (2, B), (65, IDLE), (2, X), (44, IDLE), (2, C_RIGHT), (14, IDLE), (2, C_RIGHT), (18, IDLE),
    (2, A), (80, IDLE), (2, A), (145, IDLE),
)
RETURN_HOME = (
    (26, DOWN), (10, IDLE), (32, LEFT), (10, IDLE), (12, UP), (10, IDLE), (2, A), (175, IDLE),
)
RETURN_TO_DIARY = (
    *RETURN_HOME,
    (30, UP), (10, IDLE), (5, RIGHT), (10, IDLE), (7, UP), (10, IDLE),
)


def tape() -> str:
    return Path(__file__).with_name("continue.tape").read_text() + runs(LEAVE + ROUTE)


def verify(trace: str) -> None:
    check_frames(trace, {
        2155: dict(scene=26, room=12, pressed=2048, seeds=0, shelf_seeds=2),
        2375: dict(scene=26, pressed=256, seeds=0, shelf_seeds=2),
        2376: dict(scene=26, seeds=1, shelf_seeds=1),
        2458: dict(scene=6, room=12, item=0),
        2868: dict(scene=27, item=1246),
        3324: dict(scene=27, item=1260, can=0),
        3912: dict(room=1, pressed=256, item=1260, can=0, can_uses=0),
        3913: dict(can=35, can_uses=1, wet=0),
        4136: dict(pressed=256, item=1260, can=35, can_uses=1),
        4137: dict(can=34, can_uses=2, wet=0),
        # The charge is spent at the start of the animation. The soil changes at the end.
        4196: dict(wet=0, water=0),
        4197: dict(wet=1, water=9000),
        4232: dict(scene=4, room=1, item=1260, can=34, can_uses=2, wet=1, water=8985),
        4461: dict(item=1246, hoe_uses=1, tilled=0),
        4491: dict(tilled=1, wet=1, planted=0),
        4737: dict(item=283, seeds=0, shelf_seeds=1),
        4818: dict(pressed=256, tilled=1, planted=0),
        4819: dict(tilled=1, planted=1, wet_crops=1),
        4849: dict(item=0, tilled=0, planted=1),
        4964: dict(scene=4, room=1, item=0, seeds=0, shelf_seeds=1, wet_crops=1, water=8712),
        5141: dict(scene=6, room=3, planted=1),
        5410: dict(scene=31, room=3, ticks=224620, water=8568),
        6068: dict(scene=6, room=3, ticks=224620, water=8568),
        6167: dict(scene=6, ticks=225980, wet_crops=1),
    })


def verify_reload(trace: str) -> None:
    saved = dict(scene=6, room=3, can=34, can_uses=2, hoe_uses=1, seeds=0, shelf_seeds=1,
                 planted=1, wet_crops=1, x=-1.14116359, z=-6.69999981)
    check_frames(trace, {
        1385: dict(**saved, ticks=224620, water=8568),
        1466: dict(**saved, ticks=225620, water=8532),
    })


if __name__ == "__main__":
    sys.stdout.write(tape())
