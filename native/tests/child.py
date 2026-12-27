"""Pick up the child on the first morning of Chapter 2 and put them down."""

from new_game import check_frames
from pad import A, DOWN, IDLE, RIGHT, Y

DOWN_RIGHT = "0x0 1 -1 0 0"

ROUTE = (
    # Wait for the wake-up event and advance the conversation.
    (1700, IDLE), *((2, A), (15, IDLE)) * 45, (20, IDLE),
    # Face the child, lift with Y, cross the room and put the child down.
    (3, DOWN_RIGHT), (2, IDLE), (2, Y), (85, IDLE),
    (11, DOWN), (5, IDLE), (10, RIGHT), (14, IDLE), (2, Y), (160, IDLE),
)


def verify(trace: str) -> None:
    held = dict(child_task=8, child_room=3, carried=2)
    check_frames(trace, {
        3014: dict(scene=6, chapter=1, room=3, event=339, status=1),
        3918: dict(event=339, status=0, child_task=3, carried=0),
        3957: dict(pressed=2048, child_task=3, carried=0),
        3958: dict(**held, child_held_ticks=-1),
        4010: dict(**held, child_held_ticks=1),
        4060: dict(**held, child_held_ticks=51, child_z=-3.94258237),
        4084: dict(**held, pressed=2048, child_held_ticks=75, child_x=1.46209764),
        4105: dict(child_held_ticks=-1, carried=0, child_x=1.7192539, child_z=-4.39062452),
        4120: dict(child_task=3, carried=0),
        4245: dict(child_task=2, carried=0, child_room=3, child_x=0.4375, child_z=-3.75),
    })
