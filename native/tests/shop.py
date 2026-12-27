"""Buy seeds from Marlin, then sell mugwort and buy a fishing rod at Van's stall."""

import field
from new_game import check_frames
from pad import A, B, DOWN, DOWN_LEFT, IDLE, LEFT, RIGHT, UP, UP_LEFT, UP_RIGHT

TO_STORE = (
    # Leave the farm, cross the bridge and enter the seed shop.
    (164, DOWN), (10, IDLE), (69, LEFT), (50, UP_LEFT), (8, IDLE),
    (60, LEFT), (8, IDLE), (82, UP_LEFT), (8, IDLE), (165, UP), (8, IDLE),
    (122, UP_LEFT), (10, IDLE), (14, DOWN_LEFT), (10, IDLE), (2, A), (204, IDLE),
)
BUY_TWO = (
    # Select the current seed, raise the quantity to two and confirm.
    *((2, A), (60, IDLE)) * 3, (2, UP), (10, IDLE),
    *((2, A), (60, IDLE)) * 2, (2, A), (260, IDLE), (2, A), (58, IDLE),
)
LEAVE_STORE = (
    (8, DOWN), (10, IDLE), (2, A), (166, IDLE),
    (12, DOWN), (8, IDLE), (48, LEFT), (20, IDLE),
)

# Start after sleeping six hours so Marlin is behind the counter.
ROUTE = (
    *field.LEAVE, *TO_STORE,
    # Finish Marlin's introduction, reopen the catalog and buy two tomato seeds.
    (2, A), (140, IDLE), *((2, A), (60, IDLE)) * 10, *BUY_TWO,
    # Browse both ways, cancel the second purchase and leave.
    (2, A), (96, IDLE), *((2, A), (64, IDLE)) * 4,
    (2, RIGHT), (16, IDLE), (2, LEFT), (16, IDLE), (2, B), (94, IDLE),
    (2, A), (90, IDLE), *LEAVE_STORE,
)

VAN_ROUTE = (
    # Sleep until spring 3, when Van sets up his stall.
    *field.SLEEP_SIX_HOURS * 9,
    *field.LEAVE, *field.GATHER_HERB,
    (164, DOWN), (10, IDLE), (69, LEFT), (8, IDLE), (76, UP), (8, IDLE),
    (69, UP_RIGHT), (8, IDLE), (180, UP), (10, IDLE),
    # Introduce yourself, then choose Sell and open the rucksack.
    (2, A), (180, IDLE), *((2, A), (60, IDLE)) * 7, (2, A), (180, IDLE),
    # Equip the mugwort, close the rucksack and accept Van's offer.
    (2, RIGHT), (18, IDLE), *((2, A), (12, IDLE)) * 2, (2, B), (160, IDLE),
    *((2, A), (60, IDLE)) * 2, (2, A), (184, IDLE),
    # Reopen the stall, choose Buy, select the fishing rod and confirm.
    (2, A), (60, IDLE), (2, DOWN), (12, IDLE),
    *((2, A), (60, IDLE)) * 3, (2, A), (308, IDLE), (2, A), (60, IDLE),
)
VAN_CHECKS = {
    5490: dict(scene=4, herbs=1, item=0, money=3000),
    6625: dict(event=403, first=36, message=1, reply=70),
    # Empty hands open Van's menu. Returning with the mugwort starts the offer.
    7108: dict(message=1, reply=21, item=0, herbs=1),
    7432: dict(scene=17, item=0, herbs=1, money=3000),
    7433: dict(scene=17, item=1075, herbs=0, money=3000),
    7490: dict(scene=4, message=1, reply=16, item=1075),
    7737: dict(item=0, herbs=0, money=3000),
    7818: dict(money=3000),
    7819: dict(money=3015),
    # Van hands over the rod before collecting the 500G payment.
    7934: dict(message=1, reply=21, item=0, money=3015),
    8118: dict(pc=828, pressed=256, money=3015),
    8296: dict(item=0, money=3015),
    8297: dict(item=1266, money=3015),
    8356: dict(item=1266, money=3015),
    8357: dict(item=1266, money=2515),
    8551: dict(scene=4, room=1, status=0, item=1266, herbs=0, money=2515),
}


def verify(trace: str) -> None:
    before = dict(seeds=0, shelf_seeds=2, money=3000)
    bought = dict(seeds=2, shelf_seeds=2, money=2940)
    check_frames(trace, {
        3323: dict(scene=6, room=42, **before),
        3419: dict(event=403, first=30, message=19, reply=63),
        4166: dict(room=42, pc=3752, pressed=256, **before),
        4352: dict(pc=3869, pressed=65536, **before),
        4493: dict(message=19, reply=53, **before),
        # The handoff adds both seeds before the payment animation finishes.
        4494: dict(seeds=2, shelf_seeds=2, money=3000),
        4655: dict(seeds=2, money=3000),
        4656: bought,
        5208: dict(pc=3752, pressed=512, **bought),
        5212: dict(message=19, reply=48, **bought),
        5581: dict(scene=4, room=1, status=0, **bought),
        5669: dict(scene=4, room=1, events=0, x=149.630035, **bought),
    })
