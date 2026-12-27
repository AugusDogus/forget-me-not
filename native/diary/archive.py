"""Package just the diary converter and its license for desktop players."""

import tempfile
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
MODULES = ("__init__", "__main__", "animals", "card", "farm", "ledger", "stream")


def write_archive(target: Path) -> None:
    # Fixed timestamps and an explicit file list keep local data out of the ZIP.
    with zipfile.ZipFile(target, "x") as bundle:
        def add(name: str, data: bytes) -> None:
            entry = zipfile.ZipInfo(name)
            entry.create_system = 3
            entry.external_attr = 0o100644 << 16
            bundle.writestr(entry, data, compress_type=zipfile.ZIP_DEFLATED)

        add("__main__.py", b"from diary.__main__ import main\nmain()\n")
        add("LICENSE", (ROOT / "LICENSE").read_bytes())
        for module in MODULES:
            name = module + ".py"
            add("diary/" + name, (HERE / name).read_bytes())


if __name__ == "__main__":
    output = ROOT / "build/Forget-Me-Not-Diary.pyz"
    output.parent.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output.parent) as directory:
        archive = Path(directory) / output.name
        write_archive(archive)
        archive.replace(output)
    print(output)
