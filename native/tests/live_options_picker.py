"""Check SDL's real Zenity file dialog, selection persistence and cancel on private X11."""

import os
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

from live_options import skip, virtual_display


def picker(command: list[str | Path], *, select: bool) -> None:
    def windows() -> list[str]:
        result = subprocess.run(["xdotool", "search", "--onlyvisible", "--class", "zenity"],
                                capture_output=True, text=True, timeout=5)
        return result.stdout.splitlines()

    process = subprocess.Popen(command)
    try:
        deadline = time.monotonic() + 30
        while not (visible := windows()):
            if process.poll() is not None or time.monotonic() > deadline:
                sys.exit(f"No file chooser appeared for {command}")
            time.sleep(0.1)
        window = visible[-1]
        subprocess.run(["xdotool", "windowfocus", "--sync", window], check=True, timeout=5)
        # The private home contains a single image. Use GTK shortcuts so
        # this works without a window manager or screen-coordinate clicks.
        key = "alt+Home" if select else "Escape"
        subprocess.run(["xdotool", "key", key], check=True, timeout=5)
        if select:
            # Wait for GTK to list and select the file before accepting it.
            while window in windows():
                if time.monotonic() > deadline:
                    sys.exit("Zenity did not accept the disc in the temporary home directory")
                time.sleep(1)
                if window in windows():
                    subprocess.run(["xdotool", "key", "Return"], check=True, timeout=5)
        if process.wait(timeout=90):
            sys.exit(f"Launcher exited {process.returncode} after the file chooser for {command}")
    finally:
        if process.poll() is None:
            process.kill()
            process.wait()


def check_dialog(source: Path) -> None:
    root = Path.cwd()
    # Do not send X events if invoked directly on a player's desktop.
    if (os.environ.get("AWL_TEST_VIRTUAL_DISPLAY") != "1" or
            not Path(os.environ.get("XAUTHORITY", "")).is_relative_to(root / "TMPDIR") or
            Path.home() != root / "HOME"):
        sys.exit("Run the picker through CTest to start its private display.")
    image = Path.home() / "Test disc.iso"
    image.symlink_to(source)
    binary = root / "hmawl"
    card = root / "card"
    saved = card / "disc.path"
    picker([binary], select=False)
    if (root / "XDG_DATA_HOME/forget-me-not/disc.path").exists():
        sys.exit("Cancelling first launch remembered a disc")
    picker([binary, "--card", card, "--choose-disc", "--frames", "3"], select=True)
    original = saved.read_bytes()
    if original != (str(image) + "\n").encode():
        sys.exit("The picker did not remember the selected absolute path with spaces")
    picker([binary, "--card", card, "--choose-disc"], select=False)
    if saved.read_bytes() != original:
        sys.exit("Cancelling the picker changed the previous selection")
    # The frame limit prevents another interactive picker from hiding a failed restore.
    subprocess.run([binary, "--card", card, "--frames", "3"], check=True, timeout=90)


def main() -> None:
    xvfb, binary, disc = (Path(path).resolve() for path in sys.argv[1:])
    # Keep the executable away from the project's automatically detected ISO.
    with tempfile.TemporaryDirectory(dir="/tmp") as work:
        root = Path(work)
        shutil.copy2(binary, root / "hmawl")
        if not os.access(root / "hmawl", os.X_OK):
            skip("The temporary filesystem does not permit running the isolated launcher.")
        for module in binary.parent.glob("libwlp*.so"):
            shutil.copy2(module, root)
        virtual_display(root, xvfb, [sys.executable, "-B", Path(__file__).resolve(), "--inside", disc], picker=True)


if __name__ == "__main__":
    if sys.argv[1:2] == ["--inside"]:
        check_dialog(Path(sys.argv[2]))
    else:
        main()
