"""Build the four native object sets from the same manifests as the console."""

import json
import re
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CONFIG = ROOT / "config/GYWEE9"
IMAGES = ("game", "wlp0", "wlp1", "wlp2")


def units(image):
    sources = defaultdict(dict)
    for path in sorted((CONFIG / "methods" / image).glob("*.json")):
        manifest = json.loads(path.read_text())
        sources[manifest["source"]].update(manifest["units"])
    for path in (ROOT / "src" / image).rglob("*"):
        if path.suffix in (".cpp", ".c"):
            sources.setdefault(path.relative_to(ROOT / "src").as_posix(), {})
    return sources


def ordered(image, sources):
    # CodeWarrior calls the .ctors entries in ascending order. New standalone
    # game units are retained even when they have no section-placement recipe.
    folder = CONFIG if image == "game" else CONFIG / image
    names = {unit: src for src, entries in sources.items() for unit in entries}
    names.update((Path(src).stem, src) for src in sources)
    order = {}
    for line in (folder / "splits.txt").read_text().splitlines():
        if line.endswith(":"):
            source = names.get(Path(line[:-1]).stem)
        elif match := re.search(r"\.ctors\s+start:(0x[\da-fA-F]+)", line):
            if source:
                order.setdefault(source, int(match[1], 16))
    return sorted(sources, key=lambda src: (order.get(src, 1 << 32), src))


if __name__ == "__main__":
    included = set()
    for image in IMAGES:
        sources = ordered(image, units(image))
        included.update(sources)
        print(f"set({image}_sources")
        for source in sources:
            print(f'    "{ROOT}/src/{source}"')
        print(")")
    expected = {p.relative_to(ROOT / "src").as_posix()
                for folder in (*IMAGES, "shared") for p in (ROOT / "src" / folder).rglob("*")
                if p.suffix in (".cpp", ".c")}
    if missing := expected - included:
        raise SystemExit(f"Orphaned game units: {sorted(missing)}")
