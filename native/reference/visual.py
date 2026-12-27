"""Capture original GYWEE9 pictures in Dolphin and check an offscreen Aurora replay."""

import argparse
import subprocess
from dataclasses import dataclass
from pathlib import Path
from typing import TextIO

import numpy as np
from PIL import Image

from tools.setup_disc import ROOT, verify

from .capture import Route, capture, movie
from .compare import compare
from .dolphin import run
from .xfb import scanout


# Check a shared stretch once, then follow each branch from the point where
# its inputs diverge. The separate beach route is a quick cold-boot check.
BEACH = {3, 201, 451, 751, 1015, 1026, 1111, 1201, 1321, 1401, 1471, 1611, 1751}
CHECKPOINTS = {
    Route.FIELD: BEACH | {
        # Opening camera moves, dialogue, four names and the chapter cards.
        *range(1500, 6450, 75), *range(6525, 6825, 75), *range(6900, 10650, 75),
        *range(10725, 10950, 75), *range(11025, 13275, 75), 13350,
        5135, 5440, 5458, 7370, 7388, 8408, 8426, 9234, 9252,
        # Enter the house, start moving, leave for the shed.
        13465, 13525, 13536, 13550, 13568, 13590, *range(13700, 14100, 25),
        # Shelf, seed inspection, transfer, tool rack, hoe and watering can.
        *range(14125, 14950, 25), *range(14975, 16025, 50), 15152, 15192, 15641, 15681,
        # Refill, water, change tools, till and plant.
        *range(16050, 17251, 25), 16291, 16869, 17115, 17197, 17227, 17600,
    },
    Route.SHIPPING: {
        # Approach the barn, milk the cow and stow both bottles.
        14019, 14053, 14075, 14125, 14150, 14178, *range(14225, 14576, 25),
        14291, 14315, 14342, 14380, 14420, 14460, 14583, 14611, 14625, 14653,
        14675, 14725, 14771, *range(14800, 14976, 25),
        # The camera passes behind a building and trees on the way to the ledger.
        *range(15025, 15251, 25), 15300, 15350, 15400, 15425, 15450,
        # Day, season, total, dairy transfer and return to the stockroom.
        15500, 15575, 15725, 15750, 15800, 15850, 15900, 15975, 16025, 16050,
        *range(16075, 16401, 25), 16314, 16425, 16450, 16800,
    },
    Route.ORDERS: {
        # Animal Medicine, quantity, cost, confirmation and cancellation.
        15750, *range(15825, 16151, 25), 16064, 16119, 16200, 16275, 16350,
        16450, 16625, 16650, 16725, 16749, 16775, *range(16850, 16901, 25), 17300,
    },
    Route.STALL: {
        # Sheep list, stall plan, feed box, reservation and refund.
        15825, 15850, 15900, 15925, 15973, 16000, 16100, 16200, 16225, 16229,
        16250, 16275, 16314, 16325, 16350, 16400, 16525, 16875, 16964,
        16975, 17054, 17075, 17100, 17150, 17500,
    },
    Route.FARM: {
        # Meet Takakura, read his introduction and resume walking.
        13967, 13979, 13982, 14036, 14125, 14250, 14400, 14480,
        14550, 14700, 14832, 14850, 14894, 15000, 15200,
    },
    Route.SLEEP: {
        # Bedside choices, save prompt, dream and wake-up.
        13542, 13545, 13568, 13589, 13614, 13620, 13650, 13691, 13702,
        13715, 13790, 13800, 13899, 13950, 13978, 14243,
    },
    Route.BEACH: BEACH,
}


@dataclass(frozen=True)
class Difference:
    mean: float
    worst_tile: float
    outliers: float

    @property
    def matches(self) -> bool:
        return self.mean <= 3 and self.worst_tile <= 8.5 and self.outliers <= 1.5


def difference(reference: np.ndarray, native: np.ndarray) -> Difference:
    """Measure mean RGB error, its worst tile and the % of large deviations."""
    error = np.abs(reference.astype(np.int16) - native.astype(np.int16))
    # 8 by 7 tiles of 80 by 64 pixels cover the entire NTSC image including its edges.
    tiles = error.reshape(7, 64, 8, 80, 3).mean(axis=(1, 3, 4))
    return Difference(float(error.mean()), float(tiles.max()),
                      float((error.max(axis=2) > 32).mean() * 100))


def read_rgb(path: Path) -> np.ndarray:
    with Image.open(path) as image:
        if image.size != (640, 448):
            raise ValueError(f"{path} is {image.width}x{image.height}. Expected 640x448.")
        return np.asarray(image.convert("RGB"))


def record(route: Route, iso: Path, output: Path) -> None:
    output.mkdir(mode=0o700)
    with run(iso, movie(route), output) as debug:
        capture(debug, output, route, checkpoints=CHECKPOINTS[route])


def require_capture(route: Route, reference: Path) -> None:
    images = (f"{frame:06}.png" for frame in sorted(CHECKPOINTS[route]))
    for filename in ("trace.txt", "new-game.tape", *images):
        path = reference / filename
        if not path.is_file():
            raise ValueError(f"Missing {path}. Capture the {route.name.lower()} route in a fresh directory.")


def replay(route: Route, binary: Path, iso: Path, reference: Path, output: Path) -> None:
    output.mkdir(mode=0o700)
    frames = output / "frames.txt"
    frames.write_text("".join(f"{frame}\n" for frame in sorted(CHECKPOINTS[route])))
    # No desktop, live controls, audio device or personal card. Keep shader
    # caches local to this replay as well.
    env = dict(HOME=str(output), XDG_RUNTIME_DIR=str(output), PATH="/usr/bin:/bin",
               SDL_AUDIO_DRIVER="dummy", SDL_JOYSTICK_HIDAPI="0")
    command = [binary, "--iso", iso, "--headless", "--trace", "--card", output / "card",
               "--replay", reference / "new-game.tape", "--capture-frames", frames,
               "--screenshots", output / "frames"]
    trace = output / "native.log"
    errors = output / "stderr.log"
    with trace.open("wb") as log, errors.open("wb") as stderr:
        result = subprocess.run(command, env=env, cwd=output, stdout=log, stderr=stderr)
    if result.returncode:
        raise RuntimeError(f"{binary} exited with status {result.returncode}. See {errors}")
    print(compare(reference / "trace.txt", trace, expected_frames=route.value), flush=True)


def check(route: Route, reference: Path, output: Path, report: TextIO) -> int:
    failed = 0
    for frame in sorted(CHECKPOINTS[route]):
        filename = f"{frame:06}.png"
        expected = read_rgb(reference / filename)
        actual = scanout(read_rgb(output / "frames" / filename))
        result = difference(expected, actual)
        print(route.name.lower(), frame, "pass" if result.matches else "fail",
              f"{result.mean:.4f}", f"{result.worst_tile:.4f}", f"{result.outliers:.4f}",
              sep="\t", file=report)
        if not result.matches:
            failed += 1
            delta = np.abs(expected.astype(np.int16) - actual.astype(np.int16))
            strip = np.concatenate((expected, actual, np.minimum(delta * 6, 255)), axis=1)
            path = output / f"diff-{filename}"
            Image.fromarray(strip.astype(np.uint8)).save(path)
            print(f"Mismatch on frame {frame}. See {path}", flush=True)
    return failed


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="action", required=True)
    capture_cli = commands.add_parser("capture", help="record XFB images and pad inputs in Dolphin")
    check_cli = commands.add_parser("check", help="replay with Aurora and compare traces and pictures")
    names = {route.name.lower(): route for route in CHECKPOINTS}
    for command in (capture_cli, check_cli):
        command.add_argument("reference", type=Path, help="private Dolphin captures")
        command.add_argument("--iso", type=Path, default=ROOT / "orig/GYWEE9/game.iso")
        command.add_argument("--route", action="append", choices=names,
                             help="repeat for multiple routes, defaults to all except beach")
    check_cli.add_argument("output", type=Path, help="new directory for native images and results")
    check_cli.add_argument("--binary", type=Path, default=ROOT / "build/linux/hmawl")
    args = parser.parse_args()
    routes = ([names[name] for name in dict.fromkeys(args.route)] if args.route else
              [route for route in CHECKPOINTS if route is not Route.BEACH])
    reference = args.reference.resolve()
    iso = args.iso.resolve()
    try:
        if args.action == "capture":
            with iso.open("rb") as disc:
                verify(disc)
            reference.mkdir(mode=0o700, parents=True, exist_ok=True)
            for route in routes:
                directory = reference / route.name.lower()
                print(f"Capturing {len(CHECKPOINTS[route])} pictures in {directory}", flush=True)
                record(route, iso, directory)
            return
        for route in routes:
            require_capture(route, reference / route.name.lower())
        output = args.output.resolve()
        output.mkdir(mode=0o700, parents=True)
        failed = 0
        total = sum(len(CHECKPOINTS[route]) for route in routes)
        with (output / "results.tsv").open("w") as report:
            print("route\tframe\tresult\tmean_rgb_error\tmax_tile_error\toutliers_percent", file=report)
            for route in routes:
                name = route.name.lower()
                print(f"Replaying {name} for {route.value} frames", flush=True)
                replay(route, args.binary.resolve(), iso, reference / name, output / name)
                failed += check(route, reference / name, output / name, report)
                report.flush()
        print(f"Matched {total - failed} of {total} pictures. See {output / 'results.tsv'}")
        if failed:
            parser.exit(1)
    except (OSError, ValueError, RuntimeError, OverflowError) as error:
        parser.exit(1, f"Visual {args.action} failed. {error}\n")


if __name__ == "__main__":
    main()
