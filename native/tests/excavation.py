"""Dig with Carter, inspect the Human Statue and keep it after his report."""

import field
from new_game import check_frames
from pad import A, B, DOWN, DOWN_LEFT, IDLE, LEFT, RIGHT, START, UP, UP_LEFT, UP_RIGHT, Y

ROUTE = (
    # Carter works at the excavation site on spring 2.
    *field.SLEEP_SIX_HOURS * 5, *field.LEAVE,
    (164, DOWN), (10, IDLE), (69, LEFT), (10, IDLE), (34, UP_LEFT), (10, IDLE),
    (33, LEFT), (10, IDLE), (10, UP), (10, IDLE), (172, UP_LEFT), (10, IDLE),
    # Cross the bridge and follow the river to the entrance.
    (35, UP), (10, IDLE), (177, UP_LEFT), (10, IDLE), (485, UP), (10, IDLE),
    (99, UP_RIGHT), (10, IDLE), (2, A), (175, IDLE),
    # Introduce yourself, accept Carter's offer, dig and stow the find.
    (8, UP_RIGHT), (10, IDLE), (12, RIGHT), (10, IDLE), *((2, A), (26, IDLE)) * 65,
    # Read the find's description, close it, then close the finds menu.
    (2, START), (125, IDLE), (2, Y), (90, IDLE), (2, B), (65, IDLE), (2, B), (105, IDLE),
    # Leave through the entrance, finish Carter's report and walk away.
    (9, DOWN_LEFT), (10, IDLE), (16, LEFT), (10, IDLE),
    *((2, A), (26, IDLE)) * 31, (175, IDLE), (10, UP), (10, IDLE),
)


def verify(trace: str) -> None:
    menu = dict(scene=38, dig_active=1, dig_count=1, ticks=1320660)
    kept = dict(dig_active=0, dig_last=1103, dig_bag=1, item=0)
    check_frames(trace, {
        5544: dict(scene=6, room=40, event=403, first=6, message=3, reply=86),
        5865: dict(first=6, message=3, reply=165),
        5957: dict(first=6, message=3, reply=167, dig_active=0),
        6739: dict(dig_active=1, item=1279, dig_count=0),
        6762: dict(pressed=256, dig_item=0),
        6763: dict(item=1279, dig_item=1103, dig_count=0),
        6817: dict(item=1103, dig_count=0),
        7085: dict(item=1279, dig_count=1),
        7098: dict(scene=6, pressed=4096, ticks=1320660),
        7225: dict(**menu, pressed=2048),
        7317: dict(**menu, pressed=512),
        7384: dict(**menu, pressed=512),
        7406: dict(scene=6, room=40, dig_active=1, dig_count=1, ticks=1320660),
        7537: dict(dig_result=1, dig_active=1),
        7709: dict(event=389, message=3, reply=56, dig_active=1, dig_bag=0),
        7710: dict(**kept, event=389, room=40),
        8327: dict(**kept, scene=4, room=1, message=3, reply=51),
        8578: dict(**kept, status=0, ticks=1323820, x=268.695312),
        8598: dict(**kept, scene=4, room=1, status=0, ticks=1324220, x=270.495239),
    })
