"""Meet Tartan in Chapter 2 and use the seeds from the shed."""

import shutil
import tempfile
from pathlib import Path

import diary
import field
import shipping
import shop
from new_game import check_frames, replay_card
from pad import A, B, C_LEFT, C_RIGHT, DOWN, IDLE, LEFT, RIGHT, UP, UP_RIGHT, X, runs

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
    *TALK * 147, (90, IDLE), (2, RIGHT), (16, IDLE), *TALK * 27,
    # Decline a second inspection after he returns the seed.
    (48, IDLE), (2, DOWN), (14, IDLE), *TALK * 2, (2, B), (10, IDLE), (2, A), (10, IDLE),
)
DECLINE = ((34, IDLE), (2, DOWN), (14, IDLE), *TALK * 2, (60, IDLE), (2, A), (90, IDLE))
CROSS = (
    # Up and A choose the last answer, skipping further inspections while chatting.
    *((1, UP_A), (17, IDLE)) * 450,
    # Choose crossing, reserve both tomato seeds and accept the result.
    *TALK * 30, (2, RIGHT), (16, IDLE), *TALK * 42,
    *DECLINE,
    # Leave Takakura's house, walk home and save the returned seed.
    (23, DOWN), (10, IDLE), (2, A), (170, IDLE),
    (102, RIGHT), (12, IDLE), (67, UP), (10, IDLE), (2, A), (175, IDLE),
    *TO_DIARY, *diary.SAVE,
)
DISTINCT = (
    # Sleep until the next afternoon and walk around the family on the way out.
    *field.SLEEP_SIX_HOURS * 3,
    (28, DOWN), (10, IDLE), (7, LEFT), (10, IDLE), (24, DOWN), (10, IDLE),
    (5, LEFT), (10, IDLE), (4, DOWN), (12, IDLE), (2, A), (165, IDLE),
    # Face Vesta and buy two watermelon seeds for 120G.
    *shop.TO_STORE, (5, LEFT), (12, IDLE), (2, A), (140, IDLE), *((2, A), (60, IDLE)) * 8,
    (2, DOWN), (16, IDLE), *shop.BUY_TWO, (5, RIGHT), (10, IDLE), *shop.LEAVE_STORE,
    # Rest before crossing the bridge. Steer the camera back to Takakura's house.
    (1250, IDLE),
    (1, C_LEFT), (3, IDLE), (90, UP), (9, IDLE),
    (10, C_LEFT), (3, IDLE), (164, UP), (9, IDLE),
    (3, C_RIGHT), (3, IDLE), (80, UP), (9, IDLE),
    (2, C_RIGHT), (3, IDLE), (60, UP), (9, IDLE),
    (17, C_LEFT), (3, IDLE), (118, UP), (9, IDLE),
    (15, C_RIGHT), (3, IDLE), (29, UP), (9, IDLE),
    (10, LEFT), (10, IDLE), (2, A), (195, IDLE), (20, UP), (12, IDLE),
    # Skip inspection, then cross the remaining tomato seed with a watermelon seed.
    *((1, UP_A), (17, IDLE)) * 22, *TALK * 4,
    (2, RIGHT), (16, IDLE), *TALK, *((2, RIGHT), (16, IDLE)) * 2, (2, RIGHT), (20, IDLE),
    *TALK * 41, (50, IDLE), *TALK * 2, (60, IDLE), (2, A), (56, IDLE), *DECLINE,
    # Equip the Gretoma Seed from the shortcut menu.
    (2, X), (44, IDLE), (2, RIGHT), (14, IDLE), (2, A), (80, IDLE),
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
        crossed = dict(room=3, seeds=1, shelf_seeds=0, item=0, hybrid_points=90, hybrid_active=0, tartan=1)
        check_frames(play(INSPECT + CROSS), {
            1385: dict(ticks=36071280, takakura_room=13, **ready),
            1996: dict(room=13, tartan=0),
            1997: dict(room=13, event=334, status=1, tartan=1),
            4314: dict(event=334, status=0, hybrid_points=0),
            4429: dict(hybrid_active=1, hybrid_points=2),
            5365: dict(hybrid_points=30, hybrid_active=1),
            5589: dict(scene=35, seeds=2),
            5709: dict(scene=35, seeds=1),
            5789: dict(scene=6, event=397, parent1=283, parent2=0),
            6011: dict(event=398, seeds=1),
            6352: dict(event=400, status=0, seeds=2),
            6484: dict(room=13, seeds=2, hybrid_active=0),
            13390: dict(hybrid_points=80),
            15277: dict(scene=35, seeds=2, hybrid_points=90),
            15331: dict(scene=35, seeds=1),
            15355: dict(scene=35, seeds=0),
            15436: dict(scene=6, event=397, first=0, parent1=283, parent2=283, result=283),
            15657: dict(event=397, first=1),
            15879: dict(event=399, status=1, seeds=0),
            16317: dict(event=399, status=0, seeds=0),
            16318: dict(seeds=1, result=283),
            16500: dict(room=13, hybrid_active=0, seeds=1),
            17366: dict(scene=31, ticks=36099900, **crossed),
            18123: dict(scene=6, ticks=36101260, **crossed),
        })
        check_frames(play(DISTINCT), {
            1385: dict(scene=6, ticks=36099900, **crossed),
            1466: dict(scene=6, ticks=36100900, **crossed),
            3966: dict(room=42, event=403, first=29, money=2800),
            5094: dict(money=2680, seeds=1),
            7618: dict(room=13, scene=6, tartan=1),
            8156: dict(scene=35, seeds=1),
            8210: dict(scene=35, seeds=0),
            8373: dict(scene=6, event=397, first=0, parent1=283, parent2=295, result=379),
            8594: dict(event=397, first=1),
            8816: dict(event=399, first=1, status=1),
            9233: dict(event=399, first=1, status=0, item=0),
            9653: dict(hybrid_active=0, item=0),
            9804: dict(item=379),
            9884: dict(room=13, scene=6, status=0, hybrid_active=0, seeds=0, item=379),
        })
