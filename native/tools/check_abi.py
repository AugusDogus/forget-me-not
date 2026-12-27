"""Check scalar return widths after a native build.

Run python3 native/tools/check_abi.py build/linux for a top-level build, or
pass build/port/debug for a direct native build. Recompile to LLVM IR on
stdout using the compilation database, then apply the same per-unit names
as the native linker. Only direct calls with a consumed result in a linked
function are checked. Use a debug build to keep inlined functions visible.
"""

import argparse
import collections
import concurrent.futures
import json
import re
import shlex
import subprocess
from pathlib import Path

from units import IMAGES


SCALAR = r"(void|ptr|i\d+|float|double) @([\w.$]+)\("
DEFINITION = re.compile(r"^define (?!internal |private )[^@\n]*?\b" + SCALAR, re.M)
CALL = re.compile(r"^  (%\d+) = (?:tail )?call [^@\n]*?\b" + SCALAR, re.M)


def inspect(unit):
    image, row, names = unit
    source = row["source"]
    flags = shlex.split(row["command"])
    # Keep calls visible even in release builds. Write neither objects nor IR files.
    command = flags[:flags.index("-o")] + [
        "-O0", "-g0", "-fno-sanitize=all", "-fdiscard-value-names", "-S", "-emit-llvm",
        "-o", "-", row["file"],
    ]
    ir = subprocess.check_output(command, cwd=row["directory"], text=True)
    definitions = [(image, names.get(name, name), result, source)
                   for result, name in DEFINITION.findall(ir)]
    calls = set()
    for function in ir.split("\ndefine ")[1:]:
        header, body = function.split("\n", 1)
        caller = header.split("@", 1)[1].split("(", 1)[0]
        caller = names.get(caller, caller)
        body = body.split("\n}", 1)[0]
        uses = collections.Counter(re.findall(r"%\d+\b", body))
        for value, result, name in CALL.findall(body):
            if uses[value] > 1 and not name.startswith("llvm."):
                calls.add((image, names.get(name, name), result, source, caller))
    return definitions, calls


def linked_functions(folder):
    for image in IMAGES:
        binary = folder / ("hmawl" if image == "game" else f"lib{image}.so")
        symbols = subprocess.check_output(
            ["llvm-nm", "--defined-only", "--format=posix", binary], text=True)
        for line in symbols.splitlines():
            name, kind, *_ = line.split()
            if kind in "tTwW":
                yield image, name


def units(folder):
    # add_subdirectory(native) keeps the compilation database and executables
    # at the build root, but moves the object manifests and bindings one level down.
    native = folder if (folder / "game.objects").is_file() else folder / "native"
    cache = (folder / "CMakeCache.txt").read_text().splitlines()
    root = Path(next(line.split("=", 1)[1] for line in cache
                     if line.startswith("hmawl_SOURCE_DIR:STATIC="))).parent
    rows = {}
    for row in json.loads((folder / "compile_commands.json").read_text()):
        path = Path(row["file"])
        row["source"] = path.relative_to(root) if path.is_relative_to(root) else path
        rows[Path(row["directory"]) / row["output"]] = row
    for image in IMAGES:
        bound = native / "bound" / image
        inputs = set((bound / "inputs").read_text().splitlines())
        for obj in (native / f"{image}.objects").read_text().splitlines():
            row = rows[Path(obj)]
            source = row["source"].relative_to("src")
            renamed = bound / (str(source).replace("/", "_") + ".o")
            names = {}
            if f'"{renamed}"' in inputs:
                names = dict(line.split() for line in renamed.with_suffix(".names").read_text().splitlines())
            yield image, row, names
    for obj, row in rows.items():
        if "awl-platform.dir" in obj.parts:
            yield "game", row, {}


def mismatch(actual, expected):
    if actual == expected or {actual, expected} == {"ptr", "i64"}:
        return False
    if actual.startswith("i") and expected.startswith("i"):
        # A caller testing the low byte of a wider status does not read
        # uninitialized bits. The reverse can consume stale register contents.
        return int(expected[1:]) >= 32 and int(actual[1:]) != int(expected[1:])
    return True


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("-j", type=int, default=4)
    args = parser.parse_args()
    linked = set(linked_functions(args.folder))
    providers = collections.defaultdict(set)
    calls = set()
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.j) as pool:
        for definitions, references in pool.map(inspect, units(args.folder.resolve())):
            for image, name, result, source in definitions:
                providers[image, name].add((result, source))
            calls.update(references)
    problems = 0
    for image, name, expected, source, caller in sorted(calls):
        if (image, caller) not in linked:
            continue
        targets = providers.get((image, name)) or providers.get(("game", name), ())
        if len(targets) != 1:
            continue
        actual, provider = next(iter(targets))
        if source != provider and mismatch(actual, expected):
            print(f"{source} ({caller}) expects {expected} from {name}, "
                  f"defined as {actual} in {provider}")
            problems += 1
    print(f"{problems} incompatible return widths")
    return int(problems > 0)


if __name__ == "__main__":
    raise SystemExit(main())
