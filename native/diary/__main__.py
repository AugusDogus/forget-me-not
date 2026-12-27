"""Copy both GYWEE9 diary entries between Dolphin GCI and Forget-Me-Not."""

import argparse
import os
import tempfile
from pathlib import Path

from .card import CARD_SIZE, GCI_SIZE, export_gci, import_gci


def _create(destination: Path, data: bytes) -> None:
    # Make the complete, flushed file visible in a single step. Refuse even
    # a dangling symlink or a save created while conversion was in progress.
    output = tempfile.NamedTemporaryFile(dir=destination.parent, delete=False)
    temporary = Path(output.name)
    try:
        with output:
            output.write(data)
            output.flush()
            os.fsync(output.fileno())
        if os.name == "nt":
            temporary.rename(destination)  # Windows refuses an existing target.
        else:
            destination.hardlink_to(temporary)
    except FileExistsError as error:
        raise ValueError(f"{destination} already exists. Choose a new destination.") from error
    finally:
        temporary.unlink(missing_ok=True)


def convert(action: str, source: Path, destination: Path) -> Path:
    importing = action == "import"
    if not source.is_file():
        raise ValueError(f"Cannot find a save file at {source}")
    with source.open("rb") as stream:
        data = stream.read((GCI_SIZE if importing else CARD_SIZE) + 1)
    if importing:
        result = import_gci(data)
        destination.mkdir(mode=0o700, parents=True, exist_ok=True)
        destination /= "GYWEE9.awlcard"
    else:
        result = export_gci(data)
    _create(destination, result)
    return destination


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_subparsers(required=True, dest="action")
    for action, source, target in (("import", "SAVE.gci", "PROFILE_DIRECTORY"),
                                   ("export", "GYWEE9.awlcard", "SAVE.gci")):
        mode = modes.add_parser(action)
        mode.add_argument("source", type=Path, metavar=source)
        mode.add_argument("destination", type=Path, metavar=target)
    args = parser.parse_args()
    try:
        print(convert(args.action, args.source, args.destination))
    except (OSError, ValueError) as error:
        parser.exit(1, f"Cannot {args.action} diary. {error}\n")


if __name__ == "__main__":
    main()
