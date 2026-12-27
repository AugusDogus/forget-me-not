"""Visit Galen on the first morning of Chapter 2 and clean Nina's grave."""

import field
from new_game import check_frames
from pad import A, DOWN, DOWN_LEFT, IDLE, LEFT, START, UP, UP_LEFT, UP_RIGHT

ROUTE = (
    # Leave the farmhouse and finish the morning visit.
    *field.LEAVE, *((2, A), (18, IDLE)) * 30, (180, IDLE),
    # Walk through the farm gate, cross the bridge and wait for Galen.
    (36, DOWN), (10, IDLE), (66, LEFT), (10, IDLE), (42, DOWN_LEFT), (10, IDLE),
    (29, LEFT), (10, IDLE), (111, UP), (10, IDLE), (177, UP_LEFT), (10, IDLE),
    (65, UP), (10, IDLE), (104, UP_RIGHT), (10, IDLE), (111, UP), (1930, IDLE),
    # Talk until he asks for help, then choose the first response.
    *((2, A), (26, IDLE)) * 17, (4, UP), (10, IDLE),
    (2, A), (42, IDLE), (2, A), (42, IDLE), (2, A), (145, IDLE),
    # Start cleaning, pause and resume.
    *((2, A), (14, IDLE)) * 11, (2, START), (130, IDLE), (2, START), (12, IDLE),
    # Clean the grave, dismiss the result after Nina appears and walk away.
    *((2, A), (27, IDLE)) * 71, (100, IDLE), (6, DOWN), (10, IDLE),
)


def verify(trace: str) -> None:
    paused = dict(scene=7, tomb_state=1, tomb_score=3)
    result = dict(scene=7, tomb_score=50)
    check_frames(trace, {
        1649: dict(scene=4, chapter=1, event=325, status=1),
        2351: dict(scene=4, room=1, event=325, status=0),
        5266: dict(event=403, first=17, message=10, reply=16),
        5605: dict(first=17, message=10, reply=174),
        5736: dict(first=17, message=10, reply=175),
        6049: dict(scene=7, tomb_state=3, tomb_score=0),
        6141: paused,
        6272: dict(**paused, pressed=4096),
        6274: dict(scene=7, tomb_state=3, tomb_score=3),
        7709: dict(**result, tomb_state=8),
        7741: dict(**result, tomb_state=9),
        7923: dict(**result, tomb_state=5),
        8321: dict(**result, tomb_state=11),
        8384: dict(scene=4, room=1, status=0, ticks=34804240, z=213.776138),
        8460: dict(scene=4, room=1, status=0, ticks=34805140, z=213.137833),
    })
