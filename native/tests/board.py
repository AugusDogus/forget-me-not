"""Visit Patrick, claim an edge, wait for his reply and return after timeout."""

import field
from new_game import check_frames
from pad import A, DOWN, IDLE, LEFT, RIGHT, START, UP, UP_LEFT, UP_RIGHT

PAD_RIGHT = "0x2 0 0 0 0"

ROUTE = (
    # Pass the inn and follow the path to the twins' house.
    *field.LEAVE,
    (164, DOWN), (10, IDLE), (69, LEFT), (8, IDLE), (76, UP), (8, IDLE),
    (73, UP_RIGHT), (8, IDLE), (115, UP), (10, IDLE), (14, RIGHT), (10, IDLE),
    (235, UP), (10, IDLE), (65, UP_LEFT), (10, IDLE), (65, UP), (10, IDLE),
    (77, UP_LEFT), (10, IDLE), (66, UP), (10, IDLE), (33, UP_RIGHT),
    # Wait for the twins to wake up, enter and talk to Patrick twice.
    (490, IDLE), (2, A), (216, IDLE), (5, UP_RIGHT), (10, IDLE),
    *((2, A), (40, IDLE)) * 6, (2, A), (50, IDLE),
    # Accept his invitation and skip the tutorial.
    (4, UP), (10, IDLE), (2, A), (85, IDLE), (2, A), (182, IDLE),
    (4, DOWN), (5, IDLE), *((3, A), (25, IDLE)) * 3, (3, A), (110, IDLE),
    # Move right, pause, resume and claim the highlighted edge.
    (7, PAD_RIGHT), (2, START), (15, IDLE), (2, START), (6, IDLE), (2, A),
    # Let the clock expire, dismiss Patrick's response and walk toward the door.
    (1980, IDLE), *((2, A), (22, IDLE)) * 11, (147, IDLE), (5, DOWN), (10, IDLE),
)


def verify(trace: str) -> None:
    check_frames(trace, {
        3602: dict(scene=6, room=14, event=403, first=23, message=25, reply=20),
        3812: dict(first=23, message=25, reply=145),
        3912: dict(first=23, message=25, reply=146),
        4030: dict(scene=8, board_state=3, board_turns=0),
        4390: dict(scene=8, board_state=1, board_turns=0),
        4414: dict(scene=8, board_state=9, board_turns=0, pressed=256),
        4415: dict(scene=8, board_state=10, board_turns=1),
        4478: dict(scene=8, board_state=9, board_turns=2),
        6137: dict(scene=8, board_state=11, board_turns=2),
        6407: dict(scene=6, room=14, event=396, message=25, reply=153),
        6806: dict(scene=6, room=14, status=0, z=-1.73299289),
        6821: dict(scene=6, room=14, events=0, status=0, z=-0.982993007),
    })
