"""Compare original frames and halfway poses on the same opening replay."""

import os
import statistics
import subprocess
import sys
import tempfile
from pathlib import Path

from new_game import verify

try:
    from PIL import Image, ImageChops, ImageStat
except ModuleNotFoundError:
    Image = None


def picture(path: Path):
    with Image.open(path) as image:
        return image.convert("RGB")


def distance(left, right) -> float:
    return sum(ImageStat.Stat(ImageChops.difference(left, right)).mean)


def check_motion(folder: Path, frames: range) -> None:
    before, after = [], []
    for first, last in zip(frames, frames[1:]):
        a, b, c = (folder / f"{first:06}.png", folder / f"{last:06}.mid.png", folder / f"{last:06}.png")
        if not b.is_file():
            sys.exit(f"Missing midpoint between frames {first} and {last}")
        if b.read_bytes() in (a.read_bytes(), c.read_bytes()):
            sys.exit(f"Frame {last} repeated a neighbour instead of drawing a halfway pose")
        if Image is None:
            continue
        left, middle, right = map(picture, (a, b, c))
        separation = distance(left, right)
        if separation:
            before.append(distance(left, middle) / separation)
            after.append(distance(middle, right) / separation)
    if Image is None:
        return
    if not before:
        sys.exit(f"No motion in source images over {frames}")
    x = statistics.median(before)
    y = statistics.median(after)
    # Fine textures can change by more than half the full pixel difference
    # when the camera moves. Both steps should have similar magnitudes.
    if not (.45 <= x <= .90 and .45 <= y <= .90 and abs(x - y) <= .12):
        sys.exit(f"Uneven motion over {frames}: relative distances {x:.3f} and {y:.3f}")


def run(executable: str, disc: str, folder: Path) -> None:
    # Cover 60 Hz menus, a title camera pan, scene cuts and a static camera
    # where the two animated water layers supply nearly all the motion.
    cuts = (201, 1300, 1442, 1443)
    title = range(1100, 1113)
    beach = range(1610, 1619)
    frames = sorted((*cuts, *title, *beach))
    captures = folder / "captures.txt"
    captures.write_text("".join(f"{frame}\n" for frame in frames))

    def replay(output: Path, *options: str) -> str:
        result = subprocess.run(
            [executable, "--iso", disc, "--headless", "--trace", "--replay", Path(__file__).with_name("new-game.tape"),
             "--card", output.with_suffix(".card"), "--screenshots", output, "--capture-frames", captures, *options],
            env={**os.environ, "XDG_CACHE_HOME": str(folder / "cache")}, check=True, stdout=subprocess.PIPE, text=True)
        verify(result.stdout)
        return result.stdout

    original, smooth = folder / "original", folder / "smooth"
    if replay(original) != replay(smooth, "--interpolate"):
        sys.exit("Interpolation changed the game trace")
    if any(original.glob("*.mid.png")):
        sys.exit("The default run produced interpolated frames")
    for frame in frames:
        name = f"{frame:06}.png"
        if (original / name).read_bytes() != (smooth / name).read_bytes():
            sys.exit(f"Interpolation changed the original image at frame {frame}")
        if frame in cuts and (smooth / f"{frame:06}.mid.png").exists():
            sys.exit(f"Unexpected midpoint at frame {frame}")
    check_motion(smooth, title)
    check_motion(smooth, beach)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as work:
        run(sys.argv[1], sys.argv[2], Path(work))
