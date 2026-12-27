"""Meet Tartan in Chapter 2 and use the seeds from the shed."""

import shutil
import tempfile
from pathlib import Path

import diary
import field
import shipping
from new_game import check_frames, replay_card
from pad import A, B, DOWN, IDLE, LEFT, RIGHT, UP, UP_RIGHT, runs

TALK = ((2, A), (22, IDLE))
UP_A = "0x100 0 1 0 0"
TO_DIARY = ((38, UP), (10, IDLE), (6, RIGHT), (10, IDLE), (30, UP), (15, IDLE))
PRACTICE = (
    # Finish the morning visit, then enter the shed from the barn.
    *field.LEAVE, *TALK * 30, (100, IDLE),
    (45, DOWN), (12, IDLE), (68, LEFT), (12, IDLE), (94, UP_RIGHT), (10, IDLE),
    (10, RIGHT), (10, IDLE), (2, A), (165, IDLE),
    # Take both tomato seeds. Refill the can until farming reaches level two.
    *field.SELECT_SEEDS, *field.TAKE_SEEDS_AND_TOOLS, *((2, A), (96, IDLE)) * 193,
    (130, IDLE), (2, B), (90, IDLE), *field.TO_PLOT, *field.RETURN_HOME, *TO_DIARY, *diary.SAVE,
)
ORDER = (
    # A supply delivery puts Takakura on a schedule that allows the introduction.
    (28, DOWN), (10, IDLE), (7, LEFT), (10, IDLE), (7, DOWN), (12, IDLE), (2, A), (165, IDLE),
    (67, DOWN), (2, IDLE), (18, LEFT), (2, IDLE), (2, A), (155, IDLE),
    (8, LEFT), (2, IDLE), (8, UP), (2, IDLE), (2, A), (160, IDLE),
    *shipping.ORDER_MEDICINE, *shipping.RETURN_HOME, *TO_DIARY, *field.SLEEP_SIX_HOURS * 4, *diary.SAVE,
)
EVENING = ((3870, IDLE),) + diary.SAVE
INSPECT = (
    # Leave after 18:00 and enter Takakura's house while he is home.
    (27, DOWN), (10, IDLE), (4, LEFT), (10, IDLE), (9, DOWN), (12, IDLE), (2, A), (165, IDLE),
    (132, DOWN), (10, IDLE), (12, LEFT), (10, IDLE), (2, A), (200, IDLE),
    # Finish the introduction and talk to Tartan until he offers to inspect an item.
    *TALK * 145, (90, IDLE), (2, RIGHT), (16, IDLE), *TALK * 27,
    # Decline a second inspection after he returns the seed.
    (48, IDLE), (2, DOWN), (14, IDLE), *TALK * 2, (2, B), (10, IDLE), (2, A), (10, IDLE),
)
CROSS = (
    # Up and A choose the last answer, skipping further inspections while chatting.
    *((1, UP_A), (17, IDLE)) * 450,
    # Choose crossing, reserve both tomato seeds and accept the result.
    *TALK * 8, (2, RIGHT), (16, IDLE), *TALK * 42,
    (34, IDLE), (2, DOWN), (14, IDLE), *TALK * 2, (60, IDLE), (2, A), (90, IDLE),
    # Leave Takakura's house, walk home and save the returned seed.
    (23, DOWN), (10, IDLE), (2, A), (170, IDLE),
    (102, RIGHT), (12, IDLE), (67, UP), (10, IDLE), (2, A), (175, IDLE),
    *TO_DIARY, *diary.SAVE,
)


def verify(executable: str, disc: str, path: Path, card: Path) -> None:
    load = Path(__file__).with_name("continue.tape").read_text()
    with tempfile.TemporaryDirectory() as work:
        slot = Path(work)
        shutil.copyfile(card / "GYWEE9.awlcard", slot / "GYWEE9.awlcard")

        def play(route: tuple[tuple[int, str], ...]) -> str:
            path.write_text(load + runs(route))
            return replay_card(executable, disc, path, slot)

        ready = dict(chapter=1, farming_level=2, seeds=2, shelf_seeds=0, item=0, tartan=0)
        check_frames(play(PRACTICE), {
            1385: dict(room=3, chapter=1, ticks=34744360, farming_level=1),
            2367: dict(room=1, event=325, status=0),
            3365: dict(room=12, seeds=2, shelf_seeds=0),
            4902: dict(item=1260, can=35, can_uses=1, farming_xp=7),
            22634: dict(can_uses=143, farming_xp=1001, farming_level=2),
            24743: dict(scene=31, **ready),
            25500: dict(room=3, scene=6, farming_xp=1055, **ready),
        })
        check_frames(play(ORDER), {
            1385: dict(ticks=35116000, **ready),
            2696: dict(room=10, order_item=5, order_qty=1, money=2800),
            4100: dict(scene=28, takakura_schedule=7),
            5690: dict(room=3, scene=6, order_qty=0, shelf_medicine=1, **ready),
        })
        check_frames(play(EVENING), {
            1385: dict(ticks=35996900, takakura_room=1, **ready),
            6190: dict(scene=6, takakura_room=13, takakura_schedule=7, **ready),
        })
        crossed = dict(room=3, seeds=1, shelf_seeds=0, item=0, hybrid_points=84, hybrid_active=0, tartan=1)
        check_frames(play(INSPECT + CROSS), {
            1385: dict(ticks=36071280, takakura_room=13, **ready),
            1996: dict(room=13, tartan=0),
            1997: dict(room=13, event=334, status=1, tartan=1),
            4434: dict(event=334, status=0, hybrid_points=0),
            5364: dict(hybrid_points=30, hybrid_active=1),
            5541: dict(scene=35, seeds=2),
            5661: dict(scene=35, seeds=1),
            5741: dict(scene=6, event=397, parent1=283, parent2=0),
            5963: dict(event=398, seeds=1),
            6304: dict(event=400, status=0, seeds=2),
            6436: dict(room=13, seeds=2, hybrid_active=0),
            13756: dict(hybrid_points=80),
            14701: dict(scene=35, seeds=2, hybrid_points=84),
            14755: dict(scene=35, seeds=1),
            14779: dict(scene=35, seeds=0),
            14860: dict(scene=6, event=397, first=0, parent1=283, parent2=283, result=283),
            15082: dict(event=397, first=1),
            15304: dict(event=399, status=1, seeds=0),
            15741: dict(event=399, status=0, seeds=0),
            15742: dict(seeds=1, result=283),
            16011: dict(room=13, hybrid_active=0, seeds=1),
            16800: dict(scene=31, ticks=36099560, **crossed),
            17547: dict(scene=6, ticks=36100920, **crossed),
        })
        check_frames(play(()), {
            1385: dict(scene=6, ticks=36099560, **crossed),
            1466: dict(scene=6, ticks=36100560, **crossed),
        })
