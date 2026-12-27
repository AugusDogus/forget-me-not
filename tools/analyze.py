#!/usr/bin/env python3
"""Index functions, export local Ghidra pseudocode, or inspect one function."""

import argparse
import os
import subprocess
import sys
from pathlib import Path

from analysis.export import decompile
from analysis.index import FUNCTION, functions, index_current, lookup, rebase, write_index


def find(build: Path, out: Path, args: argparse.Namespace, dtk: Path | None) -> None:
    if not index_current(out, build / "report.json"):
        entries, _ = functions(build)
        write_index(out, entries, dtk)
    matches = lookup(out, args.query)
    if not matches:
        raise ValueError(f"No function matches {args.query!r}")
    for r in matches:
        location = r["address"] if r["module"] == "main" else (
            f"{r['address']} {r['module']}:{r['offset']}")
        name = r["demangled"] or r["name"]
        if r["compiler_name"]:
            name += f" [source {r['compiler_demangled'] or r['compiler_name']}]"
        print(location, name, r["size"], r["status"], r["source"])
        if r["referenced_as"]:
            print("  Referenced as", r["references_demangled"] or r["referenced_as"])
    if len(matches) > 1:
        if args.asm or args.pseudocode or args.calls:
            raise ValueError("Use an address or exact symbol to select one function")
        return
    r = matches[0]
    module = r["module"]
    if args.calls:
        print("Direct callers", r["callers"] or "(none)")
        print("Direct callees", r["callees"] or "(none)")
    if args.asm:
        root = build / (module if module != "main" else "") / "asm"
        text = (root / (r["unit"].split("/", 1)[1] + ".s")).read_text()
        for m in FUNCTION.finditer(text):
            if rebase(module, m[1].strip('"')) == r["name"]:
                print(rebase(module, m[0]), end="")
                break
        else:
            raise ValueError("Assembly out of date. Rerun ninja and rebuild the index.")
    if args.pseudocode:
        path = out / "c" / f"{int(r['address'], 16):08x}.c"
        if not path.is_file():
            raise ValueError("Run tools/analyze.py decompile first to generate pseudocode")
        code = path.read_text()
        if f" {r['name']}," not in code.splitlines()[0]:
            raise ValueError("Pseudocode uses an older symbol name. Rerun tools/analyze.py decompile.")
        print(code, end="")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=Path("build"))
    commands = parser.add_subparsers(dest="command", required=True)
    index = commands.add_parser("index", help="write the function and call index")
    export = commands.add_parser("decompile", help="index and export Ghidra drafts for all functions")
    export.add_argument("--ghidra", type=Path, default=os.getenv("GHIDRA_INSTALL_DIR"),
                        help="Ghidra directory (install GameCubeLoader separately outside Linux)")
    export.add_argument("-j", "--jobs", type=int, default=min(6, os.cpu_count() or 1))
    search = commands.add_parser("find", help="look up an address, symbol, or file")
    search.add_argument("query", help="hex address, module:offset, or substring")
    search.add_argument("--asm", action="store_true", help="print DTK assembly")
    search.add_argument("--calls", action="store_true", help="show direct callers and callees")
    search.add_argument("--pseudocode", action="store_true", help="print the local Ghidra draft")
    for command in (index, export, search):
        command.add_argument("--dtk", type=Path, help="override the DTK executable")
    args = parser.parse_args()
    build = args.build_dir / "GYWEE9"
    out = build / "analysis"
    if not (build / "report.json").is_file():
        parser.error("Missing build report. Run ./build.sh with the game ISO first.")
    dtk = args.dtk or args.build_dir / "tools" / ("dtk.exe" if os.name == "nt" else "dtk")
    # A build configured with external tools can still index the raw compiler names.
    demangler = dtk if args.dtk or dtk.is_file() else None
    if args.command == "find":
        find(build, out, args, demangler)
        return
    entries, tables = functions(build)
    write_index(out, entries, demangler)
    if args.command == "decompile":
        if not args.ghidra or args.jobs < 1:
            parser.error("Provide --ghidra or GHIDRA_INSTALL_DIR and a positive worker count")
        decompile(out, entries, tables, args.ghidra, dtk, args.jobs)


if __name__ == "__main__":
    os.chdir(Path(__file__).resolve().parents[1])
    try:
        main()
    except (OSError, ValueError, RuntimeError, subprocess.CalledProcessError) as error:
        sys.exit(str(error))
