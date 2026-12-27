"""Check the widened camera against the original framing and opening replay."""

import argparse
import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

import opening

try:
    from PIL import Image, ImageChops, ImageStat
except ModuleNotFoundError:
    Image = None

# Logo, title, card prompt, white fade, beach dialogue and 3D name preview.
FRAMES = (201, 1111, 1300, 1510, 1751, 5310)
WIDTHS = {"4:3": 640, "16:9": 796, "16:10": 716, "21:9": 1046}


def check_frame(path: Path, original: Path, width: int, frame: int) -> None:
    with path.open("rb") as image:
        expected = b"\x89PNG\r\n\x1a\n\0\0\0\rIHDR" + struct.pack(">II", width, 448)
        if image.read(len(expected)) != expected:
            sys.exit(f"Expected a {width}x448 PNG at {path}")
    if width == 640 or Image is None:
        return
    with Image.open(path) as wide:
        if frame == opening.FRAMES:
            # The player has moved to the right wall. The original camera
            # limits expose a wedge of the clear color beyond the bookshelf.
            corner = wide.crop((width - 24, 424, width, 448)).convert("L")
            if ImageStat.Stat(corner).stddev[0] < 2:
                sys.exit(f"{path} shows the empty space outside the farmhouse")
            return
        margin = (width - 640) // 2
        center = wide.crop((margin, 0, width - margin, 448))
        with Image.open(original) as reference:
            difference = ImageChops.difference(reference, center)
        if max(ImageStat.Stat(difference).mean) > 2:
            sys.exit(f"{path} changed the framing of the original 640x448 image")
        for side in (0, width - margin):
            edge = wide.crop((side, 0, side + margin, 448)).convert("L")
            low, high = edge.getextrema()
            if frame == 1510 and low < 130:
                sys.exit(f"{path} left part of the scene outside the white fade")
            if frame == 1751 and high - low < 50:
                sys.exit(f"{path} did not extend the beach into both margins")


def run(executable: str, disc: str, root: Path, aurora: bool) -> None:
    tape = root / "opening.tape"
    tape.write_text(opening.tape())
    if aurora and Image is None:
        print("Install Pillow to check image content as well as dimensions.", file=sys.stderr)
    for aspect, width in WIDTHS.items():
        if not aurora and aspect != "16:9":
            continue
        frames = FRAMES if aspect in ("4:3", "16:9") else FRAMES[:-1]
        if aspect == "16:9":
            frames += (opening.FRAMES,)
        output = root / f"画面 {width}"
        command = [executable, "--iso", disc, "--headless", "--replay", tape,
                   "--card", root / f"card-{width}", "--aspect", aspect]
        if aurora:
            captures = root / "frames.txt"
            captures.write_text("".join(f"{frame}\n" for frame in frames))
            command.extend(["--screenshots", output, "--capture-frames", captures])
        command.extend(["--trace"] if aspect == "16:9" else ["--frames", str(frames[-1])])
        result = subprocess.run(command, stdout=subprocess.PIPE, text=True, check=True,
                                env={**os.environ, "XDG_CACHE_HOME": str(root / "cache")})
        # Drawing more scenery must not advance the simulation's random generator.
        if aspect == "16:9":
            opening.verify(result.stdout)
        if aurora:
            for frame in frames:
                name = f"{frame:06d}.png"
                check_frame(output / name, root / "画面 640" / name, width, frame)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable")
    parser.add_argument("disc")
    parser.add_argument("--aurora", action="store_true")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as work:
        run(args.executable, args.disc, Path(work), args.aurora)
