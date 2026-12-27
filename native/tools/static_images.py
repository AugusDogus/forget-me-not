"""Bind the four game images before Clang lowers them to Mach-O or COFF.

Each scene gets private symbols, a reset routine for its writable globals and
its original initializer order. The host can then load the same scene again
without relying on a dynamic loader to unmap and reinitialize its storage.
"""

import concurrent.futures
import os
import re
import subprocess
from pathlib import Path

import thunks


# Clang prints each function signature and global on one line. Ignore quoted
# string data and metadata when rewriting symbols, including COMDAT keys ($).
SYMBOL = r"[\w.$-]+"
ENTRY = re.compile(rf"^(?:(declare|define) ([^@\n]*)@({SYMBOL})\(|@({SYMBOL}) = ([^\n]*?)\b(global|constant|alias) )", re.M)
TOKEN = re.compile(rf'"[^"\n]*"|([@$])({SYMBOL})')
CTORS = re.compile(r"^@llvm.global_ctors = (.*)$", re.M)
TRIPLE = re.compile(r'^target triple = "([^"]+)"', re.M)


def kind(entry):
    attrs = (entry[2] or entry[5]).split()
    if entry[1] == "declare" or "external" in attrs or "available_externally" in attrs:
        return "U"
    if "internal" in attrs or "private" in attrs:
        return "d"
    if "common" in attrs:
        return "C"
    if any(attr in ("linkonce_odr", "weak_odr", "weak") for attr in attrs):
        return "W"
    return "D"


def read_ir(path):
    # Darwin suppresses its symbol prefix for __asm__ aliases. Our aliases
    # name C functions and data from other units and need the usual prefix.
    ir = re.sub(r'@"\\01([A-Za-z]\w*)"', r'@\1', path.read_text())
    # Only emit a forced ARM64 vtable if the inline destructor belongs to
    # this unit. Other tables (like ColorPass) still need import resolution.
    if "available_externally" in ir:
        owners = set(re.findall(r"^define linkonce_odr [^@\n]*@_ZN(\w+)D1Ev\(", ir, re.M))
        ir = re.sub(r"^(@_ZTV(\w+) = )available_externally ",
                    lambda m: m[1] + "linkonce_odr " if m[2] in owners else m[0], ir, flags=re.M)
    # Keep named pools visible to the binder while letting the Mach-O
    # linker discard unreachable console startup tables, as ELF does.
    return ir.replace("@llvm.used = ", "@llvm.compiler.used = ")


def symbols(response, files):
    for source, path in files.items():
        for entry in ENTRY.finditer(read_ir(path)):
            name = entry[3] or entry[4]
            if not name.startswith("llvm."):
                yield source, name, kind(entry)


def private_names(image):
    if image.name == "game":
        return {}
    # The two other scenes import the room API directly. Keep those functions
    # public, but give every scene its own prolog, epilog and C++ definitions.
    owned = set(image.defs) | set(image.thunks) | set(image.destructors)
    for source, rules in image.renames.items():
        for old, new in rules.items():
            if source in image.defs.get(old, ()) or old in image.globalize[source]:
                owned.add(new)
    if image.name == "wlp2":
        exports = Path(__file__).resolve().parents[1] / "sdk/wlp2.exports"
        owned.difference_update(re.findall(r"^\s*([A-Za-z]\w*);", exports.read_text(), re.M))
    owned.add("atexit")
    return {name: f"awl_{image.name}_{name}" for name in owned}


def bind_unit(ir, rules, expose, private, strong):
    # More than one recovered declaration can resolve to the same symbol.
    # Opaque pointers let calls keep their own signatures after coalescing.
    declarations = {}
    defined = set()
    overrides = []
    for entry in ENTRY.finditer(ir):
        name = entry[3] or entry[4]
        target = rules.get(name, name)
        if kind(entry) == "U":
            declarations.setdefault(target, []).append(name)
        else:
            defined.add(target)
            if name in strong and kind(entry) == "W":
                overrides.append(entry.start())
    # COFF cannot coalesce a discardable COMDAT with a regular definition.
    # Keep a weak body available for inlining, but emit only the strong copy.
    for start in reversed(overrides):
        end = ir.index("\n", start)
        line = re.sub(r"\b(linkonce_odr|weak_odr|weak)\b", "available_externally", ir[start:end], count=1)
        ir = ir[:start] + line.replace(", comdat,", ",").replace(" comdat ", " ") + ir[end:]
    for target, names in declarations.items():
        for name in names[0 if target in defined else 1:]:
            ir = re.sub(rf"^(?:declare [^@\n]*@{re.escape(name)}\(|@{re.escape(name)} = ).*\n", "", ir, flags=re.M)
    for name in expose:
        ir = ir.replace(f"@{name} = internal ", f"@{name} = ")

    def rename(token):
        if token[1] is None:
            return token[0]
        name = rules.get(token[2], token[2])
        return token[1] + private.get(name, name)

    return TOKEN.sub(rename, ir)


def data_type(initializer):
    # Keep nested aggregate types intact. LLVM computes their size, including
    # target ABI padding, via a one-element getelementptr below.
    depth = 0
    for i, char in enumerate(initializer):
        if char in "[{<":
            depth += 1
        elif char in "]}>":
            depth -= 1
        elif char == " " and not depth:
            return initializer[:i]
    raise ValueError(f"Missing scene initializer for type {initializer}")


def function(name, body):
    return f"define void @{name}() {{\n" + "".join(f"  {op}\n" for op in body) + "  ret void\n}\n"


def reset(ir, name):
    # Keep the original constants (including relocations) as the initial
    # image. This also resets function-local statics and their guard bytes.
    constants, copies = [], []
    for entry in ENTRY.finditer(ir):
        if entry[6] != "global" or entry[4].startswith("llvm.") or kind(entry) == "U":
            continue
        value = ir[entry.end():ir.index("\n", entry.end())].split(", align ", 1)[0]
        size = f"ptrtoint (ptr getelementptr ({data_type(value)}, ptr null, i32 1) to i64)"
        initial = f"@awl.initial.{entry[4]}"
        constants.append(f"{initial} = private constant {value}\n")
        copies.append(f"call void @llvm.memcpy.p0.p0.i64(ptr @{entry[4]}, ptr {initial}, i64 {size}, i1 false)")
    if not copies:
        return ""
    if "declare void @llvm.memcpy.p0.p0.i64(" not in ir:
        constants.append("declare void @llvm.memcpy.p0.p0.i64(ptr, ptr, i64, i1 immarg)\n")
    return "".join(constants) + function(name, copies)


def prepare(image, folder, triple):
    output = folder / "bound" / image.name
    output.mkdir(parents=True, exist_ok=True)
    private = private_names(image)

    strong = {name for name, owners in image.defs.items() if "D" in owners.values()} if "windows" in triple else set()

    def transform(src):
        ir = bind_unit(read_ir(image.files[src]), image.renames[src], image.globalize[src], private, strong)
        stem = src.replace("/", "_")
        prefix = "awl_" + image.name + "_" + re.sub(r"\W", "_", stem)
        reset_name = init_name = None
        if private:
            code = reset(ir, prefix + "_reset")
            if code:
                reset_name = prefix + "_reset"
                ir += code
        if ctors := CTORS.search(ir):
            callbacks = re.findall(rf"i32 65535, ptr @({SYMBOL}), ptr null", ctors[1])
            if not ctors[1].startswith(f"appending global [{len(callbacks)} x "):
                raise ValueError(f"Unexpected constructor list in {src}: {ctors[0]}")
            ir = CTORS.sub("", ir)
            if callbacks:
                init_name = prefix + "_init"
                ir += function(init_name, (f"call void @{cb}()" for cb in callbacks))
        return output / (stem + ".o"), ir, reset_name, init_name

    units = [transform(src) for src in image.link_order()]
    files = {path: ir for path, ir, _, _ in units}
    callbacks = [entry[i] for i in (2, 3) for entry in units if entry[i]]
    name = "awl_" + image.name + "_init"
    sidecar = "".join(f"declare void @{cb}()\n" for cb in callbacks)
    sidecar += function(name, (f"call void @{cb}()" for cb in callbacks))
    if not private:
        # MinGW traverses its CRT initializer list in reverse order. Register
        # one callback that always walks the console's original order.
        sidecar += ("@llvm.global_ctors = appending global [1 x { i32, ptr, ptr }] "
                    "[{ i32, ptr, ptr } { i32 65535, ptr @awl_game_init, ptr null }]\n")
    entries = {private.get(fn, fn): (private.get(body, body), delta, slot)
               for fn, (body, delta, slot) in image.thunks.items()}
    dtors = {private.get(fn, fn): private.get(body, body) for fn, body in image.destructors.items()}
    sidecar += thunks.definitions(entries, dtors, return_this=triple.startswith("arm64-apple-"))
    files[output / "adjustments.o"] = sidecar
    print(image.name, len(image.files), "units,", len(entries), "thunks,",
          sum(map(len, image.renames.values())), "name bindings", flush=True)
    return files


def write(images, folder, compiler, coff_nm):
    folder = folder.resolve()
    first = next(iter(images[0].files.values()))
    target = TRIPLE.search(first.read_text())
    if not target:
        raise ValueError(f"Missing Clang target triple in {first}. Rebuild game-objects with -S -emit-llvm.")
    units = {image.name: prepare(image, folder, target[1]) for image in images}
    if coff_nm:
        import coff
        live = coff.reachable((ir for files in units.values() for ir in files.values()),
                              coff_nm, folder / "host.objects")

    def compile_unit(item):
        path, ir = item
        if coff_nm:
            ir = coff.internalize(ir, live)
        source = path.with_suffix(".ll")
        if not source.exists() or source.read_text() != ir:
            source.write_text(ir)
        if not path.exists() or path.stat().st_mtime_ns < source.stat().st_mtime_ns:
            subprocess.run([compiler, "--target=" + target[1], "-x", "ir", "-O2", "-ffunction-sections",
                            "-fdata-sections", "-Wno-override-module", "-c", source, "-o", path], check=True)

    jobs = min(4, int(os.environ.get("CMAKE_BUILD_PARALLEL_LEVEL") or "4"))
    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as pool:
        for name, files in units.items():
            list(pool.map(compile_unit, files.items()))
            (folder / (name + ".rsp")).write_text("".join(f'"{p.as_posix()}"\n' for p in files))
