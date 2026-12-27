#!/usr/bin/env python3
"""Build a portable Linux x86-64 archive, or package an existing local build."""

import argparse
import os
import platform
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

import sysroot

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE.parent / "tools"))
import pipelines

OUTPUT = ROOT / "build"
APP = "Forget-Me-Not"
DESKTOP_ID = "org.forget-me-not.hmawl"
CODECS = {"libavcodec.so.63", "libavutil.so.61"}
SCENES = ("libwlp0.so", "libwlp1.so", "libwlp2.so")
GLIBC = {"libc.so.6", "libm.so.6", "libpthread.so.0", "libdl.so.2", "librt.so.1", "ld-linux-x86-64.so.2"}
LOCAL_LIBS = {
    "libSDL3.so.0", "libpng16.so.16", "libsqlite3.so.0", "libzstd.so.1", "libz.so.1", "libfreetype.so.6",
    "libgcc_s.so.1", "libstdc++.so.6", "ld-linux-aarch64.so.1",
}
NOTICES = {
    "aurora": "LICENSE", "abseil-cpp": "LICENSE", "fmt": "LICENSE", "imgui": "LICENSE.txt",
    "nlohmann_json": "LICENSE.MIT", "tracy": "LICENSE", "xxhash": "LICENSE",
}


def output(*args: str | Path) -> str:
    return subprocess.check_output(args, text=True, env={**os.environ, "LC_ALL": "C"})


def portable_build(build: Path) -> None:
    if platform.system() != "Linux" or platform.machine() != "x86_64":
        raise SystemExit("The portable build requires Linux x86-64. Pass an existing build for a local archive.")
    jobs = os.environ.get("JOBS", "2")
    if not jobs.isdecimal() or int(jobs) < 1:
        raise SystemExit("Set JOBS to a positive number of parallel build jobs.")
    root = sysroot.prepare(build.parent)
    subprocess.run(["cmake", "-S", ROOT, "-B", build, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release",
                    f"-DCMAKE_TOOLCHAIN_FILE={HERE / 'toolchain.cmake'}", f"-DAWL_LINUX_SYSROOT={root}",
                    f"-DAWL_LINUX_JOBS={jobs}", "-DAWL_AURORA=ON", "-DBUILD_TESTING=OFF"], check=True)
    subprocess.run(["cmake", "--build", build, "--target", "hmawl", "-j", jobs], check=True)


def check_sdl(base: Path) -> None:
    # SDL silently disables backends when their development files are missing.
    configs = (base / "sdl-build").glob("include*/build_config/SDL_build_config.h")
    settings = "\n".join(path.read_text() for path in configs)
    for backend in ("VIDEO_DRIVER_WAYLAND_DYNAMIC", "VIDEO_DRIVER_X11_DYNAMIC", "VIDEO_VULKAN",
                    "AUDIO_DRIVER_PIPEWIRE_DYNAMIC", "AUDIO_DRIVER_PULSEAUDIO_DYNAMIC", "AUDIO_DRIVER_ALSA_DYNAMIC",
                    "UDEV_DYNAMIC"):
        if f"#define SDL_{backend} " not in settings:
            raise SystemExit(f"SDL lacks {backend}. Check the Linux sysroot and SDL configuration.")


def portable_notices(build: Path, folder: Path, nod: bool) -> None:
    subprocess.run(["cmake", "--install", build, "--prefix", folder, "--component", "LinuxNotices"], check=True)
    required = ["SDL/LICENSE.txt", "Freetype/FTL.TXT", "GCC/COPYING.RUNTIME", "FFmpeg/COPYING.LGPLv2.1",
                "ZLIB/LICENSE.md", "PNG/LICENSE", "zstd/LICENSE", "Dawn/LICENSE"]
    required.extend(f"{package}/{name}" for package, name in NOTICES.items())
    if nod:
        required.append("nod/LICENSE-MIT")
    for name in required:
        if not (folder / "licenses" / name).is_file():
            raise SystemExit(f"Missing notice {name}. Restore the original dependencies and reconfigure the build.")


def local_notices(build: Path, cache: dict[str, str], codecs: Path, folder: Path) -> None:
    def copy(source: Path, name: str) -> None:
        target = folder / name
        if not source.is_file():
            raise SystemExit(f"Missing notice {source}. Restore the original dependencies and try again.")
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, target)

    for name in ("LICENSE", "THIRD_PARTY.md"):
        copy(ROOT / name, name)
    for name in ("LICENSE", "LICENSE.MD", "THIRD_PARTY_NOTICES.md"):
        for path in (ROOT / "libs").glob(f"*/{name}"):
            copy(path, f"licenses/{path.parent.name}/{name}")
    base = Path(cache.get("FETCHCONTENT_BASE_DIR", build / "_deps"))
    for package, name in NOTICES.items():
        source = cache.get("FETCHCONTENT_SOURCE_DIR_" + package.upper())
        directory = Path(source) if source else base / f"{package}-src"
        copy(directory / name, f"licenses/{package}/{name}")
    copy(codecs / "Dawn/LICENSE", "licenses/Dawn/LICENSE")
    if cache.get("AWL_NOD") == "ON":
        copy(ROOT / "native/nod-LICENSE", "licenses/nod/LICENSE-MIT")
    for name in ("COPYING.LGPLv2.1", "LICENSE.md"):
        copy(codecs / "decoder/src" / name, "licenses/FFmpeg/" + name)
    copy(ROOT / "native/ffmpeg.cmake", "licenses/FFmpeg/ffmpeg.cmake")


def dependencies(binary: Path) -> set[str]:
    return set(output("patchelf", "--print-needed", binary).splitlines())


def runtime(build: Path, libraries: Path, folder: Path, portable: bool) -> str:
    # Do not collect transitive libraries from the host. In particular, a
    # distribution's FFmpeg can link dozens of unrelated optional codecs.
    files = [(build / name, folder / name) for name in ("hmawl", *SCENES)]
    (folder / "lib").mkdir()
    files += [(libraries / name, folder / "lib" / name) for name in sorted(CODECS)]
    allowed = GLIBC | CODECS | {"libwlp2.so"}
    if not portable:
        allowed.update(LOCAL_LIBS)
    versions = []
    for source, target in files:
        subprocess.run(["llvm-strip", "--strip-all", "-o", target, source], check=True)
        if missing := dependencies(target) - allowed:
            raise SystemExit(f"{target.name} needs {sorted(missing)}. Check the runtime and notices.")
        versions.extend(output("readelf", "--version-info", target).split())
        if target.name == "hmawl":
            subprocess.run(["patchelf", "--set-rpath", "$ORIGIN/lib", target], check=True)
        elif target.name in CODECS:
            subprocess.run(["patchelf", "--set-rpath", "$ORIGIN", target], check=True)
        elif target.name in SCENES[:2] and output("patchelf", "--print-rpath", target).strip() != "$ORIGIN":
            raise SystemExit(f"{target.name} cannot find libwlp2.so beside it. Rebuild the scene modules.")
    linked = output("ldd", "-r", folder / "hmawl")
    if "not found" in linked or "undefined symbol" in linked:
        raise SystemExit(f"The staged player cannot load its libraries.\n{linked}")
    for name in CODECS:
        if f"{name} => {folder / 'lib' / name} " not in linked:
            raise SystemExit(f"The staged player did not load its packaged {name}. Check LD_LIBRARY_PATH.")

    # Scene modules import game and renderer functions from the executable.
    # Check the stripped player's exports, including functions from archives.
    modules = output("ldd", "-r", *(folder / name for name in SCENES))
    if "not found" in modules:
        raise SystemExit("A staged scene library is missing a dependency. Check the library paths.")
    symbols = output("llvm-nm", "--dynamic", "--defined-only", "--format=posix", folder / "hmawl")
    exports = {line.split()[0] for line in symbols.splitlines() if line}
    missing = set(re.findall(r"undefined symbol: (\S+)", modules)) - exports
    if missing:
        raise SystemExit(f"The player lacks {len(missing)} scene exports, including {sorted(missing)[:5]}. "
                         "Check the executable's linker flags and scene export list.")

    def version(abi: str) -> tuple[int, ...]:
        matches = [v for v in versions if re.fullmatch(rf"{abi}_[0-9.]+", v)]
        if not matches:
            raise SystemExit(f"No {abi} versions found. Check the ELF toolchain.")
        return max(tuple(map(int, v.split("_")[1].split("."))) for v in matches)

    glibc = version("GLIBC")
    libc = ".".join(map(str, glibc))
    if portable:
        if glibc > (2, 28):
            raise SystemExit(f"Player needs glibc {libc}. Rebuild against the 2.28 sysroot.")
        return ("Use glibc 2.28 or newer and a Vulkan graphics driver. SDL3, the C++\n"
                "runtime, image and cache libraries are included.")
    libstdcpp = ".".join(map(str, version("GLIBCXX")))
    return ("Use a Vulkan driver and a Linux distribution providing SDL3, FreeType,\n"
            f"libpng, zlib, SQLite, zstd, glibc (GLIBC_{libc}) and libstdc++\n"
            f"(GLIBCXX_{libstdcpp}).")


def check(archive: Path, disc: Path, baseline: Path | None) -> None:
    tests = ROOT / "native/tests"
    sys.path.insert(0, str(tests))
    import new_game

    # Exercise disc discovery and module loading from an unrelated directory,
    # with no user settings, saves or pre-existing shader cache.
    print("Checking the extracted Linux player with the new-game replay.", flush=True)
    with tempfile.TemporaryDirectory(prefix="Forget Me Not ") as tmp:
        work = Path(tmp)
        subprocess.run(["tar", "-xzf", archive, "-C", work], check=True)
        player = work / APP / "hmawl"
        image = player.with_name("game.iso")
        subprocess.run(["cp", "--dereference", "--reflink=auto", "--", disc, image], check=True)
        image.chmod(0o444)
        env = {name: os.environ[name] for name in ("PATH", "VK_DRIVER_FILES", "VK_ICD_FILENAMES", "LP_NUM_THREADS")
               if name in os.environ}
        env.update(HOME=tmp, XDG_CACHE_HOME=tmp, XDG_DATA_HOME=tmp, XDG_CONFIG_HOME=tmp, XDG_RUNTIME_DIR=tmp,
                   TMPDIR=tmp, SDL_AUDIO_DRIVER="dummy", SDL_VIDEO_DRIVER="dummy", LD_BIND_NOW="1")
        if baseline:
            # Resolve every startup symbol with the actual 2.28 loader before
            # using the host's graphics driver for the offscreen replay.
            libc = baseline / "usr/lib64"
            subprocess.run([libc / "ld-linux-x86-64.so.2", "--inhibit-cache", "--library-path", libc,
                            player, "--help"], cwd=work, env=env, check=True, stdout=subprocess.DEVNULL)
        result = subprocess.run([player, "--headless", "--trace", "--card", work / "card",
                                 "--replay", tests / "new-game.tape"],
                                cwd=work, env=env, text=True, stdout=subprocess.PIPE)
        if result.returncode:
            raise SystemExit(f"Extracted player exited with {result.returncode}. "
                             "Check the disc and driver diagnostics above.")
        new_game.verify(result.stdout)
        print("The extracted player found game.iso and reached the first beach dialogue.")


def package(build: Path, disc: Path | None) -> Path:
    cache_file = build / "CMakeCache.txt"
    if not cache_file.is_file() or not all((build / name).is_file() for name in ("hmawl", *SCENES)):
        raise SystemExit(f"Missing player or scene modules in {build}. Run ./build-linux.sh first.")
    cache = dict(re.findall(r"^([\w-]+):\w+=(.*)$", cache_file.read_text(), re.M))
    if cache.get("AWL_AURORA") != "ON" or cache.get("AWL_SANITIZE") == "ON":
        raise SystemExit("Use a playable Linux build with AWL_AURORA enabled and AWL_SANITIZE disabled.")
    if not cache.get("AURORA_DAWN_REF"):
        raise SystemExit("Missing Dawn revision in the build cache. Run ./build-linux.sh before packaging.")
    if not CODECS <= dependencies(build / "hmawl"):
        raise SystemExit("This package requires FFmpeg 9. Rebuild with libavcodec 63 and libavutil 61.")
    arch = platform.machine()
    archive = OUTPUT / f"{APP}-linux-{arch}.tar.gz"
    baseline = Path(cache["AWL_LINUX_SYSROOT"]) if cache.get("AWL_LINUX_SYSROOT") else None
    nod = cache.get("AWL_NOD") == "ON"
    with tempfile.TemporaryDirectory(dir=OUTPUT) as tmp:
        folder = Path(tmp) / APP
        folder.mkdir()
        pipelines.stage(build, folder)
        shutil.copy(HERE / "desktop/AppRun", folder / "AppRun")
        (folder / "AppRun").chmod(0o755)
        shutil.copyfile(HERE / f"desktop/{DESKTOP_ID}.desktop", folder / f"{DESKTOP_ID}.desktop")
        shutil.copyfile(ROOT / "assets/Forget-Me-Not.png", folder / f"{DESKTOP_ID}-32.png")
        shutil.copyfile(ROOT / "assets/Forget-Me-Not-256.png", folder / f"{DESKTOP_ID}.png")
        if baseline:
            check_sdl(Path(cache.get("FETCHCONTENT_BASE_DIR", build / "_deps")))
            portable_notices(build, folder, nod)
            libraries = build
        else:
            codecs = OUTPUT / f"{build.name}-package"
            subprocess.run(["cmake", "-S", HERE, "-B", codecs, "-G", "Ninja",
                            f"-DAURORA_DAWN_REF={cache['AURORA_DAWN_REF']}"], check=True)
            subprocess.run(["cmake", "--build", codecs, "-j2"], check=True)
            local_notices(build, cache, codecs, folder)
            libraries = codecs / "ffmpeg/lib"
        requirements = runtime(build, libraries, folder, portable=baseline is not None)
        images = "game.iso or game.rvz" if nod else "game.iso"
        readme = (HERE / "README.txt.in").read_text().format(arch=arch, images=images, requirements=requirements)
        (folder / "README.txt").write_text(readme)
        staged = Path(tmp) / archive.name
        subprocess.run(["tar", "--sort=name", "--mtime=@0", "--owner=0", "--group=0", "--numeric-owner",
                        "--mode=u+rwX,go+rX,go-w",
                        "-czf", staged, APP], cwd=tmp, check=True)
        if disc:
            check(staged, disc, baseline)
        staged.replace(archive)
    return archive


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path, nargs="?", help="package an existing build without rebuilding it")
    parser.add_argument("--check", type=Path, metavar="game.iso",
                        help="verify the extracted game offscreen with a private read-only ISO copy")
    args = parser.parse_args()
    if args.check and not args.check.is_file():
        parser.error(f"Cannot read {args.check}. Provide a US revision 0 ISO.")
    try:
        build = args.build.resolve() if args.build else OUTPUT / "linux-portable"
        if not args.build:
            portable_build(build)
        result = package(build, args.check)
    except (OSError, subprocess.CalledProcessError) as error:
        raise SystemExit(f"Could not package the Linux player. {error}") from error
    print(f"Built {result} ({result.stat().st_size / 1e6:.1f} MB)")
