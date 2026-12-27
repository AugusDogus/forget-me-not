"""Run the windowed launcher under Xvfb with an SDL virtual controller."""

import os
import subprocess
import sys
import tempfile
from pathlib import Path


def verify(tape: Path, replay: bool) -> None:
    runs = []
    count = 0
    for line in tape.read_text().splitlines():
        if line.startswith("#"):
            continue
        duration, buttons, *axes = line.split()
        count += int(duration)
        if len(axes) != 6 or any(map(float, axes)):
            sys.exit(f"Unexpected stick or trigger input in {tape.name}: {line}")
        if int(buttons, 0):
            runs.append((int(duration), int(buttons, 0)))
    if count >= 1800:
        sys.exit("Closing the window from options did not quit the game")
    # Z (or eight taped D-pad frames), Space, West, Shift, rebound V, South,
    # Y, the new controller's East and ordinary Enter. Neither Enter nor
    # Start used to resume after a disconnect should reach the recording.
    expected = [(8, 2) if replay else (1, 0x10)]
    expected += [(1, button) for button in (0x100, 0x400, 0x200, 0x100, 0x100, 0x800, 0x200, 0x1000)]
    if runs != expected:
        sys.exit(f"{tape.name} expected {expected}, got {runs}\n{tape.read_text()}")


def run(root: Path, replay: bool) -> None:
    xvfb, binary, iso = (Path(arg).resolve() for arg in sys.argv[1:])
    env = {key: os.environ[key] for key in ("LD_LIBRARY_PATH", "VK_DRIVER_FILES", "VK_ICD_FILENAMES",
                                           "ASAN_OPTIONS", "UBSAN_OPTIONS", "LP_NUM_THREADS") if key in os.environ}
    for name in ("HOME", "XDG_RUNTIME_DIR", "XDG_DATA_HOME", "XDG_CACHE_HOME", "XDG_CONFIG_HOME", "TMPDIR"):
        directory = root / name
        directory.mkdir(mode=0o700, exist_ok=True)
        env[name] = str(directory)
    env.update(PATH=f"{xvfb.parent}:{os.environ['PATH']}", AWL_TEST_VIRTUAL_DISPLAY="1",
               SDL_VIDEO_DRIVER="x11", SDL_AUDIO_DRIVER="dummy", SDL_JOYSTICK_HIDAPI="0",
               SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT="0xface/0xcafe")

    card = root / "card"
    card.mkdir(exist_ok=True)
    settings = card / "settings.ini"
    record = root / ("take-over.tape" if replay else "play.tape")
    args = [xvfb, "-a", "-s", "-screen 0 1280x800x24", binary, "--iso", iso,
            "--card", card, "--record", record, "--frames", "1800"]
    if replay:
        # A replay must use defaults even with an explicit card and live handoff.
        env["AWL_TEST_REPLAY"] = "1"
        original = settings.read_bytes()
        tape = root / "short.tape"
        tape.write_text("8 0x2 0 0 0 0 0 0\n")
        args += ["--replay", tape, "--take-over"]
    else:
        settings.write_text("effects = 73\n")
    subprocess.run(args, cwd=root, env=env, check=True)
    verify(record, replay)
    if replay:
        if settings.read_bytes() != original:
            sys.exit("Windowed replay wrote personal settings")
    else:
        text = settings.read_text()
        for value in ("master = 95", "effects = 73", "key_a = V"):
            if value not in text.splitlines():
                sys.exit(f"Missing {value!r} after closing options\n{text}")


with tempfile.TemporaryDirectory() as directory:
    run(Path(directory), replay=False)
    run(Path(directory), replay=True)
