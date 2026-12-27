"""Receive the summer horse, name it, call it out of the barn and ride it."""

import shipping
from pad import A, IDLE, LEFT, R, RIGHT, UP

# Continue from the summer wake-up in morning.py.
DELIVERY = (
    # The first trip outside after sleeping through spring triggers the cow's farewell.
    (6, UP), (10, IDLE), *shipping.HOUSE_EXIT, *((2, A), (18, IDLE)) * 42, (135, IDLE),
    # Cross the barn from east to west and place a supply order for Takakura's next trip.
    (7, LEFT), (10, IDLE), (2, A), (165, IDLE), (116, UP), (10, IDLE), (2, A), (176, IDLE),
    *shipping.BARN_TO_LEDGER, *shipping.ORDER_MEDICINE, *shipping.WALK_HOME,
    *shipping.SLEEP_SIX_HOURS * 3, (90, IDLE), *((2, A), (18, IDLE)) * 15,
    # Select a different first letter from the cow's name and accept the first stall.
    *((2, RIGHT), (18, IDLE)) * 2, *((2, A), (18, IDLE)) * 32, (140, IDLE),
)
RIDE = (
    # Whistle twice for the horse and approach from the side.
    (2, R), (6, IDLE), (2, R), (180, IDLE),
    (10, LEFT), (10, IDLE), (8, UP), (10, IDLE), (5, RIGHT), (10, IDLE),
    # Mount, ride across the pasture, stop, dismount and walk away.
    (2, A), (125, IDLE), (36, UP), (32, IDLE), (2, A), (120, IDLE), (18, LEFT), (10, IDLE),
)
ROUTE = DELIVERY + RIDE

CHECKS = {
    33150: dict(event=325, status=1, cow_affection=1000),
    33845: dict(event=325, status=0, cow_affection=-1),
    35634: dict(scene=19, order_item=5, order_qty=1, order_animal=31, money=2800),
    36944: dict(event=319, status=1, horse_id=-1),
    37071: dict(room=7, horse_id=49, horse_room=7),
    # The horse reuses the cow's name slot. Check that the first letter changes.
    37332: dict(scene=40, horse_name_code=0x800B),
    37538: dict(scene=40, horse_name_code=0x800C),
    37560: dict(scene=24, horse_id=49),
    37954: dict(scene=4, room=1, status=0, shelf_medicine=1, horse_room=7),
    38153: dict(pressed=0x02000020, horse_room=7),
    38161: dict(pressed=0x02000020, horse_room=7),
    38222: dict(horse_room=1, horse_x=179.134384, horse_z=138.477646),
    38396: dict(pressed=256, mounted=0),
    38422: dict(mounted=1, horse_speed=0, z=136.988815, horse_z=136.988815),
    38557: dict(mounted=1, horse_speed=0.300000012, horse_z=145.50531),
    38591: dict(pressed=256, mounted=1, horse_speed=0, z=147.450073, horse_z=147.450073),
    38617: dict(mounted=0),
    38740: dict(scene=4, room=1, status=0, mounted=0, x=184.378998, horse_room=1,
                horse_id=49, horse_name_code=0x800C, horse_x=180.134567),
}
