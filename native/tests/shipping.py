"""Exercise milk payments, supply orders and livestock reservations."""

import barn
import field
from new_game import check_frames
from pad import A, B, C_LEFT, C_RIGHT, DOWN, IDLE, LEFT, RIGHT, UP, Z

BARN_TO_LEDGER = (
    (12, LEFT), (10, IDLE), (27, DOWN), (10, IDLE), (2, A), (175, IDLE),
    (8, LEFT), (10, IDLE), (8, UP), (10, IDLE), (2, A), (157, IDLE),
)
LEDGER = (
    *field.LEAVE, *barn.MILK, *barn.COLLECT,
    # Leave the barn, enter the stockroom and open the ledger.
    (77, UP), (10, IDLE), (14, RIGHT), (10, IDLE), (12, UP), (10, IDLE), (2, A), (176, IDLE),
    *BARN_TO_LEDGER,
)
SHIP = (
    # Cycle the register tabs, return to the shipping page and confirm both bottles.
    *((2, C_RIGHT), (50, IDLE)) * 2, *((2, C_LEFT), (40, IDLE)) * 2,
    (2, DOWN), (20, IDLE), (2, LEFT), (30, IDLE), (2, A), (156, IDLE),
    (2, A), (49, IDLE), (2, A), (50, IDLE), (2, A), (70, IDLE), (2, B), (150, IDLE),
)
RETURN_HOME = (
    (7, DOWN), (10, IDLE), (8, RIGHT), (10, IDLE), (7, DOWN), (10, IDLE), (2, A), (95, IDLE),
    (69, RIGHT), (2, IDLE), (20, UP), (2, IDLE), (2, A), (107, IDLE),
)
WALK_HOME = (
    *RETURN_HOME,
    (30, UP), (2, IDLE), (5, RIGHT), (2, IDLE), (7, UP), (2, IDLE),
)
SLEEP_SIX_HOURS = (
    (2, A), (5, IDLE), (2, A), (5, IDLE), (3, DOWN), (6, IDLE), (2, A), (244, IDLE),
)
# Sleep through pickup and settlement. Leaving in the evening avoids the midday event.
SLEEP = WALK_HOME + SLEEP_SIX_HOURS * 6
HOUSE_EXIT = (
    (12, DOWN), (2, IDLE), (5, LEFT), (2, IDLE), (26, DOWN), (2, IDLE), (2, A), (94, IDLE),
)
COLLECT_PAYMENT = (
    # Return to the stockroom and acknowledge the payment notice.
    *HOUSE_EXIT,
    (67, DOWN), (2, IDLE), (18, LEFT), (2, IDLE), (2, A), (105, IDLE),
    (8, LEFT), (2, IDLE), (8, UP), (2, IDLE), (2, A), (60, IDLE),
    (2, A), (36, IDLE), (2, A), (37, IDLE), (2, B), (84, IDLE),
    # Reopen the ledger to check that payment was consumed.
    (2, A), (127, IDLE), (2, B), (86, IDLE),
)
ROUTE = LEDGER + SHIP + SLEEP + COLLECT_PAYMENT

ORDER_MEDICINE = (
    # Switch to the order form and buy one Animal Medicine in the first slot.
    (2, Z), (95, IDLE), (2, DOWN), (24, IDLE), (2, A), (60, IDLE),
    (2, DOWN), (24, IDLE), *((2, A), (60, IDLE)) * 3, (2, A), (140, IDLE),
    (2, B), (120, IDLE),
)
DELIVERY_ROUTE = LEDGER + ORDER_MEDICINE + SLEEP
REOPEN = ((2, A), (164, IDLE), (2, Z), (110, IDLE))
REFUND_ROUTE = (
    *LEDGER, *ORDER_MEDICINE,
    # Reopen the ledger, cancel the same order and close the form.
    *REOPEN, (2, DOWN), (24, IDLE), *((2, A), (80, IDLE)) * 2, (2, B), (125, IDLE),
)
ORDER_SHEEP = (
    *LEDGER,
    # Order a sheep, then reserve the stall to the right of the starter cow.
    (2, Z), (95, IDLE), (2, A), (60, IDLE), (2, DOWN), (16, IDLE),
    (2, A), (65, IDLE), (2, A), (85, IDLE), (2, A), (125, IDLE),
    (2, RIGHT), (20, IDLE), (2, A), (85, IDLE), (2, A), (120, IDLE), (2, B), (130, IDLE),
)
STALL_ROUTE = (
    # Cancel the purchase on the next visit.
    *ORDER_SHEEP, *REOPEN, (2, A), (90, IDLE), (2, A), (85, IDLE), (2, B), (130, IDLE),
)
SHEEP_DELIVERY = (
    *ORDER_SHEEP, *SLEEP, (90, IDLE),
    # Acknowledge the delivery and enter the sheep's name.
    *((2, A), (18, IDLE)) * 68, (150, IDLE),
)


def verify(trace: str) -> None:
    check_frames(trace, {
        2538: dict(room=7, item=0, milk=2, bin_milk=0),
        3184: dict(scene=19, room=10, milk=2, bin_milk=0),
        3813: dict(scene=19, pressed=256, milk=2, bin_milk=0),
        3814: dict(milk=0, bin_milk=2, payment=0, money=3000),
        4346: dict(scene=6, room=3, bin_milk=2),
        # Pickup empties the bin. The proceeds become available at noon.
        5357: dict(scene=28, ticks=1050000, bin_milk=2),
        5358: dict(scene=28, ticks=1052400, bin_milk=0, payment=0, money=3000),
        5817: dict(ticks=1294800, payment=0),
        5818: dict(scene=28, ticks=1297200, payment=150, money=3000),
        6444: dict(scene=19, room=10, payment=150, money=3000),
        6481: dict(payment=150, money=3000),
        6482: dict(scene=19, payment=0, money=3150),
        6571: dict(scene=6, room=10, money=3150),
        6669: dict(scene=19, payment=0, money=3150),
        6852: dict(scene=6, room=10, milk=0, bin_milk=0, payment=0, money=3150),
    })


def verify_refund(trace: str) -> None:
    empty = dict(order_item=0, order_qty=0, money=3000)
    ordered = dict(order_item=5, order_qty=1, money=2800)
    check_frames(trace, {
        # Closing the ledger commits the order and the charge together.
        3867: dict(scene=19, **empty),
        3868: dict(scene=19, **ordered),
        3870: dict(scene=6, room=10, **ordered),
        4004: dict(scene=19, room=10, **ordered),
        4457: dict(scene=19, **ordered),
        4458: dict(scene=19, **empty),
        4565: dict(scene=6, room=10, milk=2, bin_milk=0, **empty),
    })


def verify_delivery(trace: str) -> None:
    check_frames(trace, {
        3870: dict(scene=6, room=10, order_item=5, order_qty=1, shelf_medicine=0, money=2800),
        # The morning pickup clears the slot before the medicine arrives at noon.
        5291: dict(scene=28, ticks=1049400, order_item=5, order_qty=1, shelf_medicine=0),
        5292: dict(scene=28, ticks=1051800, order_item=0, order_qty=0, shelf_medicine=0),
        5751: dict(ticks=1294200, shelf_medicine=0, money=2800),
        5752: dict(scene=28, ticks=1296600, shelf_medicine=1, money=2800),
        5983: dict(scene=6, room=3, order_item=0, order_qty=0, shelf_medicine=1, money=2800),
    })


def verify_stall(trace: str) -> None:
    empty = dict(order_animal=31, reserved_stall=-1, money=3000)
    reserved = dict(order_animal=24, reserved_stall=1, money=1500)
    check_frames(trace, {
        3663: dict(scene=19, **empty),
        3664: dict(scene=19, order_animal=24, reserved_stall=-1, money=1500),
        3882: dict(scene=19, **reserved),
        4020: dict(scene=6, room=10, **reserved),
        4164: dict(scene=19, **reserved),
        # Cancellation releases the stall before closing the form commits the refund.
        4505: dict(**reserved),
        4506: dict(order_animal=24, reserved_stall=-1, money=1500),
        4607: dict(scene=19, **empty),
        4719: dict(scene=6, room=10, **empty),
    })


def verify_sheep_delivery(trace: str) -> None:
    check_frames(trace, {
        5451: dict(scene=28, order_animal=24, reserved_stall=1, money=1500),
        5452: dict(order_animal=31, reserved_stall=1),
        5459: dict(order_animal=31, reserved_stall=-1),
        6233: dict(event=321, room=3, message=5, reply=76),
        6593: dict(scene=6, room=7, event=321),
        6722: dict(scene=40, room=7, event=321),
        6939: dict(scene=6, room=7, event=321),
        7152: dict(scene=4, room=1, status=0, ticks=1510200),
        7743: dict(scene=4, room=1, events=0, ticks=1520260, money=1500),
    })
