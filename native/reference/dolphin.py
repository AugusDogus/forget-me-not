"""Run a private Dolphin instance and observe its PowerPC debugger."""

import re
import socket
import subprocess
import tempfile
import time
from contextlib import contextmanager
from pathlib import Path


class Debugger:
    def __init__(self, connection: socket.socket, slot_a: Path):
        self.connection = connection
        self.slot_a = slot_a

    def _packet(self, command: str) -> str:
        data = command.encode("ascii")
        self.connection.sendall(b"$" + data + b"#%02x" % (sum(data) & 255))
        response = bytearray()
        while response[-3:-2] != b"#":
            block = self.connection.recv(16384)
            if not block:
                raise ConnectionError(f"Dolphin disconnected during {command}")
            response.extend(block)
            if response.startswith(b"-") or len(response) > 10000:
                raise ValueError(f"Dolphin rejected debugger command {command}")
        payload = response[2:-3]
        if not response.startswith(b"+$") or int(response[-2:], 16) != sum(payload) & 255:
            raise ValueError(f"Invalid debugger response to {command}")
        self.connection.sendall(b"+")
        return payload.decode("ascii")

    def watch(self, addresses: dict[int, str]) -> None:
        if not self._packet("?").startswith("T"):
            raise ValueError("Expected Dolphin to pause before starting the game")
        for address in addresses:
            if self._packet(f"Z0,{address:x},4") != "OK":
                raise ValueError(f"Could not set breakpoint at {address:08x}")

    def resume(self) -> tuple[int, int]:
        reply = self._packet("c")
        match = re.fullmatch(r"T0540:([0-9a-fA-F]{8});01:([0-9a-fA-F]{8});", reply)
        if not match:
            raise ValueError(f"Unexpected PowerPC stop reason {reply!r}")
        return int(match[1], 16), int(match[2], 16)

    def register(self, number: int) -> int:
        return int(self._packet(f"p{number:x}"), 16)

    def read(self, address: int, size: int) -> bytes:
        if not 0x80000000 <= address < address + size <= 0x81800000:
            raise ValueError(f"Read outside GameCube RAM at {address:08x} of {size} bytes")
        # Dolphin's 10,000 byte packet buffer includes framing and hex encoding.
        result = bytearray()
        for offset in range(0, size, 4096):
            count = min(4096, size - offset)
            data = self._packet(f"m{address + offset:x},{count:x}")
            if len(data) != count * 2:
                raise ValueError(f"Failed to read {count} bytes at {address + offset:08x}")
            result.extend(bytes.fromhex(data))
        return bytes(result)

    def word(self, address: int) -> int:
        return int.from_bytes(self.read(address, 4), "big")


def command(game: Path, home: Path) -> list[str]:
    # Expose only graphics devices. Input, audio, network, display sockets and
    # the user's configuration are outside the private desktop.
    args = ["bwrap", "--unshare-all", "--die-with-parent", "--ro-bind", "/", "/",
            "--dev", "/dev", "--proc", "/proc", "--tmpfs", "/run", "--tmpfs", "/home",
            "--tmpfs", "/tmp", "--perms", "1777", "--dir", "/tmp/.X11-unix"]
    for device in ("/dev/dri", "/dev/nvidia0", "/dev/nvidiactl", "/dev/nvidia-modeset",
                   "/dev/nvidia-uvm"):
        if Path(device).exists():
            args.extend(["--dev-bind", device, device])
    args.extend(["--bind", str(home), "/tmp/job", "--ro-bind", str(game), "/tmp/game.iso",
                 "--chdir", "/tmp/job", "gamescope", "--backend", "headless",
                 "-W", "640", "-H", "480", "-w", "640", "-h", "480", "--",
                 "dolphin-emu", "-b", "-u", "/tmp/job/user", "-v", "Vulkan",
                 "-e", "/tmp/game.iso", "-m", "/tmp/job/input.dtm"])
    for option in (
        "Dolphin.Interface.DebugModeEnabled=True", "Dolphin.General.GDBSocket=/tmp/job/debug",
        "Dolphin.Core.CPUThread=False", "Dolphin.Core.EmulationSpeed=0", "Dolphin.Core.FallbackRegion=1",
        "Dolphin.Core.GCIFolderAPathOverride=/tmp/job/slot-a/",
        "Dolphin.DSP.Backend=No Audio Output", "Dolphin.DSP.Muted=True",
        "Dolphin.DSP.DumpAudio=False", "Dolphin.DSP.Volume=0",
        "Graphics.Hacks.XFBToTextureEnable=False", "Graphics.Hacks.DeferEFBCopies=False",
    ):
        args.extend(["-C", option])
    return args


@contextmanager
def run(game: Path, movie: bytes, output: Path, *, gci: bytes | None = None):
    env = dict(HOME="/tmp/job", XDG_RUNTIME_DIR="/tmp/job", XDG_CONFIG_HOME="/tmp/job/conf",
               XDG_DATA_HOME="/tmp/job/data", XDG_CACHE_HOME="/tmp/job/cache",
               PATH="/usr/bin:/bin", LANG="C.UTF-8", SDL_AUDIO_DRIVER="dummy",
               SDL_JOYSTICK_HIDAPI="0", QT_QPA_PLATFORM="xcb")
    log = output / "dolphin.log"
    with tempfile.TemporaryDirectory(dir=output) as directory, log.open("wb") as stream:
        home = Path(directory)
        (home / "conf").mkdir()
        # Only this temporary copy is writable by Dolphin. Never mount the
        # supplied save or its parent directory into the private desktop.
        slot_a = home / "slot-a"
        slot_a.mkdir()
        if gci is not None:
            (slot_a / "GYWEE9.gci").write_bytes(gci)
        config = home / "user/Config"
        config.mkdir(parents=True)
        (config / "Dolphin.ini").write_text("[Analytics]\nPermissionAsked = True\nEnabled = False\n")
        (home / "input.dtm").write_bytes(movie)
        with subprocess.Popen(command(game, home), env=env, stdout=stream,
                              stderr=subprocess.STDOUT) as process, socket.socket(socket.AF_UNIX) as sock:
            try:
                deadline = time.monotonic() + 30
                while True:
                    if process.poll() is not None or time.monotonic() >= deadline:
                        raise RuntimeError(f"Could not start the Dolphin debugger. Check {log}")
                    try:
                        sock.connect(str(home / "debug"))
                        break
                    except (FileNotFoundError, ConnectionRefusedError):
                        time.sleep(0.05)
                sock.settimeout(30)
                yield Debugger(sock, slot_a)
            finally:
                process.terminate()
                process.wait(timeout=10)
