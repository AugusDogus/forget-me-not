"""Place complete compiler-emitted symbols in retail link order.

Only reads a relocatable compiler object and a symbol manifest. No reference
binary is used. Function bodies and relocation types pass through unchanged.
"""

import argparse
import json
from dataclasses import replace
from pathlib import Path
from struct import Struct

from elf import (
    HEADER, RELA, SECTION, SYMBOL, SHF_ALLOC, SHT_NOBITS, SHT_PROGBITS, SHT_RELA, SHT_STRTAB,
    SHT_SYMTAB, STB_GLOBAL, STB_LOCAL, STB_WEAK, STT_OBJECT, STT_SECTION,
    ObjectFile, Relocation, Section, Symbol,
)


# CodeWarrior .comment includes one record per ELF symbol, including index zero.
# See decomp-toolkit src/util/comment.rs (MWComment and CommentSym).
MW_HEADER_SIZE = 0x2C
MW_SYMBOL = Struct(">IBBxx")
MW_POOLED = 0x10
MW_ACTIVE = 0x08
MW_WEAK = 0x0D


def data_pool(
    source: ObjectFile, sections: list[Section], members: list[Symbol],
    pending: list[tuple[int, Relocation]], names: dict[str, str],
) -> tuple[bytes, dict[str, tuple[int, int, int]]]:
    """Keep a compiler-emitted data pool together when splitting a translation unit."""
    comment = next((s.data for s in source.sections if s.name == ".comment"), b"")
    if (not comment.startswith(b"CodeWarrior") or len(comment) < MW_HEADER_SIZE
            or comment[0x0B] not in (8, 10, 11, 13, 14, 15)
            or comment[0x14] != MW_HEADER_SIZE or comment[0x10] not in (0, 1)
            or len(comment) != MW_HEADER_SIZE + len(source.symbols) * MW_SYMBOL.size):
        raise ValueError("pooled_data requires CodeWarrior .comment symbol records")
    records = list(MW_SYMBOL.iter_unpack(comment[MW_HEADER_SIZE:]))
    # A trailing #pragma pool_data off clears the header flag even when
    # earlier code emitted a pooled anchor. The symbol flag identifies it.
    anchors = [sym for sym, (_, _, flags) in zip(source.symbols, records)
               if flags & MW_POOLED and sym.kind == 0 and sym.binding == STB_LOCAL
               and sym.value == 0 and sym.size == 0 and sym.name.startswith("...data.")
               and 0 < sym.section < len(source.sections)
               and source.sections[sym.section].name == ".data"]
    if len(anchors) != 1:
        raise ValueError("pooled_data requires a compiler-emitted .data pool anchor")
    anchor = anchors[0]
    target = next((i for i, s in enumerate(sections, 1) if s.name == ".data"), None)
    if target is None:
        raise ValueError("pooled_data requires a selected .data section")
    # The label belongs to the pool. A split can omit its first object while
    # keeping later members. Reuse the compiler's label at the split base.
    selected = next((sym for sym in members if sym.name == anchor.name), None)
    if selected is None:
        if anchor.name in names or any(source.symbols[r.symbol] == anchor for _, r in pending):
            raise ValueError("Cannot relocate a referenced or exported .data pool anchor")
        members.append(replace(anchor, section=target))
    elif selected.section != target or selected.value != 0:
        raise ValueError("Cannot move a selected .data pool anchor away from the start")
    original = {sym.name: record for sym, record in zip(source.symbols, records)
                if sym.name and 0 < sym.section < len(source.sections)}
    by_name = {names.get(sym.name, sym.name): original[sym.name]
               for sym in members if sym.name in original}
    return comment[:MW_HEADER_SIZE + MW_SYMBOL.size], by_name


def pack_comment(header: bytes, records: dict[str, tuple[int, int, int]],
                 sections: list[Section], symbols: list[Symbol]) -> bytes:
    """Reindex metadata after exports, local sorting and import resolution."""
    out = bytearray(header)
    for sym in symbols:
        if not sym.section:
            record = (0, 0, 0)
        elif sym.kind == STT_SECTION or sections[sym.section - 1].name == ".ctors":
            record = (sections[sym.section - 1].align, 0, 0)
        else:
            align, visibility, flags = records[sym.name]
            if sym.binding != STB_WEAK and visibility == MW_WEAK:
                visibility = 0
            # A split can move the users of the pool label to another object.
            if flags & MW_POOLED and sections[sym.section - 1].name == ".data":
                flags |= MW_ACTIVE
            record = (align, visibility, flags)
        out.extend(MW_SYMBOL.pack(*record))
    return bytes(out)


def add_string(table: bytearray, text: str) -> int:
    offset = len(table)
    table.extend(text.encode("latin-1") + b"\0")
    return offset


def pack_object(source: ObjectFile, sections: list[Section], symbols: list[Symbol],
                relocs: dict[int, list[Relocation]], comment: bytes | None = None) -> bytes:
    """Write a relocatable object. Section and symbol indices are one-based."""
    out = bytearray(HEADER.size)
    section_headers = [bytes(SECTION.size)]
    section_names = bytearray(b"\0")
    strings = bytearray(b"\0")
    table = bytearray(SYMBOL.size)
    for sym in symbols:
        table.extend(SYMBOL.pack(add_string(strings, sym.name), sym.value, sym.size,
                                 sym.binding << 4 | sym.kind, 0, sym.section))

    def emit(name: str, data: bytes, kind: int, flags: int = 0, align: int = 1,
             link: int = 0, info: int = 0, stride: int = 0) -> None:
        out.extend(bytes(-len(out) % align))
        section_headers.append(SECTION.pack(
            add_string(section_names, name), kind, flags, 0, len(out), len(data),
            link, info, align, stride))
        if kind != SHT_NOBITS:
            out.extend(data)

    for section in sections:
        emit(section.name, section.data, section.kind, section.flags, section.align)
    symtab = len(sections) + len(relocs) + 1
    for index, entries in relocs.items():
        data = b"".join(RELA.pack(r.offset, r.symbol << 8 | r.kind, r.addend)
                        for r in entries)
        emit(".rela" + sections[index - 1].name, data, SHT_RELA, align=4,
             link=symtab, info=index, stride=RELA.size)
    first_global = 1 + sum(s.binding == 0 for s in symbols)
    emit(".symtab", bytes(table), SHT_SYMTAB, align=4, link=symtab + 1,
         info=first_global, stride=SYMBOL.size)
    emit(".strtab", bytes(strings), SHT_STRTAB)
    if comment is not None:
        emit(".comment", comment, SHT_PROGBITS, stride=1)
    # Include this final section's own name in its contents.
    emit(".shstrtab", bytes(section_names) + b".shstrtab\0", SHT_STRTAB)
    out.extend(bytes(-len(out) % 4))
    header = list(source.header)
    header[6], header[12], header[13] = len(out), len(section_headers), len(section_headers) - 1
    HEADER.pack_into(out, 0, *header)
    return bytes(out) + b"".join(section_headers)


def layout(source: ObjectFile, moves: dict[str, str], selection: list[str] | None = None,
           imports: dict[str, str | list] | None = None,
           exports: dict[str, str] | None = None,
           alignments: dict[str, int] | None = None,
           weak_exports: dict[str, str] | None = None, pooled_data: bool = False) -> bytes:
    if type(pooled_data) is not bool:
        raise ValueError("Expected a boolean for pooled_data")
    sections = []
    members = []
    pending = []
    exports = {} if exports is None else exports
    weak_exports = {} if weak_exports is None else weak_exports
    for field, mapping in (("exports", exports), ("weak_exports", weak_exports)):
        if not isinstance(mapping, dict) or not all(
            isinstance(key, str) and isinstance(name, str) and key and name
            for key, name in mapping.items()
        ):
            raise ValueError(f"Expected compiler symbol to link name mappings in {field}")
    if exports.keys() & weak_exports.keys():
        raise ValueError("Cannot export a symbol as both global and weak")
    if not isinstance(moves, dict) or not all(
        isinstance(key, str) and isinstance(name, str) and key and name and key != name
        for key, name in moves.items()
    ):
        raise ValueError("Invalid move_before declaration")
    remaining = moves.copy()
    if alignments is None:
        alignments = {}
    if not isinstance(alignments, dict) or not all(
        isinstance(name, str) and type(value) is int and value in (1, 2, 4, 8, 16, 32)
        for name, value in alignments.items()
    ):
        raise ValueError("Expected section or object names and power-of-two alignments up to 32")
    alignments = alignments.copy()
    if selection is not None and (not isinstance(selection, list) or
                                  not all(isinstance(name, str) and name for name in selection)):
        raise ValueError("Expected a list of object symbols")
    order = {name: i for i, name in enumerate(selection or [])}
    requested = set(order)
    if selection is not None and (not selection or len(requested) != len(selection)):
        raise ValueError("Expected a nonempty list of distinct object symbols")
    for index, section in enumerate(source.sections):
        if not section.flags & SHF_ALLOC or not section.data:
            continue
        group = source.members(index)
        # CodeWarrior emits the static initializer list without an object symbol.
        if section.name == ".ctors" and not group:
            group = [Symbol(section.name, 0, len(section.data), STB_LOCAL, STT_OBJECT, index)]
        # A pooled section must stay intact. Its code can address every
        # member relative to one base, including anonymous C++ constants.
        whole = selection is None or section.name in requested
        if whole:
            requested.discard(section.name)
        else:
            group = [s for s in group if s.name in requested]
            if not group:
                continue
            group.sort(key=lambda s: order[s.name])
            requested.difference_update(s.name for s in group)
        names = [s.name for s in group]
        for name, before in moves.items():
            if name in names:
                item = group.pop(names.index(name))
                names.remove(name)
                group.insert(names.index(before), item)
                names.insert(names.index(before), name)
                del remaining[name]
        data = bytearray()
        target = len(sections) + 1
        # A split table of pointers need not retain a neighboring double's alignment.
        default = 4 if all(s.name.startswith("__vt__") for s in group) else section.align
        align = alignments.pop(section.name, default)
        for sym in group:
            end = sym.value + sym.size
            if end > len(section.data):
                raise ValueError(f"{sym.name} extends past the end of {section.name}")
            # Reordering selected data objects can move a double after an odd
            # number of floats. Align it before assigning labels and relocations.
            if sym.name in alignments:
                boundary = alignments.pop(sym.name)
                if whole or sym.kind != STT_OBJECT or boundary > align or sym.value % boundary:
                    raise ValueError(f"Invalid object alignment for {sym.name} in {section.name}")
                data.extend(bytes(-len(data) % boundary))
            members.append(replace(sym, value=len(data), section=target))
            # PowerPC assembly routines can export additional entry points.
            for label in source.symbols:
                if (label.section == index and label.kind == 0 and label.name
                        and label.size == 0 and sym.value <= label.value < end):
                    members.append(replace(label, value=len(data) + label.value - sym.value,
                                           section=target))
            for r in source.relocations.get(index, []):
                if sym.value <= r.offset < end:
                    pending.append((target, replace(r, offset=r.offset - sym.value + len(data))))
            data.extend(section.data[sym.value:end])
        if whole and len(data) != len(section.data):
            raise ValueError(f"Cannot reorder {section.name} with padding or overlapping symbols")
        sections.append(replace(section, data=bytes(data), align=align))
    if alignments:
        raise ValueError(f"Alignment given for missing sections or objects: {sorted(alignments)}")
    if remaining:
        raise ValueError(f"Symbols to move not found: {list(remaining)}")
    if requested:
        raise ValueError(f"Missing compiler symbols: {sorted(requested)}")
    return bind(source, sections, members, pending, imports or {}, exports, weak_exports, pooled_data)


def parse_import(value: str | list) -> tuple[str, int]:
    if isinstance(value, str) and value:
        return value, 0
    if (isinstance(value, list) and len(value) == 2 and isinstance(value[0], str)
            and value[0] and type(value[1]) is int and -(1 << 31) <= value[1] < (1 << 31)):
        return value[0], value[1]
    raise ValueError(f"Expected a symbol or [symbol, offset], got {value!r}")


def bind(source: ObjectFile, sections: list[Section], members: list[Symbol],
         pending: list[tuple[int, Relocation]], imports: dict[str, str | list],
         exports: dict[str, str], weak_exports: dict[str, str], pooled_data: bool) -> bytes:
    """Resolve references by symbol. Never supply instruction words or addresses."""
    if not isinstance(imports, dict):
        raise ValueError("Expected a mapping of imported symbols")
    aliases = {key: parse_import(value) for key, value in imports.items()}
    names = {**exports, **weak_exports}
    metadata = data_pool(source, sections, members, pending, names) if pooled_data else None
    available = {s.name for s in members}
    if available.intersection(aliases):
        raise ValueError("A selected definition cannot be imported")
    missing = names.keys() - available
    if missing:
        raise ValueError(f"Missing exported symbols: {sorted(missing)}")
    # Keep compiler-generated weak vtables coalescible under their shared
    # link names. Never turn strong definitions or local storage into weak ones.
    for i, sym in enumerate(members):
        if sym.name in weak_exports:
            if sym.binding != STB_WEAK:
                raise ValueError(f"{sym.name} is not a compiler-emitted weak symbol")
            members[i] = replace(sym, name=weak_exports[sym.name])
        elif sym.name in exports:
            members[i] = replace(sym, name=exports[sym.name], binding=STB_GLOBAL)
    members.sort(key=lambda s: s.binding != 0)
    # CodeWarrior uses section symbols when linking the exception tables.
    # Keep these local and ahead of the named symbols, as in compiler output.
    section_symbols = [
        Symbol("", 0, 0, STB_LOCAL, STT_SECTION, i)
        for i in range(1, len(sections) + 1)
    ]
    indices = {s.name: i for i, s in enumerate(members, len(section_symbols) + 1)}
    if len(indices) != len(members):
        raise ValueError("Cannot link duplicate symbol names")
    relocations: dict[int, list[Relocation]] = {}
    used = set()
    for section, reloc in pending:
        sym = source.symbols[reloc.symbol]
        name, offset = aliases.get(sym.name, (names.get(sym.name, sym.name), 0))
        used.add(sym.name)
        if name not in indices:
            if not name or (sym.section and sym.binding == 0 and sym.name not in aliases):
                raise ValueError(f"Missing symbol for relocation to {sym.name}")
            members.append(Symbol(name, 0, 0, STB_GLOBAL, 0, 0))
            indices[name] = len(section_symbols) + len(members)
        addend = reloc.addend + offset
        if not -(1 << 31) <= addend < (1 << 31):
            raise ValueError(f"Relocation offset for {name} is outside signed 32-bit range")
        relocations.setdefault(section, []).append(
            replace(reloc, symbol=indices[name], addend=addend))
    if aliases.keys() - used:
        raise ValueError(f"Unused imports: {sorted(aliases.keys() - used)}")
    symbols = section_symbols + members
    comment = pack_comment(*metadata, sections, symbols) if metadata else None
    return pack_object(source, sections, symbols, relocations, comment)


def apply_manifest(source: ObjectFile, spec: dict, unit: str) -> bytes:
    if "units" in spec:
        entry = spec["units"][unit]
        if isinstance(entry, dict):
            spec = entry
        else:
            spec = {**spec, "symbols": entry}
    unknown = spec.keys() - {
        "symbols", "move_before", "imports", "exports", "weak_exports", "units", "align", "pooled_data",
    }
    if unknown:
        raise ValueError(f"Unknown manifest keys: {sorted(unknown)}")
    return layout(source, spec.get("move_before", {}), spec.get("symbols"),
                  spec.get("imports"), spec.get("exports"), spec.get("align"),
                  spec.get("weak_exports"), spec.get("pooled_data", False))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("original", type=Path)
    parser.add_argument("outputs", type=Path, nargs="+")
    args = parser.parse_args()
    spec = json.loads(args.manifest.read_text())
    obj = ObjectFile(args.original)
    for output in args.outputs:
        output.write_bytes(apply_manifest(obj, spec, output.stem))
