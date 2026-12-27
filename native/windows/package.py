#!/usr/bin/env python3
"""Package a playable x64 build. Only bundle runtime files and notices."""

import argparse
import re
import shutil
import stat
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
if not __package__:  # build-windows.sh invokes this file directly.
    sys.path.insert(0, str(ROOT))
from native.tools import pipelines

# These runtime libraries come with Windows 10. A new dependency must be
# accounted for before shipping. Never grab arbitrary DLLs from the build.
SYSTEM = re.compile(
    r"(api-ms-win-(core|crt)-[a-z0-9-]+|advapi32|bcrypt|bcryptprimitives|cfgmgr32|combase|"
    r"crypt32|d3d11|d3d12|d3dcompiler_47|dbghelp|dwmapi|dxgi|gdi32|hid|imm32|kernel32|kernelbase|"
    r"msvcrt|ntdll|ole32|oleaut32|rpcrt4|secur32|setupapi|shcore|shell32|shlwapi|ucrtbase|user32|"
    r"userenv|uxtheme|version|winmm|ws2_32)\.dll"
)
FFMPEG = {"avcodec-63.dll", "avutil-61.dll"}
RUNTIME = FFMPEG | {"nod.dll"}
NOTICES = {
    "LICENSE", "THIRD_PARTY.md", "licenses/Dawn/LICENSE", "licenses/FFmpeg/COPYING.LGPLv2.1",
    "licenses/FFmpeg/LICENSE.md", "licenses/Freetype/FTL.TXT", "licenses/Freetype/LICENSE.TXT",
    "licenses/LLVM-MinGW/LICENSE.TXT", "licenses/PNG/LICENSE", "licenses/SDL/LICENSE.txt",
    "licenses/ZLIB/LICENSE.md", "licenses/abseil-cpp/LICENSE", "licenses/aurora/LICENSE",
    "licenses/bfbb/LICENSE", "licenses/bloodyroar/LICENSE", "licenses/doshin/LICENSE",
    "licenses/fmt/LICENSE", "licenses/fzero/LICENSE", "licenses/imgui/LICENSE.txt",
    "licenses/kar/LICENSE", "licenses/kar/THIRD_PARTY_NOTICES.md", "licenses/kero/LICENSE",
    "licenses/mkdd/LICENSE", "licenses/musyx/LICENSE", "licenses/nlohmann_json/LICENSE.MIT",
    "licenses/pikmin2/LICENSE.MD", "licenses/tracy/LICENSE", "licenses/ttyd/LICENSE",
    "licenses/xd/LICENSE", "licenses/xxhash/LICENSE", "licenses/zstd/LICENSE",
}
NOD_NOTICES = {"licenses/nod/LICENSE-MIT", "licenses/nod/LICENSE-APACHE"}
README = r"""Forget-Me-Not for Windows x64

Unzip the entire folder. Keep the DLLs and initial_pipeline_cache.db
next to hmawl.exe so the game can prepare graphics for your GPU.
Use your own US revision 0 disc image of Harvest Moon: A Wonderful Life
(GYWEE9). Place it beside hmawl.exe as {images}, or choose it at startup.

Run hmawl.exe --choose-disc to select a different image.

Double-click hmawl.exe. Use a gamepad or WASD to move, Space to confirm,
Shift to cancel and Enter for Start. Use Esc or Back + Start for options.
Under Display, choose widescreen, resolution, smooth motion, filtering
and lighting. F9 compares original and enhanced graphics. F11 or Alt+Enter
toggles fullscreen.

Save at the diary by the bed. Back up the file before updating the game.
Both diary entries are in %APPDATA%\forget-me-not\GYWEE9.awlcard.

This unsigned build requires Windows 10 or newer and a graphics driver
supporting Direct3D 12, Direct3D 11 or Vulkan.

The disc image is not included. The icon and trademarks belong to their
rights holders. See THIRD_PARTY.md and licenses for third-party terms.
The port is licensed under the GNU GPL v3.
FFmpeg uses the GNU LGPL v2.1 or later. Its DLLs may be replaced.
See https://ffmpeg.org/releases/ffmpeg-9.0.3.tar.xz for the FFmpeg sources.
"""


def runtime_dlls(build: Path, tools: Path) -> list[str]:
    """Walk PE imports, including the dependencies of each bundled library."""
    pending = ["hmawl.exe"]
    dlls: set[str] = set()
    while pending:
        name = pending.pop()
        if not (build / name).is_file():
            raise SystemExit(f"Missing {build / name}. Rebuild the Windows player before packaging.")
        result = subprocess.run([tools / "llvm-readobj", "--coff-imports", build / name],
                                check=True, text=True, stdout=subprocess.PIPE)
        if "Format: COFF-x86-64" not in result.stdout:
            raise SystemExit(f"{name} is not a Windows x64 binary. Check the build directory.")
        for dependency in re.findall(r"^  name: (\S+)", result.stdout.lower(), re.M):
            if SYSTEM.fullmatch(dependency) or dependency in dlls:
                continue
            if dependency not in RUNTIME:
                raise SystemExit(f"{name} needs {dependency}. Bundle its runtime and license before packaging.")
            pending.append(dependency)
            dlls.add(dependency)
    if not FFMPEG.issubset(dlls):
        raise SystemExit("Expected both FFmpeg DLLs. Check the movie decoder build before packaging.")
    return sorted(dlls)


def install_notices(build: Path, folder: Path, nod: bool) -> set[str]:
    subprocess.run(["cmake", "--install", build, "--prefix", folder, "--component", "WindowsNotices"],
                   check=True)
    expected = NOTICES | NOD_NOTICES if nod else NOTICES
    installed = set()
    for path in folder.rglob("*"):
        name = path.relative_to(folder).as_posix()
        info = path.lstat()
        if stat.S_ISDIR(info.st_mode):
            continue
        if name not in expected:
            raise SystemExit(f"Unexpected file {name}. Check the WindowsNotices install rules before packaging.")
        if not stat.S_ISREG(info.st_mode) or not info.st_size:
            raise SystemExit(f"Expected a nonempty regular file at {name}. Restore the dependency and rebuild.")
        installed.add(name)
    if missing := expected - installed:
        raise SystemExit(f"Missing Windows notices {sorted(missing)}. Restore the dependencies and reconfigure.")
    return expected


def package(build: Path) -> None:
    cache = (build / "CMakeCache.txt").read_text()
    mingw = re.search(r"^LLVM_MINGW:PATH=(.*)$", cache, re.M)
    if not mingw or "AWL_AURORA:BOOL=ON" not in cache:
        raise SystemExit("Run ./build-windows.sh to configure a playable LLVM-MinGW build.")
    tools = Path(mingw[1]) / "bin"
    dlls = runtime_dlls(build, tools)
    nod = "nod.dll" in dlls
    if ("AWL_NOD:BOOL=ON" in cache) != nod:
        raise SystemExit("The disc reader differs from the configured build. Rebuild hmawl before packaging.")
    archive = build / "Forget-Me-Not-windows-x86_64.zip"
    with tempfile.TemporaryDirectory(dir=build) as tmp:
        folder = Path(tmp) / "Forget-Me-Not"
        folder.mkdir()
        notices = install_notices(build, folder, nod)
        seed = pipelines.stage(build, folder)
        # Keep the console and symbols in the developer build for diagnostics.
        subprocess.run([tools / "llvm-objcopy", "--strip-all", "--subsystem=windows",
                        build / "hmawl.exe", folder / "hmawl.exe"], check=True)
        for name in dlls:
            shutil.copyfile(build / name, folder / name)
        images = "game.iso or game.rvz" if nod else "game.iso"
        (folder / "README.txt").write_text(README.format(images=images), encoding="utf-8", newline="\r\n")
        files = {"hmawl.exe", "README.txt", seed.name, *dlls, *notices}
        output = Path(tmp) / archive.name
        with zipfile.ZipFile(output, "x", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as bundle:
            for name in sorted(files):
                bundle.write(folder / name, f"{folder.name}/{name}")
        output.replace(archive)
    print(f"Built {archive} ({archive.stat().st_size / 1e6:.1f} MB)")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path, nargs="?", default=ROOT / "build/windows")
    package(parser.parse_args().build.resolve())
