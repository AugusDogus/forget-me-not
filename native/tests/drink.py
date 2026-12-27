"""Meet Rock at the inn, pause the milk drinking contest and play through a win."""

import field
from new_game import check_frames
from pad import A, DOWN, IDLE, LEFT, START, UP

ROUTE = (
    # Rock visits the lobby after lunch on spring 2.
    *field.SLEEP_SIX_HOURS * 5, *field.LEAVE, *field.ENTER_INN,
    (8, LEFT), (5351, IDLE), (2, UP), (8, IDLE),
    # Introduce yourself, accept the challenge and start drinking.
    *((2, A), (34, IDLE)) * 26,
    (2, START), (20, IDLE), (2, START), (8, IDLE),
    # Press A ten times a second until the timer runs out.
    *((2, A), (1, IDLE)) * 560, (140, IDLE),
    # Dismiss the results and walk toward the inn door.
    *((2, A), (22, IDLE)) * 15, (180, IDLE), (5, DOWN), (16, IDLE),
)


def verify(trace: str) -> None:
    paused = dict(scene=9, drink_state=1, drink_player=4, drink_opponent=35)
    result = dict(scene=9, drink_player=348, drink_opponent=307)
    check_frames(trace, {
        9748: dict(scene=6, room=20, event=403, first=26, message=26, reply=38),
        9923: dict(first=26, message=26, reply=189),
        10059: dict(first=26, message=26, reply=190),
        10126: dict(scene=9, drink_state=8),
        10471: dict(scene=9, drink_state=3, drink_player=0, drink_opponent=1),
        10629: paused,
        10650: dict(**paused, pressed=4096),
        10660: dict(scene=9, drink_state=2, drink_player=4, pressed=256),
        10661: dict(scene=9, drink_state=2, drink_player=5),
        12300: dict(**result, drink_state=5, drink_won=0),
        12581: dict(**result, drink_state=6, drink_won=1),
        12756: dict(scene=6, room=20, event=394, message=26, reply=198),
        13019: dict(scene=6, room=20, status=0, z=-1.5852325),
        13040: dict(scene=6, room=20, events=0, status=0, z=-0.835232615),
    })
