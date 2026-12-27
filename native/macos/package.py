#!/usr/bin/env python3
"""Assemble a local, ad hoc signed app from one or two playable Mac builds."""

import argparse
import plistlib
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

APP = "Forget-Me-Not.app"
APPLE = sys.platform == "darwin"
LIPO = "lipo" if APPLE else "llvm-lipo"
OTOOL = "otool" if APPLE else "llvm-otool"
STRIP = "strip" if APPLE else "llvm-strip"


def output(*args: str | Path) -> str:
    return subprocess.check_output(args, text=True)


def libraries(binary: Path) -> set[str]:
    """Only system libraries and the replaceable movie decoders may be loaded."""
    bundled: set[str] = set()
    for line in output(OTOOL, "-arch", "all", "-L", binary).splitlines():
        if not line.startswith(("\t", " ")):
            continue
        name = line.strip().split(" (compatibility version")[0]
        if name.startswith(("/System/Library/", "/usr/lib/")):
            continue
        if not re.fullmatch(r"@rpath/libav(codec|util)\.[0-9]+\.dylib", name):
            raise SystemExit(f"{binary.name} needs {name}. Rebuild without external libraries.")
        bundled.add(Path(name).name)
    return bundled


def sign(app: Path, frameworks: Path) -> None:
    if APPLE:
        for path in [*sorted(frameworks.iterdir()), app]:
            subprocess.run(["codesign", "--force", "--sign", "-", path], check=True)
        subprocess.run(["codesign", "--verify", "--strict", "--deep", app], check=True)
    else:
        # Do not load signing identities or profiles from the host.
        subprocess.run(["rcodesign", "-C", "/dev/null", "sign", app], check=True)


def package(builds: list[Path]) -> Path:
    primary = builds[0]
    bundle_dir = primary if len(builds) == 1 else primary.parent / "mac-universal"
    bundle_dir.mkdir(exist_ok=True)
    plist = primary / "Info.plist"
    executable = plistlib.loads(plist.read_bytes())["CFBundleExecutable"]
    expected = set(output(LIPO, "-archs", primary / executable).split()) if len(builds) == 1 else {"arm64", "x86_64"}
    dylibs = libraries(primary / executable)
    if len(dylibs) != 2 or {lib.split(".")[0] for lib in dylibs} != {"libavcodec", "libavutil"}:
        raise SystemExit(f"Expected both FFmpeg libraries in {primary / executable}. Rebuild the player.")
    for build in builds:
        launcher = build / executable
        if "@executable_path/../Frameworks" not in output(OTOOL, "-l", launcher):
            raise SystemExit(f"{launcher} cannot locate its bundled FFmpeg libraries. Check CMAKE_INSTALL_RPATH.")
    with tempfile.TemporaryDirectory(dir=bundle_dir) as tmp:
        app = Path(tmp) / APP
        contents = app / "Contents"
        frameworks = contents / "Frameworks"
        frameworks.mkdir(parents=True)
        (contents / "MacOS").mkdir()
        shutil.copyfile(plist, contents / "Info.plist")
        subprocess.run(["cmake", "--install", primary, "--component", "MacResources",
                        "--prefix", contents / "Resources"], check=True)
        for name in [executable, *sorted(dylibs)]:
            dest = (contents / "MacOS" if name == executable else frameworks) / name
            if len(builds) == 1:
                shutil.copy(primary / name, dest)
            else:
                subprocess.run([LIPO, "-create", *(build / name for build in builds), "-output", dest], check=True)
            # Mach-O debug maps contain absolute object paths, including libnod.a.
            # Strip only the staged copies and keep their external symbols.
            subprocess.run([STRIP, "-S", dest], check=True)
            if set(output(LIPO, "-archs", dest).split()) != expected:
                raise SystemExit(f"{dest.name} has the wrong architectures. Expected {sorted(expected)}.")
            if missing := libraries(dest) - dylibs:
                raise SystemExit(f"{dest.name} needs additional libraries: {sorted(missing)}")
        sign(app, frameworks)
        final = bundle_dir / APP
        previous = Path(tmp) / "previous.app"
        if final.exists():
            final.rename(previous)
        try:
            app.rename(final)
        except OSError:
            if previous.exists():
                previous.rename(final)
            raise
    return final


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("second_arch", type=Path, nargs="?")
    args = parser.parse_args()
    print(package([path.resolve() for path in (args.build, args.second_arch) if path]))
