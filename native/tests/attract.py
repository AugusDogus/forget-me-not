"""Let the title demo finish, interrupt its next playback and enter the card menu."""

import sys
from pathlib import Path

from new_game import check_frames, replay


if __name__ == "__main__":
    trace = replay(sys.argv[1], sys.argv[2], Path(__file__).with_name("attract.tape"))
    check_frames(trace, {
        # The title idles for 2700 updates. The demo plays 1648 frames at half the VI rate.
        1013: dict(scene=42, interval=2),
        3732: dict(scene=42, next=46),
        3733: dict(scene=46, interval=1),
        7049: dict(scene=46, next=42, buttons=0),
        7050: dict(scene=42, interval=2),
        # Repeat in the same process to exercise movie cleanup and reinitialization.
        9769: dict(scene=42, next=46),
        9770: dict(scene=46, interval=1),
        10140: dict(scene=46, pressed=256),
        10160: dict(scene=46, next=42),
        10161: dict(scene=42, interval=2),
        10340: dict(scene=42, pressed=256),
        10351: dict(scene=42, next=43),
        10352: dict(scene=43, interval=1),
    })
