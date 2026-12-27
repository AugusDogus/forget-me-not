"""Supply this-adjusting entries for recovered methods with C entry points.

A translation unit declaring a virtual method can require an adjusting thunk
from the unit defining that method. An extern "C" definition has no such
compiler-generated entry. Use Clang's native offsets in the thunk name.
"""

import re
import subprocess


def parse(name):
    if match := re.fullmatch(r"_ZTh(n?\d+)_(.+)", name):
        return "_Z" + match[2], int(match[1].replace("n", "-")), None
    if match := re.fullmatch(r"_ZTv0_n(\d+)_(.+)", name):
        return "_Z" + match[2], 0, -int(match[1])
    return None


def definitions(thunks, destructors, *, return_this=False):
    """Forward remaining arguments unchanged, including floats and stack args."""
    lines = []
    declared = set()
    # A CodeWarrior destructor takes a signed flag deciding whether it also
    # frees storage. The Itanium D1/D2 variants must never free the object.
    # On Apple Silicon both non-deleting variants also return this.
    result = "ptr" if return_this else "void"
    for name, body in sorted(destructors.items()):
        if body not in declared:
            lines.append(f'declare ptr @"{body}"(ptr, i16 signext)')
            declared.add(body)
        lines.extend([
            f'define {result} @"{name}"(ptr %this) {{',
            f'  call ptr @"{body}"(ptr %this, i16 signext 0)',
            '  ret ptr %this' if return_this else '  ret void',
            '}',
        ])
    for name, (body, adjustment, slot) in sorted(thunks.items()):
        if body not in declared:
            lines.append(f'declare i64 @"{body}"(ptr, ...)')
            declared.add(body)
        lines.append(f'define i64 @"{name}"(ptr %this, ...) {{')
        if slot is not None:
            lines.extend([
                '  %vptr = load ptr, ptr %this',
                f'  %slot = getelementptr i8, ptr %vptr, i64 {slot}',
                '  %delta = load i64, ptr %slot',
            ])
            adjustment = "%delta"
        lines.extend([
            f'  %object = getelementptr i8, ptr %this, i64 {adjustment}',
            f'  %result = musttail call i64 (ptr, ...) @"{body}"(ptr %object, ...)',
            '  ret i64 %result',
            '}',
        ])
    return "\n".join(lines) + "\n"


def emit(path, thunks, destructors, target):
    ir = path.with_suffix(".ll")
    ir.write_text(definitions(thunks, destructors))
    flags = [f"--target={target}"] if target else []
    subprocess.run(["clang", *flags, "-x", "ir", "-O2", "-fPIC", "-ffunction-sections",
                    "-Wno-override-module", "-c", ir, "-o", path], check=True)
