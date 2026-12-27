"""Save to the second diary slot, overwrite it, and load each slot in a new session."""

import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from new_game import check_frames, replay_card
from pad import A, B, DOWN, IDLE, LEFT, RIGHT, UP, runs

OPEN_SAVE = (
    (2, A), (70, IDLE), (3, DOWN), (10, IDLE), (2, A), (190, IDLE), (3, A), (122, IDLE),
)
SECOND_SLOT = ((3, DOWN), (12, IDLE))
FINISH_SAVE = ((3, A), (121, IDLE), (3, A), (122, IDLE))
# Saving highlights the slot last loaded. Confirm overwriting an occupied entry.
SAVE = (
    *OPEN_SAVE, (3, A), (82, IDLE), (3, UP), (12, IDLE), (3, A), (100, IDLE), *FINISH_SAVE,
)
CREATE_SECOND = (*OPEN_SAVE, *SECOND_SLOT, (3, A), (120, IDLE), *FINISH_SAVE)
CANCEL_OVERWRITE = (
    # Accept the default No, back out through both menus and confirm quitting the save screen.
    *OPEN_SAVE, (3, A), (82, IDLE), (3, A), (110, IDLE), (3, B), (120, IDLE),
    (3, B), (160, IDLE), (3, UP), (12, IDLE), (3, A), (140, IDLE),
)
LOAD_SECOND = (
    # Choose Continue and card A, then move down to the second diary entry.
    (1095, IDLE), (4, DOWN), (25, IDLE), (2, A), (127, IDLE), (4, A), (100, IDLE),
    *SECOND_SLOT, (4, A), (105, IDLE),
)
TOGGLE = ((2, A), (90, IDLE), (2, UP), (10, IDLE), (2, A), (70, IDLE))
SETTINGS = (
    # Use the bookshelf to change sound, the button guide and rumble.
    (20, RIGHT), (8, IDLE), (30, DOWN), (8, IDLE), (2, RIGHT), (8, IDLE),
    (2, A), (80, IDLE), (2, DOWN), (8, IDLE), (2, A), (80, IDLE),
    *TOGGLE, (2, DOWN), (10, IDLE), *TOGGLE, (2, DOWN), (10, IDLE), *TOGGLE,
    (2, B), (45, IDLE), (2, B), (45, IDLE),
    # Return to the bedside table.
    (30, UP), (8, IDLE), (22, LEFT), (8, IDLE), (4, UP), (8, IDLE),
)


def check_transfer(image: Path, gci: Path) -> Path:
    """Run both CLI directions and require the entire private card to survive."""
    original = image.read_bytes()
    root = Path(__file__).resolve().parents[2]
    copy = gci.with_suffix(".imported")
    for action, source, target in (("export", image, gci), ("import", gci, copy)):
        subprocess.run([sys.executable, "-B", "-m", "native.diary", action, source.resolve(), target.resolve()],
                       cwd=root, check=True)
    if image.read_bytes() != original or (copy / image.name).read_bytes() != original:
        sys.exit(f"The diary changed while transferring {gci.name}")
    return copy


def verify(executable: str, disc: str, path: Path, card: Path) -> None:
    first = Path(__file__).with_name("continue.tape").read_text()
    second = runs(LOAD_SECOND)
    with tempfile.TemporaryDirectory() as work:
        copy = Path(work)
        image = copy / "GYWEE9.awlcard"
        shutil.copyfile(card / image.name, image)
        path.write_text(first + runs(CREATE_SECOND))
        check_frames(replay_card(executable, disc, path, copy), {
            1385: dict(scene=6, diary_slot=0, guide=1, rumble=0, stereo=1, ticks=182120),
            1884: dict(scene=31, pressed=256),
            2156: dict(scene=6, diary_slot=1, ticks=183140),
            2255: dict(scene=6, events=0, ticks=184500),
        })
        path.write_text(second + runs(SETTINGS + SAVE))
        check_frames(replay_card(executable, disc, path, copy), {
            1400: dict(scene=6, diary_slot=1, ticks=183140),
            1841: dict(stereo=0, guide=1, rumble=0),
            2029: dict(stereo=0, guide=0, rumble=0),
            2217: dict(stereo=0, guide=0, rumble=1),
            2960: dict(scene=31, diary_slot=1, pressed=256),
            3212: dict(scene=6, diary_slot=1, ticks=188200),
            3311: dict(scene=6, events=0, ticks=189560),
        })
        saved = image.read_bytes()
        check_transfer(image, copy / "both-slots.gci")
        # The console stores audio independently of the per-entry gameplay settings.
        path.write_text(second + runs(CANCEL_OVERWRITE))
        check_frames(replay_card(executable, disc, path, copy), {
            1400: dict(scene=6, diary_slot=1, ticks=188200, guide=0, rumble=1, stereo=0),
            1481: dict(scene=6, events=0, ticks=189200),
            1969: dict(scene=31, diary_slot=1, pressed=256),
            2409: dict(scene=6, ticks=189220),
            2525: dict(scene=6, events=0, ticks=190920),
        })
        if image.read_bytes() != saved:
            sys.exit("Declining an overwrite changed the saved card image")
        path.write_text(first)
        check_frames(replay_card(executable, disc, path, copy), {
            1385: dict(scene=6, diary_slot=0, ticks=182120, guide=1, rumble=0, stereo=0),
            1466: dict(scene=6, events=0, ticks=183120),
        })
        if image.read_bytes() != saved:
            sys.exit("Loading the diary changed the saved card image")
