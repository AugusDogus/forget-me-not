"""Check launcher safety before opening a disc or any output file."""

import subprocess
import sys
import tempfile
from pathlib import Path


def reject(*options: str | Path, reason: str) -> None:
    run = subprocess.run([sys.argv[1], "--headless", "--iso", "missing.iso", *options],
                         capture_output=True, text=True)
    if run.returncode != 1 or reason not in run.stderr:
        sys.exit(f"Expected {reason!r} for {options}, got {run.returncode} and {run.stderr!r}")


with tempfile.TemporaryDirectory() as directory:
    card = Path(directory)
    image = card / "GYWEE9.awlcard"
    reject("--card", card, "--record", image, reason="slot A")
    if image.exists():
        sys.exit("Rejected recording created a card image")
    image.write_bytes(b"original save")
    symlink, hardlink = card / "symlink", card / "hardlink"
    symlink.symlink_to(image)
    hardlink.hardlink_to(image)
    sound = card / "GYWEE9.sound"
    for option in ("--record", "--screenshot"):
        for target in (image, symlink, hardlink):
            reject("--card", card, option, target, reason="slot A")
        reject("--card", card, option, sound, reason="sound mode")
    if image.read_bytes() != b"original save":
        sys.exit("Rejected output modified the card")
    reject("--iso", image, "--record", symlink, reason="input file")
    reject("--replay", hardlink, "--record", image, reason="input file")
    reject("--record", hardlink, "--screenshot", image, reason="different files")
    reject("--frames", "0", reason="positive whole number")
    reject("--take-over", reason="requires --replay")
