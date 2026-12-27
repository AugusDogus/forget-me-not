"""Take the hoe from the tool shed and till one plot."""

import sys
import tempfile
from pathlib import Path

import opening
from new_game import check_frames, replay
from pad import A, B, DOWN, IDLE, LEFT, RIGHT, UP, X, Y, runs

ROUTE = (
    # Leave the farmhouse and cycle through the outdoor controls.
    (14, IDLE), (26, LEFT), (12, IDLE), (12, DOWN), (9, IDLE), (2, A), (34, IDLE),
    (2, A), (44, IDLE), (2, A), (98, IDLE), (2, X), (69, IDLE), (2, B), (58, IDLE),
    (2, Y), (53, IDLE), (2, B), (98, IDLE), (2, A), (107, IDLE),
    # Enter the tool shed and face the rack.
    (51, DOWN), (10, IDLE), (12, RIGHT), (12, IDLE), (2, A), (160, IDLE),
    (8, UP), (9, IDLE), (8, LEFT), (9, IDLE), (2, A), (125, IDLE),
    # Select the hoe, confirm and close the rack.
    *((2, RIGHT), (8, IDLE)) * 6, (2, RIGHT), (12, IDLE),
    *((2, A), (40, IDLE)) * 3, (2, B), (120, IDLE),
    # Leave the shed, walk to the plot and swing.
    (8, RIGHT), (10, IDLE), (9, DOWN), (10, IDLE), (2, A), (175, IDLE),
    (45, LEFT), (8, IDLE), (57, UP), (10, IDLE), (2, A), (125, IDLE),
)


def tape() -> str:
    return opening.tape() + runs(ROUTE)


def verify(trace: str) -> None:
    hoe = 1246
    check_frames(trace, {
        14510: dict(scene=6, mode=12, room=12, item=0),
        14665: dict(scene=27, room=12),
        14880: dict(scene=27, item=hoe),
        15210: dict(scene=4, mode=1, room=1, item=hoe),
        15415: dict(pressed=256, item=hoe, hoe_uses=0, tilled=0),
        15416: dict(hoe_uses=1, tilled=0),
        15445: dict(hoe_uses=1, tilled=0),
        15446: dict(hoe_uses=1, tilled=1),
        15541: dict(scene=4, room=1, item=hoe, hoe_uses=1, tilled=1, ticks=206660),
    })


if __name__ == "__main__":
    if len(sys.argv) == 1:
        sys.stdout.write(tape())
    else:
        with tempfile.TemporaryDirectory() as work:
            path = Path(work) / "hoe.tape"
            path.write_text(tape())
            verify(replay(sys.argv[1], sys.argv[2], path))
