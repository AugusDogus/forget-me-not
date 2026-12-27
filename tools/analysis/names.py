"""Recover searchable C++ names from the layout manifests, without renaming links."""

import json
import re
import subprocess
import tempfile
from collections import defaultdict
from pathlib import Path


def method_names(root: Path) -> tuple[dict[tuple[str, str], str], dict[str, set[str]]]:
    """Definitions are per link unit. Callers may know a symbol by several names."""
    exports = {}
    imports = defaultdict(set)
    methods = root / "methods"
    libraries = root / "libraries"
    layout = root / "layout"
    for path in sorted([*methods.rglob("*.json"), *libraries.rglob("*.json"), *layout.rglob("*.json")]):
        spec = json.loads(path.read_text())
        if path.is_relative_to(libraries):
            # Library variants can compile one source with several flag sets.
            directory = Path("main/sdk") / path.parent.relative_to(libraries)
        else:
            folder = path.parent.name
            module = "main" if folder == "game" else folder
            # Match configure.py, including shared sources compiled for several RELs.
            directory = Path(module, folder, *Path(spec.get("source", "")).parts[1:-1])
        # A standalone layout can describe a single unit, or just split a
        # list of symbols into several units without assigning any aliases.
        units = spec.get("units", {path.stem: spec}) if path.is_relative_to(layout) else spec["units"]
        for unit, bindings in units.items():
            if isinstance(bindings, list):
                continue
            for field in ("exports", "weak_exports"):
                for symbol, linked in bindings.get(field, {}).items():
                    if symbol != linked:
                        exports[((directory / unit).as_posix(), linked)] = symbol
            for symbol, linked in bindings.get("imports", {}).items():
                # A [name, addend] import denotes a location within a symbol.
                if isinstance(linked, str) and symbol != linked:
                    imports[linked].add(symbol)
    return exports, imports


def demangle(names: set[str], dtk: Path) -> dict[str, str]:
    """DTK can demangle a whole map in one pass, in link order."""
    # Displacement prefixes identify distinct this-adjustment thunks.
    bare = {name: re.sub(r"^(?:@\d+)+@", "", name) for name in names}
    symbols = sorted({s for s in bare.values() if "__" in s and not s.startswith("@")})
    if not symbols:
        return {name: name for name in names}
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / "methods.MAP"
        path.write_text("Link map of __start\n" + "".join(
            f"  1] {s} (func,global) found in methods.o\n" for s in symbols))
        output = subprocess.check_output([dtk, "map", "entries", path, "methods.o"], text=True)
    readable = [line[4:] for line in output.splitlines() if line.startswith(">>> ")]
    if len(readable) != len(symbols):
        raise ValueError(f"DTK returned {len(readable)} of {len(symbols)} method names")
    table = dict(zip(symbols, readable))
    return {name: name.removesuffix(s) + table.get(s, s) for name, s in bare.items()}
