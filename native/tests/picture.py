"""Exercise enhanced drawing without changing a game tick or the flat logo."""

import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

from new_game import verify

LOGO = 201
BEACH = (1611, 1752)
SAMPLES = (LOGO, *BEACH)
HEADER = b"\x89PNG\r\n\x1a\n\0\0\0\rIHDR" + struct.pack(">II", 1592, 896)


def check(game: str, disc: str, root: Path) -> None:
    frames = root / "frames.txt"
    frames.write_text("".join(f"{frame}\n" for frame in SAMPLES))

    def replay(name: str, *flags: str) -> str:
        directory = root / name
        result = subprocess.run(
            [game, "--iso", disc, "--headless", "--replay", Path(__file__).with_name("new-game.tape"),
             "--card", root / (name + "-card"), "--aspect", "16:9", "--resolution", "2",
             "--trace", "--screenshots", directory, "--capture-frames", frames, *flags],
            env={**os.environ, "XDG_CACHE_HOME": str(root / "cache")}, stdout=subprocess.PIPE,
            text=True, check=True)
        verify(result.stdout)
        for frame in SAMPLES:
            with (directory / f"{frame:06}.png").open("rb") as png:
                if png.read(len(HEADER)) != HEADER:
                    sys.exit(f"{name} lost the 2x widescreen resolution at frame {frame}")
        return result.stdout

    baseline = replay("original")
    modes = {"lit": ["--pixel-lighting"], "filtered": ["--filtering"],
             "all": ["--pixel-lighting", "--filtering", "--interpolate"]}
    for name, flags in modes.items():
        if replay(name, *flags) != baseline:
            sys.exit(f"{name} changed the gameplay trace")
    for frame in SAMPLES:
        images = {(root / name / f"{frame:06}.png").read_bytes() for name in ("original", *modes)}
        if frame == LOGO and len(images) != 1:
            sys.exit("A display effect changed the startup logo")
        if frame in BEACH and len(images) != 4:
            sys.exit(f"Expected four distinct lighting and filtering combinations at frame {frame}")
    if not (root / "all" / f"{BEACH[0]:06}.mid.png").is_file() or (root / "all" / f"{LOGO:06}.mid.png").exists():
        sys.exit("Enhanced widescreen motion should interpolate the waves and leave the logo alone")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as work:
        check(sys.argv[1], sys.argv[2], Path(work))
