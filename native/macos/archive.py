"""Archive an existing signed Universal app without rebuilding or re-signing it."""

import argparse
import hashlib
import os
import plistlib
import re
import stat
import struct
import subprocess
import tempfile
import zipfile
from pathlib import Path
from xml.parsers.expat import ExpatError

from ..tools import pipelines
from .package import APP, APPLE, LIPO, OTOOL, libraries, output

ROOT = Path(__file__).resolve().parents[2]
ARCHIVE = "Forget-Me-Not-macos-universal.zip"
ARCHES = {"arm64", "x86_64"}
SEED = f"Resources/{pipelines.NAME}"
RESOURCES = {
    SEED, "Resources/Forget-Me-Not.icns", "Resources/LICENSE", "Resources/THIRD_PARTY.md",
    "Resources/licenses/Dawn/LICENSE", "Resources/licenses/FFmpeg/COPYING.LGPLv2.1",
    "Resources/licenses/FFmpeg/LICENSE.md",
}
NOTICES = re.compile(
    r"Resources/licenses/[\w+-]+/(?:LICENSE(?:[.-](?:TXT|MD|MIT))?|FTL\.TXT|THIRD_PARTY_NOTICES\.md)", re.I
)
MANIFEST = "_CodeSignature/CodeResources"
# Prebuilt Dawn and nod contain public CI source paths, even when archiving on that same runner.
PERSONAL = re.compile(rb"/home/|/Users/(?!runner/(?:work/dawn/dawn/|\.cargo/registry/src/))")
Snapshot = dict[str, tuple[int, bytes]]


def check_layout(app: Path) -> None:
    """Allow only the player, its decoders, startup pipelines, icon and notices."""
    contents = app / "Contents"
    for path in (app, contents, contents / "_CodeSignature"):
        if path.is_symlink() or not path.is_dir():
            raise SystemExit(f"Missing app directory {path}. Run tools/mac --universal first.")
    manifest = contents / MANIFEST
    if manifest.is_symlink() or not manifest.is_file():
        raise SystemExit(f"Missing signature at {manifest}. Rebuild the app before archiving.")
    signature = plistlib.loads(manifest.read_bytes())
    records = signature.get("files2") if isinstance(signature, dict) else None
    if not isinstance(records, dict) or not all(isinstance(record, dict) for record in records.values()):
        raise SystemExit(f"Invalid signed resources in {manifest}. Rebuild the app before archiving.")
    if missing := RESOURCES - records.keys():
        raise SystemExit(f"Missing signed resources: {sorted(missing)}. Rebuild the app before archiving.")
    decoders = {name for name in records if re.fullmatch(r"Frameworks/libav(codec|util)\.\d+\.dylib", name)}
    if len(decoders) != 2 or {Path(name).name.split(".")[0] for name in decoders} != {"libavcodec", "libavutil"}:
        raise SystemExit("Expected signed libavcodec and libavutil in Frameworks. Rebuild the app.")
    for name in records.keys() - RESOURCES - decoders:
        if not NOTICES.fullmatch(name):
            raise SystemExit(f"Unexpected signed file {name}. Rebuild the app from a clean bundle.")
    # Check names before loading file contents. A misplaced disc can be gigabytes.
    expected = {contents / name for name in (*records, MANIFEST, "Info.plist", "MacOS/hmawl")}
    directories = {parent for path in expected for parent in path.parents if parent.is_relative_to(contents)}
    actual = set(app.rglob("*"))
    if mismatch := actual ^ (expected | directories):
        names = sorted(str(p.relative_to(app)) for p in mismatch)
        raise SystemExit(f"Unexpected or missing app paths: {names}. Remove extra files or rebuild the app.")
    pipelines.validate(contents / SEED)
    for name in records.keys() - decoders:
        path = contents / name
        if path.is_symlink():
            if records[name].get("symlink") != os.readlink(path):
                raise SystemExit(f"Link {name} differs from the signed bundle. Rebuild the app.")
        elif not path.is_file() or records[name].get("hash2") != hashlib.sha256(path.read_bytes()).digest():
            raise SystemExit(f"Resource {name} differs from the signed bundle. Rebuild the app.")


def snapshot(app: Path) -> Snapshot:
    """Capture bytes, link targets and Unix modes, excluding machine-specific metadata."""
    if not app.is_dir() or app.is_symlink():
        raise SystemExit(f"Missing app directory {app}. Run tools/mac --universal first.")
    home = os.fsencode(Path.home()) + b"/"
    result = {}
    for path in [app, *sorted(app.rglob("*"))]:
        name = path.relative_to(app.parent).as_posix()
        mode = path.lstat().st_mode
        if stat.S_ISLNK(mode):
            target = os.readlink(path)
            if os.path.isabs(target) or not path.exists() or not path.resolve().is_relative_to(app):
                raise SystemExit(f"Unsafe or broken link {name}. Rebuild the app before archiving.")
            data = os.fsencode(target)
        elif stat.S_ISDIR(mode):
            name += "/"
            data = b""
        elif stat.S_ISREG(mode):
            data = path.read_bytes()
        else:
            raise SystemExit(f"Unexpected file type for {name}. Rebuild the app before archiving.")
        if PERSONAL.search(data) or os.fsencode(ROOT) in data or (home != b"/Users/runner/" and home in data):
            raise SystemExit(f"Personal or build path in {name}. Rebuild with tools/mac --universal.")
        result[name] = mode, data
    return result


def write_zip(archive: Path, files: Snapshot) -> None:
    with zipfile.ZipFile(archive, "x") as bundle:
        for name, (mode, data) in files.items():
            # ZipInfo defaults to 1980-01-01 and emits no local times, UIDs or GIDs.
            entry = zipfile.ZipInfo(name)
            entry.create_system = 3
            entry.external_attr = mode << 16
            if stat.S_ISDIR(mode):
                entry.external_attr |= 0x10
            method = zipfile.ZIP_DEFLATED if stat.S_ISREG(mode) else zipfile.ZIP_STORED
            bundle.writestr(entry, data, compress_type=method, compresslevel=9)


def extract(archive: Path, directory: Path) -> None:
    # Python's ZipFile.extractall discards executable permissions and symlinks.
    env = {k: v for k, v in os.environ.items() if k not in {"UNZIP", "UNZIPOPT"}}
    subprocess.run(["unzip", "-q", archive, "-d", directory], check=True, umask=0, env=env)


def check_adhoc(binary: Path, contents: Path) -> None:
    """Check rcodesign's SHA-256 ad hoc signatures, which have no CMS certificate."""
    tool = ["rcodesign", "-C", "/dev/null"]
    cdhashes = set()
    for index in ("0", "1"):
        selection = ["--universal-index", index]
        raw = subprocess.check_output([*tool, "extract", *selection, "code-directory-raw", binary])
        # Apple CS_CodeDirectory stores special slots before the page hash table.
        magic, length, _, flags, start, _, special, pages, _, size, kind, _, power = struct.unpack_from(">9I4B", raw)
        if (magic, length, flags & 2, size, kind, power) != (0xfade0c02, len(raw), 2, 32, 2, 12):
            raise SystemExit(f"Expected an ad hoc SHA-256 signature on {binary.name}, slice {index}.")
        hashes = bytes.fromhex(output(*tool, "compute-code-hashes", *selection, binary))
        if not pages or pages * size != len(hashes) or raw[start:] != hashes:
            raise SystemExit(f"Code signature mismatch in {binary.name}, slice {index}. Rebuild the app.")
        requirements = subprocess.check_output([*tool, "extract", *selection, "requirements-raw", binary])
        slots = [(2, "requirements", requirements)]
        if binary.name == "hmawl":
            slots.append((1, "Info.plist", (contents / "Info.plist").read_bytes()))
            slots.append((3, MANIFEST, (contents / MANIFEST).read_bytes()))
        for slot, name, data in slots:
            offset = start - slot * size
            if special < slot or raw[offset:offset + size] != hashlib.sha256(data).digest():
                raise SystemExit(f"{binary.name} has a mismatched {name} signature. Rebuild the app.")
        cdhashes.add(hashlib.sha256(raw).digest()[:20])
    if binary.name != "hmawl":
        records = plistlib.loads((contents / MANIFEST).read_bytes())["files2"]
        if records[f"Frameworks/{binary.name}"].get("cdhash") not in cdhashes:
            raise SystemExit(f"{binary.name} differs from the signed bundle. Rebuild the app.")


def check_app(app: Path) -> None:
    contents = app / "Contents"
    info = plistlib.loads((contents / "Info.plist").read_bytes())
    expected = {
        "CFBundleIdentifier": "org.forget-me-not.hmawl",
        "CFBundleExecutable": "hmawl",
        "CFBundleIconFile": "Forget-Me-Not.icns",
    }
    if not isinstance(info, dict) or not expected.items() <= info.items():
        raise SystemExit("Unexpected player identity, launcher or icon. Check the app's Info.plist.")
    if info.get("SDL_FILESYSTEM_BASE_DIR_TYPE", "resource") != "resource":
        raise SystemExit("SDL must use Contents/Resources to find the startup pipelines. Check Info.plist.")
    launcher = contents / "MacOS/hmawl"
    decoders = sorted((contents / "Frameworks").iterdir())
    names = {p.name for p in decoders}
    for binary in (launcher, *decoders):
        if not binary.stat().st_mode & stat.S_IXUSR or set(output(LIPO, "-archs", binary).split()) != ARCHES:
            raise SystemExit(f"{binary.name} must be executable for arm64 and x86_64. Rebuild the Universal app.")
        linked = libraries(binary)
        if linked - names or (binary == launcher and linked != names):
            raise SystemExit(f"Unexpected decoder dependencies for {binary.name}: {sorted(linked)}.")
        if not APPLE:
            check_adhoc(binary, contents)
    for arch in ARCHES:
        if "path @executable_path/../Frameworks (offset" not in output(OTOOL, "-arch", arch, "-l", launcher):
            raise SystemExit(f"The {arch} launcher cannot locate its bundled decoders. Check the runtime path.")
    if APPLE:
        subprocess.run(["codesign", "--verify", "--strict", "--deep", app], check=True)


def archive(build: Path) -> Path:
    app = build / APP
    check_layout(app)
    source = snapshot(app)
    destination = build / ARCHIVE
    with tempfile.TemporaryDirectory(dir=build) as tmp:
        staged = Path(tmp) / ARCHIVE
        write_zip(staged, source)
        extracted = Path(tmp) / "extracted"
        extract(staged, extracted)
        if snapshot(extracted / APP) != source:
            raise SystemExit("Unzipped app differs from the original. Check unzip support for Unix modes and links.")
        check_app(extracted / APP)
        staged.replace(destination)
    return destination


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", nargs="?", type=Path, default=ROOT / "build/mac-universal")
    try:
        result = archive(parser.parse_args().build.resolve())
    except (OSError, subprocess.CalledProcessError, plistlib.InvalidFileException, ExpatError, struct.error) as error:
        raise SystemExit(f"Mac archive failed. Existing files preserved. {error}") from error
    print(f"{result} ({result.stat().st_size} bytes)")
    print(f"SHA-256 {hashlib.sha256(result.read_bytes()).hexdigest()}")
