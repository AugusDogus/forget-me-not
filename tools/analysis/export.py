"""Run Ghidra on an ELF built locally from the verified DOL and REL files."""

import os
import re
import shutil
import subprocess
import sys
import tempfile
from collections import Counter
from pathlib import Path

from .index import BASES, SECTIONS, Function
from .names import method_names
from .signatures import write_signatures

OBJECT = re.compile(r"^(\S+) = \.(\w+):0x([0-9A-F]+); // type:object size:0x([0-9A-F]+)(.*)", re.MULTILINE)
FRAME_CALL = re.compile(
    r"^/\* ([0-9A-F]{8}) .*?\*/[ \t]+bl[ \t]+_(save|rest)([gf]pr)_(\d+)[ \t]*$", re.MULTILINE)


def write_frame_calls(out: Path, entries: list[Function]) -> None:
    """Mark only DTK-resolved calls to the compiler's nonvolatile register helpers."""
    with (out / "frames.tsv").open("w") as stream:
        for f in entries:
            for address, action, bank, first in FRAME_CALL.findall(f.assembly):
                if bank == "fpr":
                    # The only floating-point helper pair in this revision saves f25..f31.
                    if first != "25":
                        raise ValueError(f"Unexpected FPR helper at {address}, first register {first}")
                    action += "f"
                if not 14 <= int(first) <= 31:
                    raise ValueError(f"Unexpected GPR helper at {address}, first register {first}")
                stream.write(f"0x{address}\t{action}\t{first}\n")


def data_aliases(root: Path, symbols: dict[str, str]) -> dict[str, str]:
    """Ghidra merges the modules. Only use unambiguous names from definitions."""
    exports, _ = method_names(root)
    linked = Counter(name for text in symbols.values() for name in re.findall(r"^(\S+) = ", text, re.M))
    definitions = Counter(label for _, label in exports)
    names = Counter(exports.values())
    return {
        label: name for (_, label), name in exports.items()
        if label.startswith("lbl_") and linked[label] == definitions[label] == names[name] == 1
        and name not in linked and not name.startswith("lbl_") and name.isascii() and name.isidentifier()
    }


def write_data(out: Path, root: Path = Path("config/GYWEE9")) -> None:
    symbols = {"main": (root / "symbols.txt").read_text()}
    symbols.update({module: (root / module / "symbols.txt").read_text() for module in BASES})
    aliases = data_aliases(root, symbols)
    with (out / "data.tsv").open("w") as stream:
        for module, text in symbols.items():
            for label, section, offset, size, flags in OBJECT.findall(text):
                name = aliases.get(label, label)
                typed = re.search(r"\bdata:(float|double|string)\b", flags)
                if not typed and name.startswith("lbl_"):
                    continue
                address = int(offset, 16)
                if module != "main":
                    address += BASES[module][SECTIONS.index(section)]
                kind = typed[1] if typed else "-"
                stream.write(f"0x{address:08X}\t{kind}\t{int(size, 16)}\t{name}\n")


def configure_gekko(ghidra: Path, profile: Path, env: dict[str, str]) -> None:
    """Load just the processor description in an isolated Linux Ghidra profile."""
    if sys.platform != "linux":
        return  # Use the installed GameCubeLoader extension on other platforms.
    properties = (ghidra / "Ghidra/application.properties").read_text()
    settings = dict(re.findall(r"^([\w.]+)=(.*)$", properties, re.MULTILINE))
    name = f"ghidra_{settings['application.version']}_{settings['application.release.name']}"
    extension = profile / "ghidra" / name / "Extensions/GameCubeLoader"
    shutil.copytree(Path(__file__).with_name("GameCubeLoader"), extension)
    env["XDG_CONFIG_HOME"] = env["XDG_CACHE_HOME"] = str(profile)


def decompile(out: Path, entries: list[Function], tables: dict[str, list[int]],
              ghidra: Path, dtk: Path, jobs: int) -> None:
    launcher = ghidra / "support" / ("analyzeHeadless.bat" if os.name == "nt" else "analyzeHeadless")
    if not launcher.is_file():
        raise FileNotFoundError(f"Missing {launcher}. Pass --ghidra with your Ghidra install directory.")
    out = out.resolve()
    orig = Path("orig/GYWEE9")
    merged = out / "merged.elf"
    subprocess.run([dtk, "rel", "merge", "-o", merged, orig / "sys/main.dol",
                    *(orig / "files" / f"{name}.rel" for name in BASES)], check=True)
    write_data(out)
    write_frame_calls(out, entries)
    write_signatures(out, entries, tables)
    log = out / "ghidra.log"
    print(f"Running Ghidra with {jobs} workers. See {log}", flush=True)
    with tempfile.TemporaryDirectory() as temp, tempfile.TemporaryDirectory(dir=out) as profile:
        project = Path(temp).resolve()
        for script in Path(__file__).with_name("ghidra").glob("*.java"):
            shutil.copy(script, project)
        env = os.environ.copy()
        configure_gekko(ghidra, Path(profile), env)
        env.setdefault("GHIDRA_HEADLESS_MAXMEM", "5G")
        env.setdefault("GHIDRA_HEADLESS_JAVA_OPTIONS", f"-XX:ActiveProcessorCount={jobs}")
        args = [launcher.resolve(), project, "Awl", "-import", merged,
                "-processor", "PowerPC:BE:32:Gekko_Broadway", "-cspec", "default",
                "-scriptPath", project, "-preScript", "AwlPre.java", out / "functions.tsv",
                out / "data.tsv", out / "frames.tsv", "-postScript", "AwlSigs.java", out / "sigs.tsv",
                "-postScript", "AwlExport.java", project / "c", str(jobs), out / "functions.tsv",
                "-analysisTimeoutPerFile", "600", "-max-cpu", str(jobs)]
        with log.open("w") as stream:
            run = subprocess.run(args, env=env, stdout=stream, stderr=subprocess.STDOUT)
        errors = project / "errors.tsv"
        if run.returncode or not errors.is_file() or "ERROR " in log.read_text(errors="replace"):
            raise RuntimeError(f"Ghidra failed. See {log}. Any previous export is unchanged.")
        shutil.copy(errors, out)
        expected = {f"{f.address:08x}.c" for f in entries}
        found = {p.name for p in (project / "c").glob("*.c")}
        if expected != found or errors.stat().st_size:
            raise RuntimeError(f"Incomplete Ghidra export. Check {out / 'errors.tsv'} and {log}.")
        for f in entries:
            with (project / "c" / f"{f.address:08x}.c").open() as stream:
                if not stream.readline().endswith(f" 0x{f.address:08x} {f.name}, {f.size} bytes\n"):
                    raise RuntimeError(f"Unexpected Ghidra function at {f.entry}. Check {log}.")
        shutil.copytree(project / "c", out / "c", dirs_exist_ok=True)
    print(f"Exported pseudocode for {len(entries):,} functions to {out / 'c'}")
