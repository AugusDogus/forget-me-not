"""Exercise the linker layout step without a game image or compiler installation."""

import sys
import tempfile
import unittest
from pathlib import Path
from struct import iter_unpack, pack
from types import SimpleNamespace

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from elf import (
    HEADER, SECTION, SHF_ALLOC, SHF_EXECINSTR, SHT_PROGBITS, STB_GLOBAL,
    STB_LOCAL, STB_WEAK, STT_FUNC, STT_OBJECT, STT_SECTION, ObjectFile, Relocation, Section, Symbol,
)
from layout import apply_manifest, layout, pack_object


class LayoutTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.path = Path(temp.name) / "unit.o"
        header = (
            b"\x7fELF\x01\x02\x01" + bytes(9), 1, 20, 1, 0, 0, 0, 0,
            HEADER.size, 0, 0, SECTION.size, 0, 0,
        )
        text = Section(".text", SHT_PROGBITS, SHF_ALLOC | SHF_EXECINSTR, 4, b"AAAABBBBCCCC")
        symbols = [
            Symbol("local", 0, 4, STB_LOCAL, STT_FUNC, 1),
            Symbol("public", 4, 8, STB_GLOBAL, STT_FUNC, 1),
            Symbol("entry", 8, 0, STB_GLOBAL, 0, 1),
            Symbol("outside", 0, 0, STB_GLOBAL, 0, 0),
        ]
        relocations = {1: [
            Relocation(0, 10, 2, 0),
            Relocation(4, 10, 1, 0),
            Relocation(10, 4, 4, -2),
        ]}
        self.source = self.read(pack_object(SimpleNamespace(header=header), [text], symbols, relocations))

    def read(self, data):
        self.path.write_bytes(data)
        return ObjectFile(self.path)

    def references(self, obj):
        return [(r.offset, r.kind, obj.symbols[r.symbol].name, r.addend)
                for r in obj.relocations[1]]

    def test_move_preserves_bodies_labels_and_relocations(self):
        obj = self.read(layout(self.source, {"public": "local"}))
        self.assertEqual(obj.sections[1].data, b"BBBBCCCCAAAA")
        section_symbols = [s for s in obj.symbols if s.kind == STT_SECTION]
        self.assertEqual(section_symbols, [Symbol("", 0, 0, STB_LOCAL, STT_SECTION, 1)])
        offsets = {s.name: s.value for s in obj.symbols if s.section == 1 and s.name}
        self.assertEqual(offsets, {"public": 0, "entry": 4, "local": 8})
        self.assertEqual(self.references(obj), [
            (0, 10, "local", 0), (6, 4, "outside", -2), (8, 10, "public", 0),
        ])

    def test_partition_binds_external_symbols_and_offsets(self):
        manifest = {"units": {"part": {
            "symbols": ["public"],
            "exports": {"public": "renamed"},
            "imports": {"local": "sibling", "outside": ["table", 12]},
        }}}
        obj = self.read(apply_manifest(self.source, manifest, "part"))
        self.assertEqual(obj.sections[1].data, b"BBBBCCCC")
        self.assertEqual(self.references(obj), [(0, 10, "sibling", 0), (6, 4, "table", 10)])
        self.assertEqual(obj.members(1)[0].name, "renamed")

    def test_local_export_and_internal_reference(self):
        obj = self.read(layout(self.source, {}, exports={"local": "shared"}))
        self.assertEqual(self.references(obj)[1][2], "shared")
        self.assertEqual(obj.members(1)[0].binding, STB_GLOBAL)

    def test_weak_vtable_rename_preserves_linker_coalescing(self):
        data = Section(".data", SHT_PROGBITS, SHF_ALLOC, 4, bytes(12))
        table = Symbol("__vt__4Task", 0, 12, STB_WEAK, STT_OBJECT, 1)
        source = self.read(pack_object(self.source, [data], [table], {
            1: [Relocation(8, 1, 1, 4)],
        }))
        spec = {"weak_exports": {table.name: "taskTable"}}
        obj = self.read(apply_manifest(source, spec, "unit"))
        self.assertEqual(obj.members(1), [Symbol("taskTable", 0, 12, STB_WEAK, STT_OBJECT, 1)])
        self.assertEqual(self.references(obj), [(8, 1, "taskTable", 4)])
        with self.assertRaises(ValueError):
            apply_manifest(source, {**spec, "exports": {table.name: "other"}}, "unit")

    def pool_fixture(self, *, pooled=True, pool_flag=1):
        data = Section(".data", SHT_PROGBITS, SHF_ALLOC, 8, b"ABCDEF12" + bytes(12))
        text = Section(".text", SHT_PROGBITS, SHF_ALLOC | SHF_EXECINSTR, 4, b"TEST")
        symbols = [
            Symbol("...data.0", 0, 0, STB_LOCAL, 0, 1),
            Symbol("@1", 0, 4, STB_LOCAL, STT_OBJECT, 1),
            Symbol("live", 4, 4, STB_GLOBAL, STT_OBJECT, 1),
            Symbol("table", 8, 12, STB_WEAK, STT_OBJECT, 1),
            Symbol("method", 0, 4, STB_GLOBAL, STT_FUNC, 2),
        ]
        header = bytearray(0x2C)
        header[:12] = b"CodeWarrior\x0a"
        header[0x10] = pool_flag
        header[0x14] = len(header)
        entries = [
            (0, 0, 0), (1, 0, 0x10 if pooled else 0), (4, 0, 0),
            (4, 0, 8), (4, 0xD, 0), (4, 0, 0),
        ]
        comment = header + b"".join(pack(">IBBxx", *entry) for entry in entries)
        return self.read(pack_object(self.source, [data, text], symbols, {
            1: [Relocation(16, 1, 5, 0)], 2: [Relocation(0, 4, 1, 0)],
        }, comment))

    def test_split_pool_retains_weak_metadata_in_new_symbol_order(self):
        source = self.pool_fixture()
        spec = {
            "symbols": ["live", "table"],
            "weak_exports": {"table": "base"},
            "imports": {"method": "target"},
            "align": {".data": 4},
            "pooled_data": True,
        }
        obj = self.read(apply_manifest(source, spec, "unit"))
        self.assertEqual(obj.sections[1].data, source.sections[1].data[4:])
        self.assertEqual(self.references(obj), [(12, 1, "target", 0)])
        self.assertEqual([sym.name for sym in obj.symbols],
                         ["", "", "...data.0", "live", "base", "target"])
        self.assertEqual(obj.symbols[2], Symbol("...data.0", 0, 0, STB_LOCAL, 0, 1))
        comment = next(s for s in obj.sections if s.name == ".comment")
        original = next(s for s in source.sections if s.name == ".comment")
        self.assertEqual(comment.data[:0x2C], original.data[:0x2C])
        self.assertEqual(list(iter_unpack(">IBBxx", comment.data[0x2C:])), [
            (0, 0, 0), (4, 0, 0), (1, 0, 0x18),
            (4, 0, 8), (4, 0xD, 0), (0, 0, 0),
        ])

    def test_local_pool_with_pooling_disabled_at_end_of_file(self):
        source = self.pool_fixture(pool_flag=0)
        obj = self.read(layout(source, {}, pooled_data=True))
        comment = next(s for s in obj.sections if s.name == ".comment")
        self.assertEqual(comment.data[0x10], 0)
        self.assertIn("...data.0", [sym.name for sym in obj.symbols])
        with self.assertRaisesRegex(ValueError, "CodeWarrior"):
            layout(self.pool_fixture(pool_flag=2), {}, pooled_data=True)

    def test_compiler_pool_keeps_renamed_anchor_and_global_promotion(self):
        source = self.pool_fixture()
        spec = {"exports": {"...data.0": "pool", "table": "strong"}, "pooled_data": True}
        obj = self.read(apply_manifest(source, spec, "unit"))
        comment = next(s for s in obj.sections if s.name == ".comment")
        records = dict(zip((sym.name for sym in obj.symbols),
                           iter_unpack(">IBBxx", comment.data[0x2C:])))
        self.assertEqual(records["pool"], (1, 0, 0x18))
        self.assertEqual(records["strong"], (4, 0, 0))
        self.assertNotIn("...data.0", records)
        plain = self.read(apply_manifest(source, {}, "unit"))
        self.assertFalse(any(s.name == ".comment" for s in plain.sections))

    def test_pooling_requires_real_compiler_anchor_and_data_section(self):
        source = self.pool_fixture()
        for opt in (1, None, "yes"):
            with self.subTest(opt=opt), self.assertRaisesRegex(ValueError, "boolean"):
                apply_manifest(source, {"pooled_data": opt}, "unit")
        with self.assertRaisesRegex(ValueError, "CodeWarrior"):
            layout(self.source, {}, pooled_data=True)
        with self.assertRaisesRegex(ValueError, "pool anchor"):
            layout(self.pool_fixture(pooled=False), {}, pooled_data=True)
        with self.assertRaisesRegex(ValueError, "selected .data"):
            layout(source, {}, ["method"], pooled_data=True)
        with self.assertRaisesRegex(ValueError, "referenced or exported"):
            layout(source, {}, ["live", "method"], pooled_data=True)
        with self.assertRaisesRegex(ValueError, "away from the start"):
            layout(source, {}, ["live", "@1"], pooled_data=True)

    def test_unnamed_compiler_initializer(self):
        ctors = Section(".ctors", SHT_PROGBITS, SHF_ALLOC, 4, bytes(4))
        init = Symbol("__sinit_vectors_cpp", 0, 0, STB_GLOBAL, 0, 0)
        source = self.read(pack_object(self.source, [ctors], [init],
                                       {1: [Relocation(0, 1, 1, 0)]}))
        spec = {"symbols": [".ctors"], "imports": {init.name: "init_vectors"}}
        obj = self.read(apply_manifest(source, spec, "unit"))
        self.assertEqual(obj.sections[1], ctors)
        self.assertEqual(self.references(obj), [(0, 1, "init_vectors", 0)])

    def test_complete_initializer_preserves_member_pointer_pool(self):
        ctors = Section(".ctors", SHT_PROGBITS, SHF_ALLOC, 4, bytes(4))
        data = Section(".data", SHT_PROGBITS, SHF_ALLOC, 4, bytes(24))
        symbols = [
            Symbol("...data.0", 0, 0, STB_LOCAL, 0, 2),
            Symbol("@1", 0, 12, STB_LOCAL, 1, 2),
            Symbol("callbacks", 12, 12, STB_GLOBAL, 1, 2),
            Symbol("__sinit", 0, 0, STB_GLOBAL, 0, 0),
            Symbol("enter", 0, 0, STB_GLOBAL, 0, 0),
        ]
        source = self.read(pack_object(self.source, [ctors, data], symbols, {
            1: [Relocation(0, 1, 4, 0)], 2: [Relocation(8, 1, 5, 0)],
        }))
        obj = self.read(layout(source, {}, exports={"...data.0": "pool"}))
        self.assertEqual(obj.sections[1:3], [ctors, data])
        self.assertEqual(self.references(obj), [(0, 1, "__sinit", 0)])
        self.assertEqual([(s.name, s.value) for s in obj.members(2)], [("@1", 0), ("callbacks", 12)])
        self.assertTrue(any(s.name == "pool" and s.section == 2 for s in obj.symbols))
        reloc = obj.relocations[2][0]
        self.assertEqual((reloc.offset, obj.symbols[reloc.symbol].name), (8, "enter"))

        # A pooled initializer can share its source file with unrelated code.
        pool = self.read(layout(source, {}, [".data"]))
        self.assertEqual(pool.sections[1], data)
        self.assertEqual(self.references(pool), [(8, 1, "enter", 0)])
        with self.assertRaises(ValueError):
            layout(source, {}, [".data", "@1"])

    def test_recover_alignment_of_split_table(self):
        table = Section(".rodata", SHT_PROGBITS, SHF_ALLOC, 8, bytes(range(16)))
        symbol = Symbol("ids", 8, 8, STB_GLOBAL, 1, 1)
        source = self.read(pack_object(self.source, [table], [symbol], {}))
        spec = {"symbols": ["ids"], "align": {".rodata": 4}}
        obj = self.read(apply_manifest(source, spec, "unit"))
        self.assertEqual(obj.sections[1].align, 4)
        self.assertEqual(obj.sections[1].data, bytes(range(8, 16)))

    def test_reordered_data_preserves_double_alignment_and_pointer_offsets(self):
        data = Section(".sdata2", SHT_PROGBITS, SHF_ALLOC, 8, b"12345678ABCD")
        symbols = [
            Symbol("wide", 0, 8, STB_LOCAL, 1, 1),
            Symbol("word", 8, 4, STB_LOCAL, 1, 1),
        ]
        source = self.read(pack_object(self.source, [data], symbols, {
            1: [Relocation(0, 1, 2, 0)],
        }))
        spec = {"symbols": ["word", "wide"], "align": {"wide": 8}}
        obj = self.read(apply_manifest(source, spec, "unit"))
        self.assertEqual(obj.sections[1].data, b"ABCD" + bytes(4) + b"12345678")
        self.assertEqual([(s.name, s.value) for s in obj.members(1)], [("word", 0), ("wide", 8)])
        self.assertEqual(self.references(obj), [(8, 1, "word", 0)])
        with self.assertRaises(ValueError):
            layout(source, {}, ["word", "wide"], alignments={"wide": 16})

    def test_bad_manifests_fail(self):
        for spec in (
            {"symbols": []}, {"symbols": ["public"]}, {"symbols": ["missing"]},
            {"symbols": ["local", "local"]}, {"symbols": "public"},
            {"move_before": {"local": "missing"}}, {"move_before": {"local": "local"}},
            {"exports": {"local": "public"}}, {"exports": {"absent": "name"}},
            {"weak_exports": {"public": "other"}}, {"weak_exports": {"absent": "name"}},
            {"weak_exports": {"local": "other"}}, {"weak_exports": {"local": []}},
            {"imports": {"outside": ["data", True]}}, {"imports": {"extra": "data"}},
            {"imports": {"outside": ["data", 1 << 31]}}, {"imports": {"local": "foo"}},
            {"align": {".text": 3}}, {"align": {".text": True}}, {"align": {".absent": 4}},
            {"symbols": ["local", "public"], "align": {"public": 4}},
            {"unknown": []},
        ):
            with self.subTest(spec=spec), self.assertRaises(ValueError):
                apply_manifest(self.source, spec, "unit")

    def test_rejects_other_architectures(self):
        data = bytearray(self.path.read_bytes())
        data[18:20] = b"\x00\x03"
        with self.assertRaisesRegex(ValueError, "PowerPC"):
            self.read(data)
