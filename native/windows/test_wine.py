"""Run the packaged Windows player against the existing GameCube replay checks."""

import argparse
import os
import shutil
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BUILD = ROOT / "build/windows"


def check(disc: Path, work: Path) -> None:
    archive = BUILD / "Forget-Me-Not-windows-x86_64.zip"
    if not archive.is_file():
        sys.exit(f"Missing {archive}. Run ./build-windows.sh before checking the package.")
    for command in ("wine", "wineserver", "Xvfb"):
        if not shutil.which(command):
            sys.exit(f"Missing {command}. Install Wine and Xvfb before checking the package.")
    with zipfile.ZipFile(archive) as bundle:
        bundle.extractall(work)
    player = work / "Forget-Me-Not/hmawl.exe"
    # Wait for the Windows exit code. Wine sometimes signals its Unix
    # launcher during teardown even when the guest returned success.
    wrapper = work / "play"
    wrapper.write_text('#!/bin/sh\nexec wine start /wait /b /exec "Z:$AWL_PLAYER" "$@"\n')
    wrapper.chmod(0o700)

    # Use a new prefix, virtual display and temporary cards. Even a failed
    # launch must not create a desktop shortcut or touch the player's saves.
    (work / "prefix").mkdir(mode=0o700)
    env = os.environ.copy()
    for key in ("DISPLAY", "WAYLAND_DISPLAY", "DBUS_SESSION_BUS_ADDRESS", "XAUTHORITY"):
        env.pop(key, None)
    env.update(HOME=str(work), XDG_DATA_HOME=str(work / "share"), XDG_CONFIG_HOME=str(work / "config"),
               XDG_CACHE_HOME=str(work / "cache"), XDG_RUNTIME_DIR=str(work), TMPDIR=str(work),
               WINEPREFIX=str(work / "prefix"), WINEDEBUG="-all,err+module", AWL_PLAYER=str(player),
               WINEDLLOVERRIDES="winemenubuilder.exe,mscoree,mshtml,winepulse.drv,winealsa.drv,winebus.sys=d",
               SDL_AUDIO_DRIVER="dummy", SDL_JOYSTICK_HIDAPI="0", SDL_JOYSTICK_WGI="0",
               SDL_JOYSTICK_DIRECTINPUT="0", SDL_JOYSTICK_RAWINPUT="0", SDL_XINPUT_ENABLED="0")
    with subprocess.Popen(["Xvfb", "-displayfd", "1", "-nolisten", "tcp", "-noreset"],
                          stdout=subprocess.PIPE, text=True, env=env) as server:
        try:
            display = server.stdout.readline().strip()
            if not display.isdecimal():
                sys.exit("Xvfb could not start a private display. Check its diagnostics above.")
            env["DISPLAY"] = f":{display}"
            # Keep the private server alive across the multiple launch/exit
            # cycles used by the memory card test.
            subprocess.run(["wineserver", "-p"], env=env, check=True)
            for case in ("new_game", "opening", "attract"):
                print(f"Checking {case} with Wine", flush=True)
                subprocess.run([sys.executable, "-B", ROOT / f"native/tests/{case}.py", wrapper, disc],
                               env=env, cwd=work, check=True, timeout=600)
        finally:
            try:
                subprocess.run(["wineserver", "-k"], env=env)
            finally:
                server.terminate()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disc", type=Path, nargs="?", default=ROOT / "orig/GYWEE9/game.iso")
    args = parser.parse_args()
    if not args.disc.is_file():
        sys.exit(f"Missing {args.disc}. Pass a US revision 0 ISO or RVZ to test the Windows player.")
    with tempfile.TemporaryDirectory(prefix="awl-wine-") as name:
        check(args.disc.resolve(strict=True), Path(name).resolve())
    print("Windows new game, opening and title movie checks passed.")
