"""Unpack the pinned AlmaLinux development files without installing packages.

The package selection follows Jibolba's x86-64 Linux toolchain. Only the
AlmaLinux 8 files supply linked libraries. SDL probes AlmaLinux 9's newer
desktop headers and loads the available drivers on the player's machine.
"""

import hashlib
import os
import subprocess
import tempfile
import urllib.parse
import urllib.request
from pathlib import Path

MANIFEST = Path(__file__).with_name("packages.txt")


def unpack(path: str, digest: str, folder: Path) -> None:
    url = "https://vault.almalinux.org/" + urllib.parse.quote(path)
    try:
        with urllib.request.urlopen(url, timeout=120) as response:
            data = response.read()
    except OSError as error:
        raise SystemExit(f"Could not download {url}. {error}. Check the connection and retry.") from error
    if hashlib.sha256(data).hexdigest() != digest:
        raise SystemExit(f"Checksum failed for {url}. The package was discarded. Check the download and retry.")
    archive = folder / "package.rpm"
    archive.write_bytes(data)
    subprocess.run(["cmake", "-E", "tar", "xf", archive], cwd=folder, check=True)
    archive.unlink()


def prepare(parent: Path) -> Path:
    manifest = MANIFEST.read_bytes()
    key = hashlib.sha256(manifest).hexdigest()[:12]
    root = Path(os.environ.get("AWL_LINUX_SYSROOT", parent / f"linux-sysroot-{key}")).resolve()
    if root.exists():
        installed = root / MANIFEST.name
        if not installed.is_file() or installed.read_bytes() != manifest:
            raise SystemExit(f"{root} does not match {MANIFEST}. Set AWL_LINUX_SYSROOT to a fresh directory.")
        return root

    print("Preparing the portable Linux build with checked AlmaLinux packages.", flush=True)
    root.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=root.parent) as tmp:
        folder = Path(tmp) / "sysroot"
        for name in ("bin", "lib", "lib64", "sbin"):
            (folder / "usr" / name).mkdir(parents=True)
            (folder / name).symlink_to(f"usr/{name}")
        for line in manifest.decode().splitlines():
            rpm, digest = line.split()
            unpack(rpm, digest, folder)

        # Absolute library links must stay inside the sysroot.
        for path in folder.rglob("*"):
            if path.is_symlink() and (target := path.readlink()).is_absolute():
                path.unlink()
                path.symlink_to(os.path.relpath(folder / target.relative_to("/"), path.parent))
        (folder / MANIFEST.name).write_bytes(manifest)
        folder.rename(root)
    return root
