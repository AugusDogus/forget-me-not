"""Reach the first dialogue with an empty slot, a new card and an existing file."""

import subprocess
import sys
import tempfile
from pathlib import Path

from pad import A, IDLE, UP, runs

# Frame numbers and script positions from native/reference/capture.py --opening.
# The long capture starts pressing A again on frame 1772. Here we wait at the dialogue.
SCENES = {1: (41, -1), 1013: (42, -1), 1137: (43, -1), 1440: (0, -1),
          1441: (2, -1), 1442: (4, 1)}
REQUESTS = {1012: 42, 1136: 43, 1439: 0, 1440: 2, 1441: 4}
PRESSES = {1125: 256, 1254: 256, 1334: 256, 1394: 65536, 1414: 256}
SCRIPT = {1441: 24, 1442: 41, 1595: 53, 1656: 62}


def verify(trace: str) -> None:
    count = elapsed = 0
    scene = mode = pc = -1
    for line in trace.splitlines():
        if not line.startswith("frame="):
            continue
        count += 1
        actual = dict(pair.split("=") for pair in line.split())
        scene, mode = SCENES.get(count, (scene, mode))
        interval = 2 if scene in (0, 2, 4, 42) else 1
        elapsed += 33 if interval == 2 else 16
        expected = dict(frame=count, scene=scene, mode=mode, next=REQUESTS.get(count, -1),
                        events=2048, elapsed_ms=elapsed, interval=interval, pressed=PRESSES.get(count, 0))
        if count >= 1441:
            pc = SCRIPT.get(count, pc)
            expected.update(event=1, trigger=12, state=1, pc=pc, status=1, ticks=396000, room=3,
                            message=42 if count >= 1657 else -1, reply=446 if count >= 1657 else -1)
        for field, value in expected.items():
            if actual.get(field) != str(value):
                sys.exit(f"Frame {count}: expected {field}={value}, got {actual.get(field)}")
    if count != 1800:
        sys.exit(f"Expected 1800 completed frames, got {count}")


def replay_card(executable: str, disc: str, tape: Path, card: Path | None) -> str:
    slot = ["--card", card] if card is not None else []
    result = subprocess.run([executable, "--iso", disc, "--headless", "--trace",
                             *slot, "--replay", tape], text=True, stdout=subprocess.PIPE)
    if result.returncode:
        sys.exit(f"Launcher exited with {result.returncode}. Last output:\n{result.stdout[-800:]}")
    return result.stdout


def replay(executable: str, disc: str, tape: Path) -> str:
    with tempfile.TemporaryDirectory() as card:
        return replay_card(executable, disc, tape, Path(card))


def check_frames(trace: str, checks: dict[int, dict[str, int | float]]) -> None:
    expected_frames = max(checks)
    index = 0
    for line in trace.splitlines():
        if not line.startswith("frame="):
            continue
        index += 1
        if not line.startswith(f"frame={index} "):
            sys.exit(f"Expected frame {index}, got {line.split(maxsplit=1)[0]}")
        if index not in checks:
            continue
        fields = dict(pair.split("=") for pair in line.split())
        for name, value in checks[index].items():
            if fields.get(name) != str(value):
                sys.exit(f"Frame {index} expected {name}={value}, got {fields.get(name)}")
    if index != expected_frames:
        sys.exit(f"Expected {expected_frames} completed frames, got {index}")


def check_slot(executable: str, disc: str) -> None:
    with tempfile.TemporaryDirectory() as work:
        path = Path(work) / "start.tape"
        card = Path(work) / "card"
        image = card / "GYWEE9.awlcard"
        start = ((1124, IDLE), (2, A))

        def beach(slot: Path | None, frame: int, end: int) -> None:
            check_frames(replay_card(executable, disc, path, slot), {
                frame - 1: dict(message=-1),
                frame: dict(scene=4, message=42, reply=446),
                end: dict(scene=4, message=42, reply=446),
            })

        # Agree to play without a card.
        path.write_text(runs(start + ((64, IDLE), (2, A), (13, IDLE), (2, UP),
                                      (1, IDLE), (2, A), (290, IDLE))))
        beach(None, 1452, 1500)
        # Agree to create the game's file, then select New Game on the same card.
        path.write_text(runs(start + ((127, IDLE), (2, A), (58, IDLE), (2, UP),
                                      (18, IDLE), (2, A), (295, IDLE))))
        beach(card, 1587, 1630)
        saved = image.read_bytes()
        path.write_text(runs(start + ((374, IDLE),)))
        beach(card, 1402, 1500)
        if not saved or image.read_bytes() != saved:
            sys.exit("Starting New Game changed the existing card file")


if __name__ == "__main__":
    verify(replay(sys.argv[1], sys.argv[2], Path(__file__).with_name("new-game.tape")))
    check_slot(sys.argv[1], sys.argv[2])
