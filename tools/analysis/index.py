"""Index the DTK disassembly and objdiff results in a common address space."""

import csv
import json
import re
from collections import defaultdict
from dataclasses import dataclass
from pathlib import Path

from .names import demangle, method_names

# GYWEE9 section starts from dtk rel merge. The offsets in the original RELs
# are relative to each section. These addresses are for analysis only.
SECTIONS = ("text", "ctors", "dtors", "rodata", "data", "bss")
BASES = {
    "wlp0": (0x80360FA0, 0x8038FEC0, 0x8038FF00, 0x8038FF20, 0x80391EA0, 0x80399A60),
    "wlp1": (0x8039DBC0, 0x803E3D20, 0x803E3DA0, 0x803E3DC0, 0x803E55C0, 0x803E9D00),
    "wlp2": (0x803EE800, 0x80410080, 0x804100C0, 0x804100E0, 0x80411CC0, 0x80419AE0),
}
ENTRY_POINTS = re.compile(r"\b(_prolog|_epilog|_unresolved)\b")
ADDRESS = re.compile(r"(?<=/\* )[0-9A-F]{8}(?= )|(?<=\.L_)[0-9A-F]{8}")
FUNCTION = re.compile(r"^\.fn (\S+), \w+\n.*?^\.endfn \S+\n", re.MULTILINE | re.DOTALL)
BRANCH = re.compile(r'^/\* .*?\*/\s+b(?:l)?\s+"?([^\s"+]+)', re.MULTILINE)
TABLE = re.compile(r"^\.obj (jumptable_\w+), \w+\n(.*?)^\.endobj", re.MULTILINE | re.DOTALL)
COLUMNS = ("address", "name", "size", "module", "offset", "status", "source", "demangled",
           "unit", "callers", "callees", "compiler_name", "compiler_demangled",
           "referenced_as", "references_demangled")


@dataclass(frozen=True)
class Function:
    address: int
    name: str
    size: int
    module: str
    offset: int
    source: str
    demangled: str
    unit: str
    assembly: str
    compiler_name: str = ""
    referenced_as: tuple[str, ...] = ()

    @property
    def entry(self) -> str:
        return f"0x{self.address:08X}"


def rebase(module: str, text: str) -> str:
    if module == "main":
        return text
    base = BASES[module][0]
    text = ADDRESS.sub(lambda m: f"{base + int(m[0], 16):08X}", text)
    return ENTRY_POINTS.sub(lambda m: module + m[1], text)


def functions(build: Path) -> tuple[list[Function], dict[str, list[int]]]:
    """Read only units present in the report. Old split files can remain on disk."""
    report = json.loads((build / "report.json").read_text())
    exports, imports = method_names(Path("config/GYWEE9"))
    result = []
    tables = {}
    for unit in report["units"]:
        metadata = unit["metadata"]
        module = metadata["module_name"]
        root = build if module == "main" else build / module
        path = root / "asm" / (unit["name"].split("/", 1)[1] + ".s")
        text = path.read_text()
        bodies = {m[1].strip('"'): m[0] for m in FUNCTION.finditer(text)}
        for name, body in TABLE.findall(text):
            tables[name] = [int(x or "0", 16) for x in re.findall(
                r'^\s*\.4byte\s+[^+\s]+(?:\+0x([0-9A-Fa-f]+))?\s*$', body, re.MULTILINE)]
        for f in unit.get("functions", []):
            offset = int(f["metadata"]["virtual_address"])
            addr = offset if module == "main" else BASES[module][0] + offset
            body = rebase(module, bodies[f["name"]])
            if f"/* {addr:08X} " not in body:
                raise ValueError(f"Stale assembly for {f['name']} in {path}. Run ninja first.")
            source = ""
            if metadata.get("complete") and f.get("fuzzy_match_percent") == 100:
                source = metadata["source_path"]
            compiler_name = exports.get((unit["name"], f["name"]), "")
            references = imports[f["name"]] - {compiler_name}
            result.append(Function(addr, rebase(module, f["name"]), int(f["size"]),
                                   module, offset, source, f["metadata"].get("demangled_name", ""),
                                   unit["name"], body, compiler_name, tuple(sorted(references))))
    totals = report["measures"]
    count = int(totals["total_functions"])
    if len(result) != count or len({f.name for f in result}) != count or len(
            {f.address for f in result}) != count:
        raise ValueError("Missing or duplicate function in objdiff report")
    matches = [f for f in result if f.source]
    if len(matches) != int(totals["matched_functions"]) or sum(
            f.size for f in matches) != int(totals["matched_code"]):
        raise ValueError("Source coverage disagrees with objdiff. Check for partially matched units.")
    return sorted(result, key=lambda f: f.address), tables


def write_index(out: Path, entries: list[Function], dtk: Path | None = None) -> None:
    out.mkdir(parents=True, exist_ok=True)
    by_name = {f.name: f for f in entries}
    callers = defaultdict(set)
    callees = {}
    for f in entries:
        names = set(BRANCH.findall(f.assembly)).intersection(by_name)
        callees[f.name] = names
        for name in names:
            callers[name].add(f.name)

    aliases = {n for f in entries for n in (f.compiler_name, *f.referenced_as) if n}
    readable = demangle(aliases, dtk) if dtk else {}
    with (out / "functions.tsv").open("w", newline="") as stream:
        rows = csv.writer(stream, delimiter="\t", lineterminator="\n")
        rows.writerow(COLUMNS)
        for f in entries:
            rows.writerow((f.entry, f.name, f"0x{f.size:X}", f.module, f"0x{f.offset:X}",
                           "matched" if f.source else "unmatched", f.source, f.demangled, f.unit,
                           " ".join(sorted(callers[f.name])), " ".join(sorted(callees[f.name])),
                           f.compiler_name, readable.get(f.compiler_name, ""),
                           " | ".join(f.referenced_as),
                           " | ".join(readable[n] for n in f.referenced_as if n in readable)))
    print(f"Indexed {len(entries):,} functions, {sum(bool(f.source) for f in entries):,} matched")


def index_current(out: Path, report: Path) -> bool:
    path = out / "functions.tsv"
    if not path.is_file() or path.stat().st_mtime_ns < report.stat().st_mtime_ns:
        return False
    with path.open() as stream:
        return stream.readline().rstrip("\n") == "\t".join(COLUMNS)


def lookup(out: Path, query: str) -> list[dict[str, str]]:
    with (out / "functions.tsv").open(newline="") as stream:
        entries = list(csv.DictReader(stream, delimiter="\t"))
    term = query.lower()
    # A shared source name can also be another function's actual link name.
    exact = [r for r in entries if term == r["name"].lower()]
    if exact:
        return exact
    # DTK's original labels encode the DOL address or the REL ID and text
    # offset. Keep old notes searchable after a symbol acquires a name.
    label = re.fullmatch(r"fn_(?:([1-3])_([0-9a-f]+)|([0-9a-f]{8}))", term)
    if label:
        module = f"wlp{int(label[1]) - 1}" if label[1] else "main"
        offset = int(label[2] or label[3], 16)
        exact = [r for r in entries if r["module"] == module and int(r["offset"], 16) == offset]
        if exact:
            return exact
    module, _, value = term.rpartition(":")
    if not module or module in ("main", *BASES):
        try:
            address = int(value, 16)
        except ValueError:
            pass
        else:
            column = "offset" if module else "address"
            return [r for r in entries if (not module or module == r["module"])
                    and 0 <= address - int(r[column], 16) < int(r["size"], 16)]
    aliases = ("demangled", "compiler_name", "compiler_demangled", "referenced_as",
               "references_demangled")
    exact = [r for r in entries if any(term in r[k].lower().split(" | ") for k in aliases)]
    return exact or [r for r in entries if any(term in r[k].lower()
                                              for k in ("name", "source", *aliases))]
