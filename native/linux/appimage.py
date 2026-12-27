#!/usr/bin/env python3
"""Turn the portable Linux x86-64 player archive into a sibling AppImage."""

import argparse
import hashlib
import os
import shutil
import subprocess
import sys
import tarfile
import tempfile
import urllib.request
from pathlib import Path

HERE = Path(__file__).resolve().parent
BUILD = HERE.parents[1] / "build"
ID = "org.forget-me-not.hmawl"
REQUIRED = {
    "AppRun", f"{ID}.desktop", f"{ID}.png", f"{ID}-32.png", "hmawl", "libwlp0.so", "libwlp1.so", "libwlp2.so",
    "lib/libavcodec.so.63", "lib/libavutil.so.61", "initial_pipeline_cache.db",
    "LICENSE", "README.txt", "THIRD_PARTY.md", "licenses/GCC/COPYING.RUNTIME", "licenses/FFmpeg/COPYING.LGPLv2.1",
}
# Jibolba's tools/package_linux.sh uses the same self-extracting runtime and SquashFS writer.
RUNTIME = ("uruntime-0.8.5",
           "https://github.com/VHSgunzo/uruntime/releases/download/v0.8.5/uruntime-appimage-squashfs-lite-x86_64",
           "95fcae18298788ee08e8fc29c4e33ac85dcd2b01fb631dda33d60b8ab8e5b4a5")
PACKER = ("appimagetool-1.9.1",
          "https://github.com/AppImage/appimagetool/releases/download/1.9.1/appimagetool-x86_64.AppImage",
          "ed4ce84f0d9caff66f50bcca6ff6f35aae54ce8135408b3fa33abfc3cb384eb0")


def tool(cache: Path, pin: tuple[str, str, str]) -> bytes:
    name, url, digest = pin
    path = cache / name
    cached = path.is_file()
    if cached:
        data = path.read_bytes()
    else:
        print(f"Downloading {url}", flush=True)
        with urllib.request.urlopen(url, timeout=120) as response:
            data = response.read()
    if hashlib.sha256(data).hexdigest() != digest:
        raise SystemExit(f"Checksum failed for {path if cached else url}. Verify the download before retrying.")
    if not cached:
        cache.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=cache) as tmp:
            copy = Path(tmp) / name
            copy.write_bytes(data)
            copy.replace(path)
    return data


def stage(archive: Path, work: Path) -> Path:
    folder = work / "Forget-Me-Not"
    with tarfile.open(archive, "r:gz") as bundle:
        files = {}
        for member in bundle:
            if member.isdir():
                continue
            name = member.name.removeprefix("Forget-Me-Not/")
            if (name == member.name or not member.isfile() or ".." in Path(name).parts or name in files
                    or (name not in REQUIRED and not name.startswith("licenses/"))):
                raise SystemExit(f"Unexpected archive entry {member.name}. Rebuild with tools/package-linux.")
            files[name] = member
        if missing := REQUIRED - files.keys():
            raise SystemExit(f"Missing {sorted(missing)} in {archive}. Rebuild with tools/package-linux.")
        # Copy only regular files, without inheriting archive owners, links or special permissions.
        for name, member in files.items():
            dest = folder / name
            dest.parent.mkdir(parents=True, exist_ok=True)
            with bundle.extractfile(member) as source, dest.open("xb") as output:
                shutil.copyfileobj(source, output)
            dest.chmod(0o755 if member.mode & 0o111 else 0o644)

    with (folder / "hmawl").open("rb") as player:
        header = player.read(20)
    if not header.startswith(b"\x7fELF\x02\x01") or header[18:20] != b"\x3e\x00":
        raise SystemExit("The AppImage runtime requires a Linux x86-64 player. Rebuild with tools/package-linux.")
    for name in ("AppRun", "hmawl"):
        if not os.access(folder / name, os.X_OK):
            raise SystemExit(f"{name} is not executable in {archive}. Rebuild with tools/package-linux.")
    (folder / ".DirIcon").symlink_to(f"{ID}.png")
    license_dir = folder / "licenses/uruntime"
    license_dir.mkdir()
    shutil.copyfile(HERE / "appimage-uruntime.LICENSE", license_dir / "LICENSE")
    return folder


def check(image: Path, disc: Path) -> None:
    tests = HERE.parent / "tests"
    sys.path.insert(0, str(tests))
    import new_game

    # The nearest build/ directory keeps the development disc lookup inside this
    # fixture. Only a lookup next to the AppImage can find the private ISO.
    with tempfile.TemporaryDirectory(dir=image.parent) as tmp:
        work = Path(tmp) / "build"
        folder = work / "Ferme à Zoë"
        folder.mkdir(parents=True)
        launcher = folder / image.name
        shutil.copy(image, launcher)
        copy = folder / "game.iso"
        subprocess.run(["cp", "--dereference", "--reflink=auto", "--", disc, copy], check=True)
        copy.chmod(0o444)
        env = {key: os.environ[key] for key in ("PATH", "VK_DRIVER_FILES", "VK_ICD_FILENAMES", "LP_NUM_THREADS")
               if key in os.environ}
        env.update(HOME=tmp, XDG_DATA_HOME=tmp, XDG_CACHE_HOME=tmp, XDG_CONFIG_HOME=tmp, XDG_RUNTIME_DIR=tmp,
                   TMPDIR=str(work), APPIMAGE_EXTRACT_AND_RUN="1", REUSE_CHECK_DELAY="0",
                   SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy", LD_BIND_NOW="1")
        result = subprocess.run([launcher, "--headless", "--trace", "--card", work / "card",
                                 "--replay", tests / "new-game.tape"], env=env, cwd=work, check=True,
                                text=True, stdout=subprocess.PIPE)
        new_game.verify(result.stdout)
        print("The AppImage found the adjacent game.iso and reached the first beach dialogue.")


def package(archive: Path, cache: Path, disc: Path | None) -> Path:
    if not archive.name.endswith(".tar.gz") or not archive.is_file():
        raise SystemExit(f"Expected the portable .tar.gz archive at {archive}. Run tools/package-linux first.")
    output = archive.with_name(archive.name.removesuffix(".tar.gz") + ".AppImage")
    with tempfile.TemporaryDirectory(dir=archive.parent) as tmp:
        work = Path(tmp)
        folder = stage(archive, work)
        runtime = tool(cache, RUNTIME)
        pack = shutil.which("mksquashfs")
        if not pack:
            helper = work / "appimagetool"
            helper.write_bytes(tool(cache, PACKER))
            helper.chmod(0o755)
            subprocess.run([helper, "--appimage-extract", "usr/bin/mksquashfs"], cwd=work, check=True)
            pack = work / "squashfs-root/usr/bin/mksquashfs"
        squash = work / "payload"
        subprocess.run([pack, folder, squash, "-processors", "1", "-comp", "zstd", "-Xcompression-level", "19",
                        "-noappend", "-no-progress", "-quiet", "-all-root", "-no-xattrs"],
                       env={**os.environ, "SOURCE_DATE_EPOCH": "0"}, check=True)
        image = work / output.name
        with image.open("xb") as destination, squash.open("rb") as payload:
            destination.write(runtime)
            shutil.copyfileobj(payload, destination)
        image.chmod(0o755)
        if disc:
            check(image, disc)
        image.replace(output)
    return output


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", nargs="?", type=Path, default=BUILD / "Forget-Me-Not-linux-x86_64.tar.gz")
    parser.add_argument("--tools", type=Path, default=BUILD / "appimage-tools", help="verified tool cache")
    parser.add_argument("--check", type=Path, metavar="game.iso", help="replay the opening with a private ISO copy")
    args = parser.parse_args()
    if args.check and not args.check.is_file():
        parser.error(f"Cannot read {args.check}. Provide a US revision 0 ISO.")
    try:
        result = package(args.archive.resolve(), args.tools.resolve(), args.check.resolve() if args.check else None)
    except (OSError, subprocess.CalledProcessError, tarfile.TarError) as error:
        raise SystemExit(f"Could not package the AppImage. {error}") from error
    print(f"Built {result} ({result.stat().st_size / 1e6:.1f} MB)")
