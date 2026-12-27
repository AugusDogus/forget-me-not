"""Let Clang discard unreachable game code before producing COFF objects.

LLD resolves all COFF imports before section garbage collection. The console
sources contain deliberately unlinked tables and routines, including the
Metrowerks-only this-adjusting entries. Start from the actual host imports and
the CRT initializer, leaving missing references in reachable code as errors.
"""

import re
import subprocess
from collections import defaultdict

# Include relocations in global initializers and aliases as well as calls in
# function bodies. Strings (including debug metadata) are not references.
BODY = re.compile(r"^define [^\n]*\n[\s\S]*?^\}|^@[^\n]+", re.M)
TOKEN = re.compile(r'@"?([\w.$-]+)|"[^"\n]*"')
HEADER = re.compile(r"^(?:define |@[\w.$-]+ = ).*$", re.M)
LINKAGE = re.compile(r"^(define |@[^ ]+ = )(?:(?:linkonce_odr|weak_odr|weak|dso_local) )*")


def reachable(units, nm, host):
    imports = subprocess.check_output([nm, "--undefined-only", "--just-symbol-name", "@" + str(host)], text=True)
    pending = imports.splitlines() + ["llvm.global_ctors"]
    edges = defaultdict(set)
    for ir in units:
        for entry in BODY.finditer(ir):
            name, *refs = (token[1] for token in TOKEN.finditer(entry[0]) if token[1])
            edges[name].update(refs)
    live = set()
    while pending:
        name = pending.pop()
        if name not in live:
            live.add(name)
            pending.extend(edges.get(name, ()))
    return live


def internalize(ir, live):
    # The compiler can discard internal definitions, while keeping aliases
    # and debug information valid. Retain an externally needed inline body
    # even if this unit no longer references it after dead code elimination.
    def localize(match):
        line = match[0]
        name = TOKEN.search(line)[1]
        if name == "llvm.compiler.used":
            return ""
        if name in live:
            return line.replace("linkonce_odr ", "weak_odr ", 1)
        if line.startswith(("define internal ", "define available_externally ",
                            f"@{name} = external ", f"@{name} = available_externally ",
                            f"@{name} = internal ", f"@{name} = private ")):
            return line
        return LINKAGE.sub(r"\1internal ", line).replace(", comdat,", ",").replace(" comdat ", " ")

    return HEADER.sub(localize, ir)
