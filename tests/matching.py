"""Check linked binaries, source coverage and weak data against a local GYWEE9 disc."""

import argparse
import hashlib
import json
import struct
from collections import Counter, defaultdict
from pathlib import Path

from retail import Dol
from tools.elf import SHF_ALLOC, SHF_EXECINSTR, SHT_NOBITS, STB_WEAK, ObjectFile
from tools.setup_disc import extract

BUILD = Path("build/GYWEE9")
UNASSIGNED_BSS = {0x802ED414: 16, 0x802FC33C: 12}


def check_outputs(image: Path) -> None:
    with image.open("rb") as disc:
        original = {Path(name).name: data for name, data in extract(disc).items()}
    for line in Path("config/GYWEE9/build.sha1").read_text().splitlines():
        digest, output = line.split()
        path = Path(output)
        rebuilt = path.read_bytes()
        assert rebuilt == original.pop(path.name), f"{output} differs from the disc"
        assert hashlib.sha1(rebuilt).hexdigest() == digest, f"Incorrect SHA-1 for {output}"
    assert not original, f"Missing build outputs for {list(original)}"
    print("Verified the DOL and three RELs byte for byte against the original disc")


def data_relocations(obj: ObjectFile, index: int) -> Counter:
    return Counter((r.offset, r.kind, obj.symbols[r.symbol].name, r.addend)
                   for r in obj.relocations.get(index, []))


def check_pooled_data(dol: Dol, address: int, source: ObjectFile, reference: ObjectFile) -> int:
    """MWLD coalesces duplicate weak tables, leaving zeroes in their original pools."""
    i, = (i for i, s in enumerate(source.sections) if s.name == ".data")
    j, = (j for j, s in enumerate(reference.sections) if s.name == ".data")
    section = source.sections[i]
    assert section == reference.sections[j], f"Different data at {address:#x}"
    compiled = data_relocations(source, i)
    expected = data_relocations(reference, j)
    assert expected <= compiled, f"Wrong or missing relocation at {address:#x}"
    extra = compiled - expected
    assert extra, f"Unexplained object difference at {address:#x}"
    weak = [s for s in source.members(i) if s.binding == STB_WEAK]
    retail = dol.read(address, len(section.data))
    for offset, kind, name, addend in extra:
        owner, = (s for s in weak if s.value <= offset and offset + 4 <= s.value + s.size)
        assert kind == 1 and addend == 0, (hex(address + offset), name)
        assert not any(retail[owner.value:owner.value + owner.size]), (hex(address), owner.name)
    return len(section.data)


def check_code_ranges(dol: Dol, units: list[dict]) -> None:
    """Account for every byte of executable sections, including gaps outside objdiff's count."""
    ranges = defaultdict(list)
    for unit in units:
        module = unit["metadata"]["module_name"]
        for fn in unit.get("functions", []):
            assert fn.get("fuzzy_match_percent") == 100, fn["name"]
            ranges[module].append((int(fn["metadata"]["virtual_address"]), int(fn["size"])))
        if unit["name"] == "main/sdk/ExceptionVectors":
            section, = unit["sections"]
            assert section["name"] == ".init" and unit["metadata"]["complete"]
            ranges[module].append((int(section["metadata"]["virtual_address"]), int(section["size"])))

    # MWLD appends _rom_copy_info and _bss_init_info to .init. The 16-byte
    # alignment of TRKAccessFile also leaves three zero words in .text.
    ranges["main"].extend([(0x8000561C, 0x84), (0x800056A0, 0x20), (0x80234C24, 12)])
    assert dol.read(0x80234C24, 12) == bytes(12)
    sections = {"main": [(base, size) for _, base, size in dol.sections[:7] if size]}
    for module in ("wlp0", "wlp1", "wlp2"):
        # Each REL has one executable section. Its function offsets start at zero.
        rel = (BUILD / module / f"{module}.rel").read_bytes()
        count, table = struct.unpack_from(">II", rel, 12)
        entries = struct.iter_unpack(">II", rel[table:table + count * 8])
        length, = (size for offset, size in entries if offset & 1)
        sections[module] = [(0, length)]
    assert ranges.keys() == sections.keys()
    for module, spans in sections.items():
        remaining = sorted(ranges[module], reverse=True)
        for start, length in sorted(spans):
            cursor = start
            while cursor < start + length:
                address, size = remaining.pop()
                assert address == cursor and size > 0, f"Gap or overlap in {module} at {cursor:#x}"
                cursor += size
            assert cursor == start + length, f"Overrun in {module} at {cursor:#x}"
        assert not remaining, f"Unexpected executable ranges in {module}"
    print("Verified complete coverage of the DOL and REL executable sections")


def check_dvd_images(dol: Dol, images: ObjectFile, address: int) -> int:
    """Check that each TPL entry in the compiled header names one complete I4 image."""
    palette = ObjectFile(BUILD / "src/game/DvdErrorPalette.o")
    header, = (s for s in palette.symbols if s.name == "dvdErrorPalette")
    tpl = palette.sections[header.section].data
    assert header.value == 0 and header.size == len(tpl) == 0x100
    index, = (i for i, s in enumerate(images.sections) if s.name == ".rodata")
    pixels = images.sections[index].data
    assert address == 0x80256C00 + len(tpl)
    assert tpl + pixels == dol.read(0x80256C00, len(tpl) + len(pixels))
    slots = [
        ("dvdErrorCoverOpenI4", 576, 72),
        ("dvdErrorInsertDiscI4", 576, 48),
        ("dvdErrorRetryI4", 528, 72),
        ("dvdErrorFatalI4", 504, 96),
        ("dvdErrorBusyI4", 288, 24),
    ]
    magic, count, table = struct.unpack_from(">III", tpl)
    assert (magic, count, table) == (0x20AF30, len(slots), 12)
    cursor = 0
    for i, (symbol, slot) in enumerate(zip(images.members(index), slots, strict=True)):
        image, clut = struct.unpack_from(">II", tpl, table + 8 * i)
        assert image == table + count * 8 + i * 36 and clut == 0, symbol.name
        height, width, fmt, offset = struct.unpack_from(">HHII", tpl, image)
        assert (symbol.name, width, height) == slot and fmt == 0, symbol.name
        assert symbol.value == cursor == offset - len(tpl), symbol.name
        # GX_TF_I4 stores each 8 by 8 tile in 32 bytes.
        assert symbol.size == ((width + 7) // 8) * ((height + 7) // 8) * 32, symbol.name
        cursor += symbol.size
    assert cursor == len(pixels) == 81216
    print(f"Verified all {count} DVD error images against the compiled TPL header and disc")
    return cursor


def check_sources(dol: Dol) -> None:
    report = json.loads((BUILD / "report.json").read_text())
    units = {u["name"]: u for u in json.loads(Path("objdiff.json").read_text())["units"]}
    totals = report["measures"]
    assert totals["total_functions"] == totals["matched_functions"] == 15328
    assert totals["total_code"] == totals["matched_code"] == totals["complete_code"] == "2945736"
    check_code_ranges(dol, report["units"])
    program = (BUILD / "dsp/musyx.bin").read_bytes()
    assert program == dol.read(0x802E3DA0, 0x19E0), "DSP program differs from the disc"
    assert len(program) == int.from_bytes(dol.read(0x80348CD0, 2), "big"), "Incorrect DSP task size"
    print(f"Verified {len(program):,} bytes of MusyX DSP firmware compiled from C")
    pooled = bss = assets = 0
    for unit in report["units"]:
        name = unit["name"]
        paths = units.pop(name)
        meta = unit["metadata"]
        if not meta.get("complete"):
            # The original object may supply assets or reserve BSS, never instructions.
            assert not unit.get("functions") and "base_path" not in paths, name
            obj = ObjectFile(Path(paths["target_path"]))
            section, = (s for s in obj.sections if s.flags & SHF_ALLOC)
            assert not section.flags & SHF_EXECINSTR, name
            if meta["auto_generated"]:
                assert section.name == ".bss" and section.kind == SHT_NOBITS, name
                address = int(unit["sections"][0]["metadata"]["virtual_address"])
                assert meta["module_name"] == "main" and len(section.data) == UNASSIGNED_BSS.get(address), name
                bss += len(section.data)
            else:
                assert name == "main/assets/DvdErrorImages", name
                assert section.name == ".rodata", name
                address = int(unit["sections"][0]["metadata"]["virtual_address"])
                assets += check_dvd_images(dol, obj, address)
            continue
        assert not meta["auto_generated"] and Path(meta["source_path"]).is_file(), name
        assert Path(paths["base_path"]).is_file() and paths["base_path"] != paths["target_path"], name
        for section in unit.get("sections", []):
            if section.get("fuzzy_match_percent") != 100:
                assert section["name"] == ".data" and meta["module_name"] == "main", name
                pooled += check_pooled_data(dol, int(section["metadata"]["virtual_address"]),
                                            ObjectFile(Path(paths["base_path"])),
                                            ObjectFile(Path(paths["target_path"])))
    assert not units and bss <= sum(UNASSIGNED_BSS.values())
    assert int(totals["matched_data"]) + pooled == int(totals["complete_data"])
    assert int(totals["complete_data"]) + bss + assets == int(totals["total_data"])
    print(f"Verified {totals['matched_functions']:,} matched functions, {pooled:,} bytes in weak "
          f"data pools, {assets:,} disc asset bytes and {bss} bytes of unassigned BSS")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path, nargs="?", default=Path("orig/GYWEE9/game.iso"))
    args = parser.parse_args()
    check_outputs(args.image)
    with args.image.open("rb") as disc:
        check_sources(Dol(disc))
