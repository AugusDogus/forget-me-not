"""Raise a hen, collect eggs and hatch a chick after the rooster arrives."""

import shipping
from new_game import check_frames
from pad import A, B, DOWN, IDLE, LEFT, RIGHT, UP, UP_LEFT, X, Y, Z

SELECT_POULTRY = (
    (2, Z), (95, IDLE), (2, A), (60, IDLE), *((2, DOWN), (16, IDLE)) * 2,
)
NAME_BIRD = ((90, IDLE), *((2, A), (18, IDLE)) * 68, (150, IDLE))
ENTER_COOP = ((8, DOWN), (10, IDLE), (2, A), (155, IDLE))
ORDER = (
    # Select poultry and move down from the rooster to the hen.
    *shipping.LEDGER, *SELECT_POULTRY,
    (2, A), (60, IDLE), (2, DOWN), (16, IDLE), (2, A), (65, IDLE), (2, A), (150, IDLE),
    # Put one bag of bird feed in the first supply slot before closing the ledger.
    *((2, DOWN), (24, IDLE), (2, A), (60, IDLE)) * 2, *((2, DOWN), (24, IDLE)) * 2,
    *((2, A), (60, IDLE)) * 2, (2, A), (140, IDLE), (2, B), (120, IDLE),
    # Acknowledge the delivery, name the hen and turn back toward the coop door.
    *shipping.SLEEP, *NAME_BIRD, *ENTER_COOP,
)
CARE = (
    # Pick up the hen, pet her and put her down.
    (31, UP), (10, IDLE), (2, A), (110, IDLE), (2, Y), (100, IDLE), (2, A), (90, IDLE),
    (35, DOWN), (10, IDLE), (2, A), (165, IDLE),
    # Walk to the shed and transfer the delivered feed from the shelf to the rucksack.
    (107, LEFT), (10, IDLE), (12, DOWN), (10, IDLE), (2, A), (160, IDLE),
    (21, UP), (10, IDLE), (8, RIGHT), (10, IDLE), (2, A), (125, IDLE),
    *((2, DOWN), (10, IDLE)) * 2, *((2, RIGHT), (10, IDLE)) * 2,
    *((2, A), (45, IDLE)) * 2, (2, B), (125, IDLE),
    # Return to the coop, equip the third slot and empty the bag into the tray.
    (8, LEFT), (10, IDLE), (26, DOWN), (10, IDLE), (2, A), (170, IDLE),
    (23, LEFT), (10, IDLE), (85, UP), (10, IDLE), (9, LEFT), (10, IDLE), (2, A), (155, IDLE),
    (20, UP), (10, IDLE), (2, X), (44, IDLE), *((2, RIGHT), (14, IDLE)) * 2,
    (2, A), (95, IDLE), (2, A), (145, IDLE),
)
COOP_TO_DIARY = (
    (66, LEFT), (10, IDLE), (40, UP), (10, IDLE), (2, A), (165, IDLE),
    (30, UP), (2, IDLE), (5, RIGHT), (2, IDLE), (7, UP), (2, IDLE),
)
DIARY_TO_COOP = (
    *shipping.HOUSE_EXIT,
    (63, RIGHT), (10, IDLE), (44, UP), (10, IDLE), (5, UP_LEFT), (10, IDLE), (2, A), (165, IDLE),
)
TAKE_EGG = (
    # Pick up the hen, set her down to the right and retrieve the egg.
    (2, A), (85, IDLE), (12, RIGHT), (10, IDLE), (2, A), (95, IDLE),
    (12, LEFT), (10, IDLE), (2, UP), (10, IDLE), (2, A), (85, IDLE),
)
COLLECT = (
    # Go home and sleep twice to reach the following morning.
    (26, DOWN), (10, IDLE), (2, A), (160, IDLE),
    *COOP_TO_DIARY, *shipping.SLEEP_SIX_HOURS * 2, *DIARY_TO_COOP,
    (5, LEFT), (10, IDLE), (32, UP), (10, IDLE), *TAKE_EGG, (2, B), (65, IDLE),
)
ROOSTER = (
    # Return to the ledger and order a rooster.
    (5, RIGHT), (10, IDLE), (38, DOWN), (10, IDLE), (2, A), (165, IDLE),
    (124, LEFT), (10, IDLE), (21, UP), (10, IDLE), (2, A), (165, IDLE),
    (8, LEFT), (10, IDLE), (8, UP), (10, IDLE), (2, A), (157, IDLE),
    *SELECT_POULTRY, (2, A), (60, IDLE), (2, A), (65, IDLE), (2, A), (85, IDLE),
    (2, B), (125, IDLE), *shipping.WALK_HOME, *shipping.SLEEP_SIX_HOURS * 5,
    *NAME_BIRD, *ENTER_COOP,
    # Move the hen off the egg she laid before the rooster arrived.
    (15, UP), (10, IDLE), (2, A), (85, IDLE), (10, RIGHT), (10, IDLE), (2, A), (95, IDLE),
    (10, LEFT), (10, IDLE), (3, UP), (10, IDLE), (2, A), (85, IDLE), (2, B), (65, IDLE),
    (25, DOWN), (10, IDLE), (2, A), (165, IDLE),
)
HATCH = (
    # Collect the next morning's fertilized egg and place it in the incubator.
    *COOP_TO_DIARY, *shipping.SLEEP_SIX_HOURS * 3, *DIARY_TO_COOP,
    (35, UP), (10, IDLE), *TAKE_EGG,
    (17, LEFT), (10, IDLE), (2, UP), (10, IDLE), (2, A), (85, IDLE), (2, A), (125, IDLE),
    # Sleep five days and name the newly hatched chick.
    (16, RIGHT), (10, IDLE), (41, DOWN), (10, IDLE), (2, A), (165, IDLE),
    *COOP_TO_DIARY, *shipping.SLEEP_SIX_HOURS * 20, *NAME_BIRD,
)
ROUTE = ORDER + CARE + COLLECT + ROOSTER + HATCH


def verify(trace: str) -> None:
    placed = 3785560
    deadline = placed + 7000 * 600  # 600 clock ticks per in-game minute.
    check_frames(trace, {
        4316: dict(scene=19, order_animal=31, order_item=0, money=3000),
        4317: dict(scene=19, order_animal=26, order_item=2, order_qty=1, money=1950),
        5741: dict(scene=28, order_animal=31, order_item=0, order_qty=0, shelf_feed=0),
        6231: dict(shelf_feed=1, chicken_variant=-1),
        6620: dict(event=321, chicken_variant=1, chicken_affection=0),
        7011: dict(scene=40, room=9, event=321),
        7422: dict(scene=4, room=1, status=0),
        8249: dict(scene=6, room=9, pressed=256, carried=0),
        8250: dict(carried=48, chicken_affection=0),
        8433: dict(carried=48, chicken_affection=100),
        8484: dict(carried=0, chicken_affection=350),
        9339: dict(scene=26, room=12, shelf_feed=1, bird_feed=0),
        9340: dict(shelf_feed=0, bird_feed=1),
        10152: dict(room=9, item=2, bird_feed=0),
        # The tray fills before the animation removes the bag from the player's hands.
        10248: dict(pressed=256, item=2, coop_feed=0),
        10249: dict(item=2, coop_feed=24000),
        10268: dict(item=0, coop_feed=23999),
        11441: dict(scene=6, room=3, ticks=1989000, coop_feed=23263),
        11984: dict(room=9, carried=48, eggs=0),
        12113: dict(carried=0, chicken_affection=600),
        12224: dict(item=28, eggs=0),
        12337: dict(item=0, eggs=1),
        12376: dict(scene=6, room=9, carried=0, item=0, eggs=1, coop_feed=23239, money=1950),
        13563: dict(scene=19, order_animal=31, money=1950),
        13564: dict(scene=19, order_animal=25, money=1050),
        14962: dict(scene=28, order_animal=31, birds=1, rooster_variant=-1),
        15603: dict(event=321, birds=2, rooster_variant=0),
        15994: dict(scene=40, room=9, event=321),
        16405: dict(scene=4, room=1, status=0),
        17454: dict(room=9, item=28, eggs=1),
        17567: dict(item=0, eggs=2),
        19457: dict(room=9, carried=48),
        19697: dict(carried=0, item=30, eggs=2),
        19842: dict(ticks=placed, item=30, incubating=0),
        19843: dict(ticks=placed, item=0, incubating=1, hatch_ticks=deadline),
        # The deadline passes during sleep. The chick appears during the wake-up event.
        25804: dict(scene=28, ticks=7986000, birds=2, incubating=1, hatch_ticks=deadline),
        26002: dict(event=330, status=1, ticks=8115600),
        26207: dict(birds=2, chick_variant=-1, incubating=1, hatch_ticks=deadline),
        26208: dict(room=9, birds=3, chick_variant=2, incubating=0, hatch_ticks=0xffffffff),
        26570: dict(scene=40, room=9, event=330, chick_named=0),
        26756: dict(scene=40, chick_named=1),
        26776: dict(scene=6, room=9, chick_named=1),
        27600: dict(scene=6, room=3, status=0, birds=3, chicken_variant=1, rooster_variant=0,
                    chick_variant=2, chick_named=1, incubating=0, eggs=2, money=1050),
    })
