"""Check disc lookup and launcher safety without starting the game."""

import os
import subprocess
import sys
import tempfile
from pathlib import Path


def reject(*options: str | Path, reason: str, window: bool = False, **env: str) -> None:
    mode = [] if window else ["--headless"]
    run = subprocess.run([sys.argv[1], *mode, "--iso", "missing.iso", *options],
                         capture_output=True, text=True, env={**os.environ, **env})
    if run.returncode != 1 or reason not in run.stderr:
        sys.exit(f"Expected {reason!r} for {options}, got {run.returncode} and {run.stderr!r}")


# A file manager can launch the game from the build directory or elsewhere.
# Use a short stand-in to stop before opening a window or writing any output.
with tempfile.TemporaryDirectory(dir=Path(sys.argv[1]).resolve().parent) as directory:
    root = Path(directory)
    binary = root / "build/linux/hmawl"
    binary.parent.mkdir(parents=True)
    binary.hardlink_to(Path(sys.argv[1]).resolve())
    disc = root / "orig/GYWEE9/game.iso"
    disc.parent.mkdir(parents=True)
    disc.write_bytes(b"test disc")
    for args, expected in (([], "got 9 bytes"), (["--iso", "other.iso"], "Cannot open ISO other.iso"),
                           (["--record", disc], "overwrite an input file")):
        run = subprocess.run([binary, "--headless", "--frames", "1", *args],
                             cwd=binary.parent, capture_output=True, text=True)
        if run.returncode != 1 or expected not in run.stderr:
            sys.exit(f"Disc lookup for {args} expected {expected!r}, got {run.stderr!r}")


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
        reject("--card", card, option, card / "settings.ini", reason="settings")
    if image.read_bytes() != b"original save":
        sys.exit("Rejected output modified the card")
    reject("--iso", image, "--record", symlink, reason="input file")
    reject("--replay", hardlink, "--record", image, reason="input file")
    reject("--record", hardlink, "--screenshot", image, reason="different files")
    reject("--frames", "0", reason="positive whole number")
    reject("--aspect", "16:8", reason="--aspect requires")
    for aspect in ("4:3", "16:9", "16:10", "21:9"):
        reject("--aspect", aspect, "--frames", "1", reason="Cannot open ISO")
    reject("--take-over", reason="requires --replay")
    reject("--fullscreen", reason="either --headless or --fullscreen")
    reject("--no-card", "--card", card, reason="either --card or --no-card")
    reject("--card", card, "--no-card", reason="either --card or --no-card")

    frames = card / "frames.txt"
    pngs = card / "capture"
    batch = ("--screenshots", pngs, "--capture-frames", frames)
    reject("--screenshots", pngs, reason="together")
    reject("--capture-frames", frames, reason="together")
    reject(*batch, "--screenshot", card / "frame.png", reason="either --screenshot")
    reject(*batch, reason="Cannot open capture list")
    for invalid in ("", "0\n", "2\n1\n", "1\n1\n", "2 3", "4294967296", "-1", "7\n\n"):
        frames.write_text(invalid)
        reject(*batch, reason="positive frame numbers")
    frames.write_bytes(b"1\r\n12\r\n")
    reject(*batch, "--frames", "11", reason="past the last frame")
    reject(*batch, "--record", frames, reason="input file")
    reject(*batch, "--record", pngs / "000012.png", reason="screenshot directory")
    if pngs.exists():
        sys.exit("Validating the capture list created a directory")
    pngs.mkdir()
    sentinel = pngs / "000001.png"
    sentinel.write_bytes(b"preserve")
    reject(*batch, reason="new directory")
    if sentinel.read_bytes() != b"preserve":
        sys.exit("An existing capture was overwritten")

    # Resolve the normal play directory before opening any outputs or the window.
    data = card / "data" / "forget-me-not"
    fallback = card / ".local/share/forget-me-not"
    reject("--record", data / image.name, reason="slot A", window=True, XDG_DATA_HOME=str(data.parent))
    for xdg in ("", "relative"):
        reject("--record", fallback / sound.name, reason="sound mode", window=True,
               HOME=directory, XDG_DATA_HOME=xdg)
    reject(reason="set HOME", window=True, HOME="", XDG_DATA_HOME="")
    # Test runs and scripted inputs must never implicitly use personal saves.
    reject("--frames", "1", reason="Cannot open ISO", HOME="", XDG_DATA_HOME="")
    reject("--no-card", "--record", image, "--screenshot", image, reason="different files",
           window=True, HOME="", XDG_DATA_HOME="")
    reject("--replay", symlink, "--record", image, reason="input file",
           window=True, HOME="", XDG_DATA_HOME="")
    if data.exists() or fallback.exists():
        sys.exit("Validating launcher arguments created a personal save directory")
