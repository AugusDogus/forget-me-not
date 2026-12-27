"""Milk the starter cow, collect both bottles, talk twice and fill the trough."""

import sys
import tempfile
from pathlib import Path

import opening
from new_game import check_frames, replay
from pad import A, B, DOWN, IDLE, LEFT, RIGHT, UP, runs

# Each run holds a controller input for the given number of frames.
LEAVE = (
    # Leave the farmhouse.
    (14, IDLE), (26, LEFT), (12, IDLE), (12, DOWN), (9, IDLE), (2, A), (165, IDLE),
)
MILK = (
    # Walk south to the west barn door.
    (78, DOWN), (10, IDLE), (12, RIGHT), (12, IDLE), (2, A), (160, IDLE),
    # Approach the cow from the side to avoid targeting the feed trough.
    (76, DOWN), (10, IDLE), (14, LEFT), (10, IDLE), (5, DOWN), (12, IDLE), (2, A), (240, IDLE),
)

# The test continues past the interactive recording, which ends holding the first bottle.
COLLECT = (
    # Stow the first bottle, turn toward the second on the floor and pick it up.
    (2, B), (55, IDLE), (1, UP), (10, IDLE), (2, A), (90, IDLE),
    (2, B), (55, IDLE),
)
APPROACH = (
    # Approach the cow from behind.
    (9, LEFT), (10, IDLE), (8, DOWN), (10, IDLE), (3, RIGHT), (10, IDLE),
)
TALK = ((2, A), (85, IDLE), (2, A), (80, IDLE))
FEED = (
    # Take fodder from the dispenser on the west wall.
    (60, UP), (10, IDLE), (19, LEFT), (10, IDLE), (2, A), (90, IDLE),
    # Return down the aisle and put it in the starter cow's trough.
    (37, RIGHT), (10, IDLE), (60, DOWN), (10, IDLE), (3, LEFT), (10, IDLE), (2, A), (160, IDLE),
)


def tape(*, care: bool = False) -> str:
    route = LEAVE + MILK
    if care:
        route += COLLECT + APPROACH + TALK * 2 + FEED
    return opening.tape() + runs(route)


def verify(trace: str) -> None:
    check_frames(trace, {
        # The outdoor sound timer draws twice before the barn fade ends.
        13810: dict(rng=559423290),
        13837: dict(scene=4, mode=1, room=1, x=168, z=121),
        14110: dict(rng=195427602),
        14119: dict(scene=6, mode=7, room=7),
        14342: dict(room=7, pressed=256, item=0),
        14499: dict(room=7, item=0),
        14500: dict(room=7, item=8),
        14583: dict(scene=6, mode=7, room=7, item=8, milk=0, cow_affection=1000, rng=126321938),
        14584: dict(pressed=512, item=8, milk=0),
        14611: dict(item=0, milk=1),
        14652: dict(pressed=256, item=0, milk=1),
        14653: dict(item=8, milk=1),
        14771: dict(item=0, milk=2),
        14851: dict(pressed=256, cow_affection=1000),
        14938: dict(pressed=256, ticks=204520, cow_affection=1000),
        14942: dict(ticks=204540, cow_affection=1010),
        # Talking again immediately pauses the clock but grants no second bonus.
        15024: dict(ticks=206140, events=2048),
        15107: dict(pressed=256, ticks=206140),
        15188: dict(room=7, ticks=207700, item=0, milk=2, cow_affection=1010),
        15288: dict(pressed=256, item=0, stall_feed=0),
        15289: dict(item=3, stall_feed=0),
        15510: dict(pressed=256, item=3, stall_feed=0),
        15530: dict(item=0, stall_feed=3),
        15671: dict(scene=6, mode=7, room=7, item=0, milk=2, cow_affection=1010, stall_feed=3),
    })


if __name__ == "__main__":
    if len(sys.argv) == 1:
        sys.stdout.write(tape())
    else:
        with tempfile.TemporaryDirectory() as work:
            path = Path(work) / "barn.tape"
            path.write_text(tape(care=True))
            verify(replay(sys.argv[1], sys.argv[2], path))
