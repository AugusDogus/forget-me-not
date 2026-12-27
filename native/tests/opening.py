"""Replay the full introduction through the first two movements in the house."""

import itertools
import sys
import tempfile
from pathlib import Path

from new_game import replay

# PADRead frames from native.reference.capture --opening. The game changes its
# polling interval in menus and loses polls while loading a scene.
CONFIRM = (
    (1772, 5262), (5273, 5473), (5479, 6979), (6995, 7185), (7203, 7403),
    (7409, 7969), (7986, 8226), (8241, 8441), (8446, 8826), (8841, 9051),
    (9067, 9267), (9273, 9683), (9698, 9898), (9903, 10123), (10138, 10358),
    (10373, 10643), (10648, 10938), (10953, 11383), (11388, 11758),
    (11763, 12453), (12461, 13401),
)
FRAMES = 13700


def tape(*, walk: bool = True) -> str:
    samples = ["0x0 0 0 0 0 0 0"] * FRAMES
    lines = Path(__file__).with_name("new-game.tape").read_text().splitlines()
    index = 0
    for line in lines[1:]:
        count, sample = line.split(" ", 1)
        samples[index:index + int(count)] = [sample] * int(count)
        index += int(count)
    confirm = "0x100 0 0 0 0 0 0"
    for first, last in CONFIRM:
        duration = 4 if first in (5273, 7203, 8241, 9067) else 2
        for frame in range(first, last + 1, duration * 5):
            samples[frame - 1:frame - 1 + duration] = [confirm] * duration
    samples[7978:7981] = [confirm] * 3
    samples[10363] = confirm
    if walk:
        samples[13525:13545] = ["0x0 1 0 0 0 0 0"] * 20
        samples[13555:13570] = ["0x0 0 -1 0 0 0 0"] * 15
    else:
        samples = samples[:13525]
    return lines[0] + "\n" + "".join(
        f"{len(list(group))} {sample}\n" for sample, group in itertools.groupby(samples))


# Each entry is the requested scene and interpreter PC at the end of a frame.
# 40 opens the name editor, -2 returns to the previous scene.
REQUESTS = {
    1012: (42, None), 1136: (43, None), 1439: (0, None), 1440: (2, None), 1441: (4, 24),
    5270: (40, 1437), 5477: (-2, 1437), 6985: (6, 2527), 6986: (6, 2563),
    7189: (40, 2666), 7407: (-2, 2666), 7980: (4, 2831), 7981: (4, 2856),
    8230: (40, 2926), 8445: (-2, 2926), 8834: (4, 3007), 9055: (40, 3149),
    9271: (-2, 3149), 9691: (4, 3359), 9902: (4, 3513), 10131: (4, 3677),
    10363: (4, 3896), 10646: (4, 4074), 10944: (4, 4265), 11385: (4, 4557),
    11761: (4, 4631), 12006: (4, 4709), 12007: (4, 4736), 13405: (6, 5284),
}
CHECKS = {
    # Match the random generator before and after the outdoor scene is reloaded.
    1442: dict(rng=3403828016),
    1657: dict(message=42, reply=446),
    5135: dict(message=35, reply=113),
    5270: dict(rng=1370118560),
    5478: dict(rng=1159666968),
    6986: dict(scene=6, mode=7, room=7),
    7981: dict(scene=4, mode=1, room=1, rng=2240976244),
    13404: dict(state=1, status=0, pc=5284),
    13405: dict(state=2, room=3, ticks=180020, rng=773635178),
    13406: dict(scene=6, mode=3, events=8448),
    13465: dict(events=1, ticks=180580),
    13527: dict(events=4, x=-0.970000088, z=-5.20006275),
    13557: dict(events=4, x=2.59975696, z=-5.21084261),
    FRAMES: dict(scene=6, mode=3, room=3, ticks=185280, elapsed_ms=415193, rng=3389862352,
                 events=0, x=2.59975696, y=0, z=-2.54084301),
}


def verify(trace: str) -> None:
    count = 0
    for line in trace.splitlines():
        if not line.startswith("frame="):
            continue
        count += 1
        actual = dict(pair.split("=") for pair in line.split())
        scene, pc = REQUESTS.get(count, (-1, None))
        expected = dict(frame=count, next=scene, **CHECKS.get(count, {}))
        if pc is not None:
            expected["pc"] = pc
        for name, value in expected.items():
            if actual.get(name) != str(value):
                sys.exit(f"Frame {count}: expected {name}={value}, got {actual.get(name)}")
    if count != FRAMES:
        sys.exit(f"Expected {FRAMES} completed frames, got {count}")


if __name__ == "__main__":
    if len(sys.argv) == 1:
        sys.stdout.write(tape())
    else:
        with tempfile.TemporaryDirectory() as work:
            path = Path(work) / "opening.tape"
            path.write_text(tape())
            verify(replay(sys.argv[1], sys.argv[2], path))
