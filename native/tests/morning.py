"""Exercise the village, kitchen, shipping, seasons and field by reloading a temporary save."""

import subprocess
import sys
import tempfile
from pathlib import Path

import board
import diary
import drink
import excavation
import field
import fishing
import home
import horse
import kitchen
import opening
import poultry
import shipping
import shop
from new_game import check_frames, replay_card
from pad import A, DOWN, IDLE, LEFT, RIGHT, UP, runs

SAVE = diary.SAVE
# Creating a new card file takes one additional confirmation.
ROUTE = ((6, UP), (10, IDLE), *SAVE, (3, A), (125, IDLE))
VILLAGE = (
    # Walk to the entrance and try the locked door inside.
    *field.ENTER_INN,
    (12, LEFT), (8, IDLE), (42, UP), (12, IDLE), (2, A), (160, IDLE),
    # Dismiss the message and walk back outside.
    (2, A), (72, IDLE), (35, DOWN), (10, IDLE), (12, RIGHT), (10, IDLE), (8, DOWN),
    (10, IDLE), (2, A), (165, IDLE), (12, DOWN), (8, IDLE),
)
SLEEP_SIX_HOURS = (
    (2, A), (70, IDLE), (2, A), (75, IDLE), (3, DOWN), (8, IDLE), (2, A), (540, IDLE),
)
SUMMER = (
    *SLEEP_SIX_HOURS * 40,
    # On the next wake-up the sprites interrupt the usual return to the bedroom.
    *SLEEP_SIX_HOURS[:-1], (252, IDLE), *((2, A), (15, IDLE)) * 160, (340, IDLE),
)


def tape() -> str:
    return opening.tape(walk=False) + runs(ROUTE)


def check_transfer(image: Path, work: Path) -> Path:
    """Check the converter against a real save produced by this build."""
    original = image.read_bytes()
    root = Path(__file__).resolve().parents[2]
    gci = work / "tomato.gci"
    copy = work / "imported"
    for action, source, target in (("export", image, gci), ("import", gci, copy)):
        subprocess.run([sys.executable, "-B", "-m", "native.diary", action, source.resolve(), target.resolve()],
                       cwd=root, check=True)
    if image.read_bytes() != original or (copy / image.name).read_bytes() != original:
        sys.exit("The planted farm changed during the GCI transfer")
    return copy


def verify(executable: str, disc: str) -> None:
    with tempfile.TemporaryDirectory() as work:
        path = Path(work) / "morning.tape"
        path.write_text(tape())
        card = Path(work) / "card"
        bedroom = dict(scene=6, mode=3, room=3, x=-1, y=0, z=-6.28000021)
        check_frames(replay_card(executable, disc, path, card), {
            13542: dict(**bedroom, pressed=256, ticks=182120),
            13638: dict(scene=31, ticks=182120),
            14420: dict(scene=31, next=-2),
            14421: dict(**bedroom, ticks=182120),
            14523: dict(**bedroom, ticks=183540),
        })
        image = card / "GYWEE9.awlcard"
        saved = image.read_bytes()
        load = Path(__file__).with_name("continue.tape").read_text()
        path.write_text(load + runs(field.LEAVE + VILLAGE))
        check_frames(replay_card(executable, disc, path, card), {
            1137: dict(scene=44),
            1385: dict(**bedroom, ticks=182120, event=-1, pc=0, status=0),
            1466: dict(**bedroom, ticks=183120, events=0),
            # The first outdoor frame uses the saved weather and wind.
            1604: dict(scene=4, mode=1, room=1, x=168, z=121, ticks=184620),
            1707: dict(scene=4, room=1, ticks=186060, events=0),
            2253: dict(scene=6, room=20, ticks=195640),
            2422: dict(room=20, pressed=256, ticks=198400),
            2584: dict(room=20, events=2048, pressed=256, ticks=198400),
            2807: dict(scene=4, room=1, ticks=201520),
            2929: dict(scene=4, room=1, ticks=203340, x=144.459915),
        })
        path.write_text(load + runs(kitchen.ROUTE))
        kitchen.verify(replay_card(executable, disc, path, card))
        if image.read_bytes() != saved:
            sys.exit("Visiting the village or cooking changed the card without saving")
        for action, route, check in (
            ("Playing territory with Patrick", board.ROUTE, board.verify),
            ("Drinking milk with Rock", drink.ROUTE, drink.verify),
            ("Checking the TV, calendar and Status Book", home.ROUTE, home.verify),
            ("Buying seeds", SLEEP_SIX_HOURS + shop.ROUTE, shop.verify),
            ("Trading with Van and catching a fish", fishing.ROUTE, fishing.verify),
            ("Digging with Carter", excavation.ROUTE, excavation.verify),
            ("Hatching a chick", poultry.ROUTE, poultry.verify),
            ("Selling milk", shipping.ROUTE, shipping.verify),
            ("Canceling Animal Medicine", shipping.REFUND_ROUTE, shipping.verify_refund),
            ("Delivering Animal Medicine", shipping.DELIVERY_ROUTE, shipping.verify_delivery),
            ("Reserving a stall", shipping.STALL_ROUTE, shipping.verify_stall),
            ("Receiving a sheep", shipping.SHEEP_DELIVERY, shipping.verify_sheep_delivery),
        ):
            path.write_text(load + runs(route))
            check(replay_card(executable, disc, path, card))
            if image.read_bytes() != saved:
                sys.exit(f"{action} changed the card without saving")
        path.write_text(load + runs(SUMMER + horse.ROUTE))
        check_frames(replay_card(executable, disc, path, card), {
            6146: dict(**bedroom, next=39, ticks=1727980),
            6147: dict(scene=39, ticks=1728000),
            6259: dict(**bedroom, ticks=1728000),
            6380: dict(**bedroom, ticks=1729800, events=0),
            29954: dict(event=31, room=3, ticks=9250200),
            30068: dict(event=31, room=41),
            # The event waits one update for a sound cue, even with silent output.
            30638: dict(event=31, pc=831, status=1),
            30639: dict(event=31, pc=845, status=1),
            31138: dict(event=31, scene=4, room=1),
            32594: dict(event=31, room=3, pc=2173, status=0, ticks=9250200),
            33020: dict(scene=6, room=3, ticks=9256960),
            **horse.CHECKS,
        })
        if image.read_bytes() != saved:
            sys.exit("Loading changed the saved card image")
        diary.verify(executable, disc, path, card)
        path.write_text(field.tape() + runs(field.RETURN_TO_DIARY + SAVE))
        field.verify(replay_card(executable, disc, path, card))
        planted = image.read_bytes()
        if planted == saved:
            sys.exit("Saving the planted crop did not update the card")
        path.write_text(load)
        field.verify_reload(replay_card(executable, disc, path, card))
        if image.read_bytes() != planted:
            sys.exit("Reloading the planted crop changed the saved card image")
        imported = check_transfer(image, Path(work))
        field.verify_reload(replay_card(executable, disc, path, imported))


if __name__ == "__main__":
    if len(sys.argv) == 1:
        sys.stdout.write(tape())
    else:
        verify(sys.argv[1], sys.argv[2])
