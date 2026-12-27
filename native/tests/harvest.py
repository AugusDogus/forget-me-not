"""Grow the first tomato, harvest it, save and inspect the same plant after loading."""

import sys
import tempfile
from pathlib import Path

import field
import morning
from new_game import check_frames, replay_card
from pad import A, B, C_LEFT, DOWN, IDLE, LEFT, RIGHT, UP, X, runs

SLEEP = (
    (2, A), (5, IDLE), (2, A), (5, IDLE), (3, DOWN), (6, IDLE), (2, A), (244, IDLE),
)
TO_PLOT = (
    (12, DOWN), (2, IDLE), (5, LEFT), (2, IDLE), (26, DOWN), (2, IDLE), (2, A), (94, IDLE),
    (32, RIGHT), (8, IDLE), (41, UP), (8, IDLE),
)
SHORTCUT = ((2, X), (44, IDLE))
WATER = ((2, A), (80, IDLE), (2, A), (95, IDLE), (2, B), (65, IDLE))
EVENING = SLEEP * 4 + TO_PLOT + SHORTCUT
GROW = (
    # Visit each evening. The third morning would trigger a cutscene outside.
    *field.RETURN_TO_DIARY, *SLEEP * 2, *TO_PLOT, *SHORTCUT,
    # Leave the seeds page and select the can. On the next visit, move one slot left.
    *((2, C_LEFT), (14, IDLE)) * 2, (2, RIGHT), (14, IDLE), *WATER, *field.RETURN_TO_DIARY,
    *EVENING, (2, LEFT), (14, IDLE), *WATER, *field.RETURN_TO_DIARY,
    *(EVENING + WATER + field.RETURN_TO_DIARY) * 6,
    # The fruit ripens overnight. Return empty-handed and put it in the rucksack.
    *SLEEP, *TO_PLOT, (2, A), (149, IDLE), (2, B), (89, IDLE),
)
INSPECT = (
    *TO_PLOT, (2, A), (160, IDLE), (2, A), (100, IDLE), (2, B), (100, IDLE),
    (2, A), (100, IDLE), (10, DOWN), (8, IDLE),
)


def tape() -> str:
    return field.tape() + runs(GROW)


def verify(executable: str, disc: str) -> None:
    with tempfile.TemporaryDirectory() as work:
        path = Path(work) / "harvest.tape"
        card = Path(work) / "card"
        image = card / "GYWEE9.awlcard"
        path.write_text(morning.tape())
        replay_card(executable, disc, path, card)
        original = image.read_bytes()

        path.write_text(tape() + runs(field.RETURN_TO_DIARY + morning.SAVE))
        picked = dict(crop_seed=283, crop_stage=6, crop_ripe=0, crop_dryness=0, item=0, tomatoes=1)
        saved = dict(**picked, scene=6, room=3, ticks=7028800, crop_water=3216, crop_progress=2892)
        check_frames(replay_card(executable, disc, path, card), {
            4964: dict(crop_seed=283, crop_stage=0, crop_water=8712, tomatoes=0),
            # Moisture returns when the animation ends. Dryness resets on the next growth tick.
            6323: dict(crop_water=9000, crop_dryness=1824, can=33),
            6343: dict(crop_water=8982, crop_dryness=0, crop_progress=10018),
            7431: dict(crop_stage=1),
            10801: dict(crop_stage=2),
            13285: dict(crop_stage=3),
            16639: dict(crop_stage=4),
            18585: dict(crop_stage=5, crop_ripe=0),
            19996: dict(crop_water=9000, can=26, can_uses=10),
            20531: dict(crop_stage=6, crop_ripe=1, crop_dryness=0),
            20951: dict(room=1, pressed=256, item=0, crop_ripe=1, tomatoes=0),
            20952: dict(item=31, crop_ripe=1, tomatoes=0),
            20962: dict(item=31, crop_ripe=0, tomatoes=0),
            21129: picked,
            21638: dict(scene=31, tomatoes=1),
            22296: saved,
            22395: dict(**picked, room=3, ticks=7030160),
        })
        harvested = image.read_bytes()
        if harvested == original:
            sys.exit("Saving the harvested tomato did not update the card")

        # A second interaction opens inspection and cannot give another tomato.
        path.write_text(Path(__file__).with_name("continue.tape").read_text() + runs(INSPECT))
        check_frames(replay_card(executable, disc, path, card), {
            1385: saved,
            1701: dict(**picked, room=1, pressed=256),
            1863: dict(**picked, events=2048),
            2186: dict(**picked, events=0, ticks=7034900),
        })
        if image.read_bytes() != harvested:
            sys.exit("Inspecting the harvested plant changed the saved card image")


if __name__ == "__main__":
    if len(sys.argv) == 1:
        sys.stdout.write(tape())
    else:
        verify(sys.argv[1], sys.argv[2])
