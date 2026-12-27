"""Time offscreen Aurora replays on Linux with fresh and reused shader caches.

    python3 native/tests/performance.py build/linux/hmawl orig/GYWEE9/game.iso

The first frame includes process startup and disc verification. Each sample
times the arrival of a flushed --trace line from the uncapped game. These
include scheduling jitter. The benchmark leaves the OS file cache alone.
"""

import argparse
import os
import shutil
import statistics
import subprocess
import tempfile
import time
from pathlib import Path

import field
import morning


def profile(root: Path) -> dict[str, str]:
    env = {key: os.environ[key] for key in ("PATH", "LD_LIBRARY_PATH", "VK_DRIVER_FILES",
                                           "VK_ICD_FILENAMES") if key in os.environ}
    for name in ("HOME", "XDG_RUNTIME_DIR", "XDG_DATA_HOME", "XDG_CACHE_HOME",
                 "XDG_CONFIG_HOME", "TMPDIR"):
        folder = root / name
        folder.mkdir(mode=0o700, parents=True)
        env[name] = str(folder)
    env.update(SDL_AUDIO_DRIVER="dummy", SDL_VIDEO_DRIVER="dummy")
    return env


def measure(command: list[str | Path], env: dict[str, str], last: int,
            windows: list[tuple[str, int, int, int]]) -> None:
    # Index samples by game frame. Startup is the time from launch to frame one.
    times = [time.perf_counter()]
    scenes = [-1]
    with subprocess.Popen([*command, "--trace", "--frames", str(last)], env=env,
                          stdout=subprocess.PIPE) as proc:
        assert proc.stdout is not None
        for line in proc.stdout:
            if not line.startswith(b"frame="):
                continue
            times.append(time.perf_counter())
            frame, _, scene, _ = line.split(maxsplit=3)
            if frame != f"frame={len(scenes)}".encode():
                raise SystemExit(f"Expected frame {len(scenes)}, received {frame!r}")
            scenes.append(int(scene.removeprefix(b"scene=")))
    if proc.returncode or len(scenes) != last + 1:
        raise SystemExit(f"Replay exited with {proc.returncode} after {len(scenes) - 1}/{last} frames")

    gaps = [0.0] + [(b - a) * 1000 for a, b in zip(times, times[1:])]
    slowest = max(range(2, last + 1), key=gaps.__getitem__)
    print(f"  first frame {gaps[1]:.0f} ms, slowest {gaps[slowest]:.1f} ms at frame {slowest}, "
          f"{sum(gap > 100 for gap in gaps[2:])} gaps over 100 ms")
    for name, scene, start, end in windows:
        if set(scenes[start:end + 1]) != {scene}:
            raise SystemExit(f"{name} expected scene {scene} at frames {start} to {end}")
        entry = start
        while scenes[entry - 1] == scene:
            entry -= 1
        samples = gaps[start:end + 1]
        p95 = statistics.quantiles(samples, n=100, method="inclusive")[94]
        print(f"  {name:8} {start}-{end}  {1000 / statistics.mean(samples):6.1f} fps  "
              f"p95 {p95:5.1f} ms  max {max(samples):6.1f} ms  entry {gaps[entry]:6.1f} ms")


def run(root: Path, game: Path, disc: Path, prepare: Path) -> None:
    # Generate a first-morning save outside every measured profile.
    opening = root / "morning.tape"
    opening.write_text(morning.tape())
    slot = root / "seed"
    subprocess.run([prepare, "--iso", disc, "--headless", "--card", slot, "--replay", opening],
                   env=profile(root / "setup"), check=True)
    farm = root / "field.tape"
    farm.write_text(field.tape())
    for aspect in ("4:3", "16:9"):
        for route, last, windows in (
            (opening, 2600, [("title", 42, 1030, 1124), ("opening", 4, 1800, 2600)]),
            (farm, 4232, [("menu", 26, 2100, 2376), ("field", 4, 3740, 4232)]),
        ):
            work = root / aspect / route.stem
            env = profile(work)
            for phase in ("cold", "warm"):
                card = work / phase
                if route == farm:
                    shutil.copytree(slot, card)
                print(aspect, route.stem, phase, f"(one-minute load {os.getloadavg()[0]:.1f})", flush=True)
                measure([game, "--iso", disc, "--headless", "--aspect", aspect,
                         "--card", card, "--replay", route], env, last, windows)
                if not any((work / "XDG_CACHE_HOME" / "hmawl").glob("*/pipeline_cache.db")):
                    raise SystemExit("No graphics cache was written. Use a build with AWL_AURORA=ON.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("game", type=Path)
    parser.add_argument("disc", type=Path)
    parser.add_argument("--prepare-with", type=Path,
                        help="Use a renderer-free hmawl for the setup replay")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as work:
        game = args.game.resolve()
        run(Path(work), game, args.disc.resolve(), (args.prepare_with or game).resolve())
