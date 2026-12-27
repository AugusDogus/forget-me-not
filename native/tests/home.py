"""Watch the farmhouse TV, read the calendar and inspect the Status Book."""

from new_game import check_frames
from pad import A, B, DOWN, IDLE, LEFT, RIGHT, START, UP, Y

TELEVISION = (
    # Walk from the diary to the TV. Watch the forecast, news, show and horoscope.
    (6, RIGHT), (8, IDLE), (2, UP), (8, IDLE), (2, A), (70, IDLE),
    (2, UP), (65, IDLE), (2, RIGHT), (65, IDLE), (2, DOWN), (65, IDLE),
    (2, LEFT), (65, IDLE), (2, B), (60, IDLE),
    # This second visit selects the other forecast region.
    (2, A), (65, IDLE), (2, UP), (60, IDLE), (2, START), (65, IDLE),
)
CALENDAR = (
    # Walk around the table to the calendar on the east wall.
    (14, RIGHT), (8, IDLE), (19, DOWN), (8, IDLE), (3, RIGHT), (8, IDLE), (2, A), (80, IDLE),
    # Read Spring 3. B cannot close the calendar while the market notice is open.
    (2, RIGHT), (8, IDLE), (2, RIGHT), (8, IDLE), (2, A), (90, IDLE),
    (2, B), (35, IDLE), (2, A), (60, IDLE), (2, B), (110, IDLE),
)
STATUS_BOOK = (
    # Choose Status Book at the bedside and dismiss the Family and Farm help.
    (19, UP), (8, IDLE), (23, LEFT), (8, IDLE), (4, UP), (8, IDLE),
    (2, A), (65, IDLE), (2, DOWN), (10, IDLE), (2, DOWN), (10, IDLE), (2, A), (100, IDLE),
    (2, Y), (95, IDLE), (2, B), (25, IDLE),
    # Scroll to the last building, visit the barn, coop and pets, and wrap in both directions.
    (2, RIGHT), (32, IDLE), (95, DOWN), (12, IDLE), (30, UP), (12, IDLE),
    *((2, RIGHT), (32, IDLE)) * 4, (2, LEFT), (32, IDLE), (2, START), (120, IDLE),
)
ROUTE = TELEVISION + CALENDAR + STATUS_BOOK


def verify(trace: str) -> None:
    check_frames(trace, {
        1491: dict(scene=6, room=3, pressed=256, ticks=183620),
        1563: dict(forecast_seen=0, tv_seen=0),
        1564: dict(forecast_seen=1, tv_seen=0),
        1631: dict(forecast_seen=1, tv_seen=8),
        1831: dict(ticks=183620, pressed=512),
        1893: dict(ticks=184440, pressed=256),
        1961: dict(forecast_seen=3, tv_seen=8),
        2089: dict(room=3, ticks=185360, x=0.0799560547, z=-6.40917397),
        2182: dict(scene=33, ticks=186560),
        2343: dict(scene=33, pressed=512),
        2380: dict(scene=33, pressed=256),
        2463: dict(scene=6, room=3, ticks=186560),
        2726: dict(scene=32, ticks=189160, money=3000),
        2914: dict(scene=32, pressed=512),
        2941: dict(scene=32, pressed=524288),
        3294: dict(scene=32, pressed=4096),
        3315: dict(scene=6, room=3, ticks=189160),
        3415: dict(scene=6, room=3, ticks=190540, money=3000, forecast_seen=3, tv_seen=8),
    })
