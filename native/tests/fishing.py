"""Buy Van's rod, catch a Colombo in the pond and stow it."""

import shop
from new_game import check_frames
from pad import A, B, DOWN, IDLE, LEFT, UP, UP_LEFT

ROUTE = (
    *shop.VAN_ROUTE,
    # Walk west to the pond with the new rod already in hand.
    (50, LEFT), (55, UP_LEFT), (218, UP), (12, IDLE),
    # Cast and reel halfway through the first bite.
    (2, A), (879, IDLE), (2, A), (325, IDLE),
    # Dismiss the catch message, stow the fish and walk away.
    (2, A), (72, IDLE), (2, B), (65, IDLE), (15, DOWN), (12, IDLE),
)


def verify(trace: str) -> None:
    caught = dict(item=1150, rod=1, fish_flags=1 << 15, fish_count=0)
    stored = dict(item=0, rod=1, fish_flags=1 << 15, fish_count=1, fishing=-1)
    check_frames(trace, {
        **shop.VAN_CHECKS,
        8887: dict(pressed=256, item=1266, rod=0, fishing=-1, fish_flags=0, fish_count=0),
        8889: dict(fishing=1),
        8960: dict(fishing=2, fish_area=2, fish_index=15, fish_bite=0),
        9739: dict(fishing=2, fish_bite=60),
        9768: dict(fishing=2, fish_bite=31, pressed=256),
        9769: dict(fishing=3, fish_bite=30),
        9949: dict(fishing=4, fish_index=15),
        # The rod goes back in the rucksack when the player holds up the fish.
        9995: dict(item=1266, rod=0, fish_flags=0),
        9996: dict(**caught, ticks=2205880),
        10095: dict(**caught, ticks=2205880, pressed=256),
        10099: dict(**caught, ticks=2205900, fishing=-1),
        10169: dict(**caught, pressed=512),
        10196: stored,
        10262: dict(**stored, room=1, events=0, x=89.3600311, money=2515),
    })
