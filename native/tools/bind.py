"""Resolve the per-unit retail names against Clang's native symbols.

Many recovered callers have local names for a method or global in another
source file. Use the same import/export records as the PowerPC build. No
instructions, data from a disc, or addresses from a running game are used.
"""

import argparse
import collections
import concurrent.futures
import re
import subprocess
from pathlib import Path

import thunks
from units import IMAGES, units

HERE = Path(__file__).resolve().parent
WEAK = set("WwVv")


def run(*args, stdin=None):
    return subprocess.run(args, text=True, input=stdin, stdout=subprocess.PIPE, check=True).stdout


def demangle(tool, names):
    names = sorted(names)
    text = run(tool, stdin="".join(n + "\n" for n in names))
    return dict(zip(names, text.splitlines(), strict=True))


def key(name):
    # s32/u32 are long on the console and int on LP64. Exclude all adjusting
    # thunks, which must come from Clang for the corresponding native layout.
    if name.startswith("vtable for "):
        name = name[11:] + "::__vtable"
    name = re.sub(r"\blong long\b", "i64", name)
    name = re.sub(r"\blong\b", "int", name)
    name = re.sub(r"\bconst ([a-zA-Z_]\w*(?:::\w+)*)", r"\1 const", name)
    name = re.sub(r"\bunsigned const (char|int|short)", r"unsigned \1 const", name)
    name = re.sub(r"\(\w+(?:::\w+)*\)(?=-?\d)", "", name)
    return re.sub(r"\s+|(?<=\d)u(?=[,>])", "", name)


def choose(candidates, requested=None):
    if len(candidates) == 1:
        return next(iter(candidates))
    # A recovered alias can change the class name. Keep the native
    # constructor/destructor variant across that rename. On Darwin the
    # complete destructor of an abstract class is a trap, and only the
    # base variant accepts the caller's hidden VTT argument.
    if requested and (variant := re.search(r"([CD][012])E", requested)):
        matches = {n for n in candidates if variant[0] in n}
        if len(matches) == 1:
            return next(iter(matches))
    # Calls recovered as plain C functions have no native variant.
    if candidates:
        primary = {n for n in candidates if not re.search(r"([CD]2|D0)E", n)}
        if len(primary) == 1:
            return next(iter(primary))
    return None


def source_name(path):
    return Path(path).with_suffix("").as_posix().rsplit("/src/", 1)[1]


def object_symbols(response, files):
    for line in run("llvm-nm", "--format=posix", "-A", "@" + str(response)).splitlines():
        path, rest = line.split(": ", 1)
        symbol, kind, *_ = rest.split()
        yield source_name(path), symbol, kind


class Image:
    def __init__(self, name, folder, read_symbols=object_symbols):
        self.name = name
        self.units = units(name)
        self.files = {}
        self.defs = collections.defaultdict(dict)
        self.refs = collections.defaultdict(set)
        self.local = collections.defaultdict(lambda: collections.defaultdict(set))
        self.imports = collections.defaultdict(lambda: collections.defaultdict(set))
        self.exports = collections.defaultdict(lambda: collections.defaultdict(set))
        self.renames = collections.defaultdict(dict)
        self.thunks = {}
        self.destructors = {}
        self.globalize = collections.defaultdict(set)
        self.symbols = set()
        self.cw = set()
        response = folder / f"{name}.objects"
        for line in response.read_text().splitlines():
            self.files[source_name(line)] = Path(line)
        if self.files.keys() != self.units.keys():
            raise ValueError(f"Stale object list for {name}. Reconfigure CMake.")
        for source, records in self.units.items():
            for record in records.values():
                for a, b in record.get("imports", {}).items():
                    if not a.startswith((".", "@")):
                        self.imports[source][a].add(b)
                        self.cw.update((a, b))
                originals = set(record.get("symbols", []))
                originals.update(record.get("exports", {}))
                originals.update(record.get("weak_exports", {}))
                for original in originals:
                    if original.startswith((".", "@")):
                        continue
                    alias = record.get("exports", {}).get(original,
                        record.get("weak_exports", {}).get(original, original))
                    self.exports[alias][source].add(original)
                    self.cw.update((original, alias))
        for source, symbol, kind in read_symbols(response, self.files):
            if kind.islower() and kind not in WEAK:
                if kind in "drbt" and symbol.startswith("_ZL"):
                    self.local[source][symbol].add(symbol)
                continue
            self.symbols.add(symbol)
            if body := thunks.parse(symbol):
                self.symbols.add(body[0])
            if kind == "U":
                self.refs[source].add(symbol)
            else:
                self.defs[symbol][source] = kind

    def prepare(self, host, cw):
        self.names = collections.defaultdict(set)
        self.targets = collections.defaultdict(set)
        self.predecessors = collections.defaultdict(list)
        for symbol, providers in self.defs.items():
            strong = [src for src, kind in providers.items() if kind not in WEAK and kind != "C"]
            # ASan groups a strong vtable and its metadata in a COMDAT. LLD
            # keeps the first group, even if it is an uninstrumented weak copy.
            if len(strong) == 1 and "__odr_asan_gen_" + symbol in self.defs:
                for src, kind in providers.items():
                    if kind in WEAK:
                        self.predecessors[src].append(strong[0])
            if len(strong) > 1:
                # Some units include the same helper body but only one was
                # selected for a console symbol. Keep other copies private.
                selected = [src for src in strong if src in self.exports.get(symbol, {})]
                primary = selected[0] if len(selected) == 1 else strong[0]
                for src in strong:
                    if src != primary:
                        prefix = re.sub(r"\W", "_", src)
                        self.renames[src][symbol] = f"awl_local_{prefix}_{symbol}"
            self.names[host[symbol]].add(symbol)
            for src in providers:
                self.local[src][host[symbol]].add(self.renames[src].get(symbol, symbol))
        for alias, entries in self.exports.items():
            for source, originals in entries.items():
                for original in originals:
                    symbols = self.local[source].get(cw[original], ())
                    local_symbol = f"_ZL{len(original)}{original}"
                    if not symbols and local_symbol in self.local[source]:
                        # The matching linker exposes named members of local
                        # data pools to other TUs. Preserve that visibility.
                        identifier = f"awl_pool_{Path(source).stem}_{original}"
                        self.renames[source][local_symbol] = identifier
                        self.globalize[source].add(local_symbol)
                        symbols = (identifier,)
                    self.targets[alias].update(symbols)
        self.edges = collections.defaultdict(set)
        for alias in self.exports:
            self.edges[cw[alias]].add(alias)
        for src, entries in self.imports.items():
            by_key = collections.defaultdict(set)
            for original, aliases in entries.items():
                by_key[cw[original]].update(aliases)
                self.edges[cw[original]].update(aliases)
                for alias in aliases:
                    self.targets[alias].update(self.names.get(cw[original], ()))
            self.imports[src] = by_key

    def resolve(self, alias, cw, requested):
        if alias in self.defs:
            return alias
        result = choose(self.targets.get(alias, set()), requested) or choose(self.names.get(cw[alias], set()), requested)
        if not result and alias.startswith(("GX", "GD", "HSD_", "ps", "C_MTX", "PSMTX", "PSVEC", "C_QUAT")):
            return alias
        return result

    def bind(self, host, cw, game, extra):
        for src, symbols in self.refs.items():
            for raw in symbols:
                if raw in self.defs:
                    continue
                thunk = thunks.parse(raw)
                symbol = thunk[0] if thunk else raw
                if symbol in game.defs and re.search(r"[CD][012]E", symbol) and symbol not in extra:
                    # Base constructors may have a hidden VTT argument. Keep the
                    # exact variant when importing a class from the executable.
                    if thunk:
                        self.thunks[raw] = (symbol, *thunk[1:])
                    continue
                normalized = host[symbol]
                aliases = (self.imports.get(src, {}).get(normalized) or self.edges.get(normalized)
                           or game.edges.get(normalized))
                candidates = set()
                for alias in aliases or (symbol,):
                    target = self.resolve(alias, cw, symbol)
                    if not target and game is not self:
                        target = game.resolve(alias, cw, symbol)
                    if target:
                        candidates.add(target)
                target = extra.get(symbol) or choose(candidates, symbol) or symbol
                if re.search(r"D[12]Ev$", symbol) and target.startswith("Destroy"):
                    self.destructors[symbol] = target
                    target = symbol
                if thunk:
                    self.thunks[raw] = (target, *thunk[1:])
                elif symbol != target:
                    self.renames[src][symbol] = target

    def link_order(self):
        # Preserve input order except where a strong definition must move up.
        emitted = set()

        def visit(src, path):
            if src in emitted:
                return
            if src in path:
                raise ValueError(f"Conflicting ASan COMDAT order: {' -> '.join((*path, src))}")
            for owner in self.predecessors.get(src, ()):
                yield from visit(owner, (*path, src))
            emitted.add(src)
            yield src

        for src in self.files:
            yield from visit(src, ())

    def write(self, folder, target):
        output = folder / "bound" / self.name
        output.mkdir(parents=True, exist_ok=True)

        def transform(src):
            original = self.files[src]
            if not (bindings := self.renames.get(src)):
                return original
            path = output / (src.replace("/", "_") + ".o")
            rules = path.with_suffix(".names")
            content = "".join(f"{a} {b}\n" for a, b in sorted(bindings.items()))
            if not rules.exists() or rules.read_text() != content:
                rules.write_text(content)
            if not path.exists() or path.stat().st_mtime_ns < max(original.stat().st_mtime_ns, rules.stat().st_mtime_ns):
                expose = ["--globalize-symbol=" + n for n in sorted(self.globalize[src])]
                run("llvm-objcopy", *expose, "--redefine-syms=" + str(rules), original, path)
            return path

        response = output / "inputs"
        with concurrent.futures.ThreadPoolExecutor(max_workers=8) as pool:
            files = list(pool.map(transform, self.link_order()))
        thunks.emit(output / "adjustments.o", self.thunks, self.destructors, target)
        files.append(output / "adjustments.o")
        response.write_text("".join(f'"{f}"\n' for f in files))
        run("ld.lld", "-r", "@" + str(response), "-o", folder / (self.name + ".o"))
        print(self.name, len(self.files), "units,", len(self.thunks), "thunks,", sum(map(len, self.renames.values())), "name bindings")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("folder", type=Path)
    parser.add_argument("--cw", required=True)
    parser.add_argument("--cxxfilt", default="llvm-cxxfilt")
    parser.add_argument("--compiler", help="Lower relocatable LLVM IR for statically linked scenes")
    parser.add_argument("--target", help="Clang target triple for ELF adjustment thunks")
    parser.add_argument("--coff-nm", help="Read required game symbols from the native COFF objects")
    args = parser.parse_args()
    read_symbols = object_symbols
    if args.compiler:
        import static_images
        read_symbols = static_images.symbols
    images = [Image(k, args.folder, read_symbols) for k in IMAGES]
    names = set.union(*(i.symbols for i in images))
    host = {n: key(s) for n, s in demangle(args.cxxfilt, names).items()}
    originals = set.union(*(i.cw for i in images))
    cw = {n: key(s) for n, s in demangle(args.cw, originals).items()}
    for name, normalized in host.items():
        cw.setdefault(name, normalized)
    for image in images:
        image.prepare(host, cw)
    for image in images:
        extra = {}
        for path in [HERE / "bindings.txt", *sorted(HERE.glob("*.bindings"))]:
            for line in path.read_text().splitlines():
                if parts := line.partition("#")[0].split():
                    scope, source, target = parts
                    if scope in ("*", image.name):
                        if extra.setdefault(source, target) != target:
                            raise ValueError(f"Conflicting {image.name} binding for {source} in {path}")
        image.bind(host, cw, images[0], extra)
        if not args.compiler:
            image.write(args.folder, args.target)
    if args.compiler:
        static_images.write(images, args.folder, args.compiler, args.coff_nm)


if __name__ == "__main__":
    main()
