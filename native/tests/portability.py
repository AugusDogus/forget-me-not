"""Compare the same new farm, planted crop and reload across native builds."""

import argparse
import hashlib
import tempfile
from pathlib import Path

import field
import morning
from new_game import check_frames, replay_card
from pad import runs


def fingerprints(name: str, trace: str, card: bytes) -> str:
    # --trace uses one line per update. Normalize Windows newlines only.
    lines = [line for line in trace.splitlines() if line.startswith("frame=")]
    if name == "morning":
        check_frames(trace, {
            14420: dict(scene=31, next=-2),
            14523: dict(scene=6, room=3, ticks=183540),
        })
    elif name == "farm":
        field.verify(trace)
    elif name == "reload":
        field.verify_reload(trace)
    else:
        raise ValueError(f"Unknown farm replay {name}")

    # sdk/card_image.h stores a wall-clock time after the eight-byte magic,
    # 32-byte filename and four-byte length of the only file on a fresh card.
    if not card.startswith(b"AWLCARD\x01bokujyoA.dat\0") or len(card) != 490448:
        raise ValueError(f"Expected a new GYWEE9 diary after {name}")
    frames = hashlib.sha256(("\n".join(lines) + "\n").encode()).hexdigest()
    saved = hashlib.sha256(card[:44] + card[48:]).hexdigest()
    return f"{name} {len(lines)} frames {frames}\n{name} card {saved}"


def run(player: str, disc: str, root: Path) -> None:
    profile = root / "card"
    image = profile / "GYWEE9.awlcard"
    tape = root / "input.tape"
    original = b""
    for name, route in (
        ("morning", morning.tape()),
        ("farm", field.tape() + runs(field.RETURN_TO_DIARY + morning.SAVE)),
        ("reload", Path(__file__).with_name("continue.tape").read_text()),
    ):
        tape.write_text(route)
        trace = replay_card(player, disc, tape, profile)
        saved = image.read_bytes()
        if name == "reload" and saved != original:
            raise SystemExit("Reloading the planted crop changed the saved card")
        print(fingerprints(name, trace, saved), flush=True)
        original = saved


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("player")
    parser.add_argument("disc")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as work:
        run(args.player, args.disc, Path(work))
