"""Exercise the function index and register liveness on small synthetic units."""

import csv
import json
import tempfile
import unittest
from contextlib import redirect_stdout
from dataclasses import replace
from io import StringIO
from pathlib import Path

from tools.analysis.export import write_data, write_frame_calls
from tools.analysis.index import Function, index_current, lookup, rebase, write_index
from tools.analysis.names import demangle, method_names
from tools.analysis.signatures import BITS, infer, parse, write_signatures


def function(address, name, *instructions):
    assembly = "".join(f"/* {address + 4*i:08X} 00000000 */\t{op}\n"
                       for i, op in enumerate(instructions))
    return Function(address, name, len(instructions) * 4, "main", address,
                    "", "", "main/unit", assembly)


class AnalysisTests(unittest.TestCase):
    def test_method_names_are_local_to_the_link_unit(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            for folder, field, symbol in (("game", "exports", "First"),
                                          ("wlp1", "weak_exports", "Second")):
                path = root / "methods" / folder / "Menu.json"
                path.parent.mkdir(parents=True)
                path.write_text(json.dumps({
                    "source": "shared/methods/Menu.cpp",
                    "units": {"Button": {
                        field: {symbol: "_prolog", "keep": "keep"},
                        "imports": {"Select": "fn_2_ED28", "Other": "fn_2_ED28"},
                    }},
                }))
            exports, imports = method_names(root)
        self.assertEqual(exports, {("main/game/methods/Button", "_prolog"): "First",
                                   ("wlp1/wlp1/methods/Button", "_prolog"): "Second"})
        self.assertEqual(imports["fn_2_ED28"], {"Select", "Other"})

    def test_library_exports_use_the_manifest_directory(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            path = root / "libraries/xd-hsd/baselib/jobj_2.json"
            path.parent.mkdir(parents=True)
            path.write_text(json.dumps({
                "source": "libs/xd/src/game/baselib/jobj.cpp",
                "units": {"jobj_2_8020E3A0": {
                    "exports": {"HSD_JObjSetMtxDirty": "fn_8020E3A0"},
                    "imports": {"free": "fn_8018101C"},
                }},
            }))
            exports, imports = method_names(root)
        key = ("main/sdk/xd-hsd/baselib/jobj_2_8020E3A0", "fn_8020E3A0")
        self.assertEqual(exports[key], "HSD_JObjSetMtxDirty")
        self.assertEqual(imports["fn_8018101C"], {"free"})

    def test_layout_exports_and_plain_symbol_lists(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            folder = root / "layout/game"
            folder.mkdir(parents=True)
            (folder / "Camera.json").write_text(json.dumps({
                "exports": {"View__6CameraCFv": "fn_8017BD10"},
            }))
            (folder / "GameTime.json").write_text(json.dumps({
                "units": {"GameTime": ["Year__8GameTimeCFv"]},
            }))
            exports, _ = method_names(root)
        self.assertEqual(exports, {("main/game/Camera", "fn_8017BD10"): "View__6CameraCFv"})

    def test_data_labels_use_unique_definitions_across_modules(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            for module in ("wlp0", "wlp1", "wlp2"):
                (root / module).mkdir()
                (root / module / "symbols.txt").touch()
            (root / "symbols.txt").write_text(
                "lbl_80255440 = .rodata:0x80255440; // type:object size:0x10 data:float\n"
                "lbl_80255450 = .rodata:0x80255450; // type:object size:0x200\n"
                "gWind = .sbss:0x803491D0; // type:object size:0x4\n"
                "lbl_803491D4 = .sbss:0x803491D4; // type:object size:0x4\n"
                "lbl_803491D8 = .sbss:0x803491D8; // type:object size:0x4\n"
                "lbl_803491DC = .sbss:0x803491DC; // type:object size:0x4\n")
            (root / "wlp1/symbols.txt").write_text(
                "lbl_2_data_8 = .data:0x00000008; // type:object size:0x8\n"
                "lbl_2_data_10 = .data:0x00000010; // type:object size:0x4 data:float\n")
            for folder, unit in (
                ("game", {"exports": {"windHours": "lbl_80255440", "windChances": "lbl_80255450",
                                      "shared": "lbl_803491D4", "gWind": "lbl_803491D8",
                                      "@17": "lbl_803491DC"},
                          "imports": {"callerGuess": "lbl_80255450"}}),
                ("wlp1", {"weak_exports": {"storageOrigin": "lbl_2_data_8", "shared": "lbl_2_data_10"}}),
            ):
                path = root / "methods" / folder / "Tables.json"
                path.parent.mkdir(parents=True)
                path.write_text(json.dumps({"source": f"{folder}/Tables.cpp", "units": {"Tables": unit}}))
            write_data(root, root)
            self.assertEqual((root / "data.tsv").read_text().splitlines(), [
                "0x80255440\tfloat\t16\twindHours",
                "0x80255450\t-\t512\twindChances",
                "0x803491D0\t-\t4\tgWind",
                "0x803E55C8\t-\t8\tstorageOrigin",
                "0x803E55D0\tfloat\t4\tlbl_2_data_10",
            ])

    def test_timer_return_widths_without_callers(self):
        timers = [function(0x100, "OSGetTime", "mftb r3, 269", "mftb r4, 268", "blr"),
                  function(0x110, "OSGetTick", "mftb r3, 268", "blr"),
                  function(0x120, "__OSGetSystemTime", "bl OSGetTime", "blr")]
        with tempfile.TemporaryDirectory() as temp:
            write_signatures(Path(temp), timers, {})
            with (Path(temp) / "sigs.tsv").open() as stream:
                rows = list(csv.DictReader(stream, delimiter="\t"))
        self.assertEqual([row["ret"] for row in rows], ["s64", "u32", "s64"])

    def test_lookup_prioritizes_link_names_and_offsets(self):
        first = replace(function(0x100, "fn_1", "blr"), compiler_name="__ct__14LivestockQueueFv",
                        referenced_as=("QueueInit", "fn_2"))
        other = replace(function(0x200, "fn_2", "blr"), module="wlp1", offset=0x44,
                        compiler_name="Append__14PathBlocks<Ul>FRCUl")
        with tempfile.TemporaryDirectory() as temp, redirect_stdout(StringIO()):
            out = Path(temp)
            report = out / "report.json"
            report.touch()
            (out / "functions.tsv").write_text("address\tname\tsize\n")
            self.assertFalse(index_current(out, report))
            write_index(out, [first, other])
            self.assertTrue(index_current(out, report))
            for query in ("LivestockQueue", "queueinit", "__ct__14LivestockQueueFv", "102"):
                self.assertEqual([r["name"] for r in lookup(out, query)], ["fn_1"])
            for query in ("fn_2", "wlp1:46", "Append__14PathBlocks<Ul>FRCUl"):
                self.assertEqual([r["name"] for r in lookup(out, query)], ["fn_2"])
            self.assertEqual(lookup(out, "wlp1:48"), [])

    def test_lookup_original_dtk_labels_after_renaming(self):
        main = function(0x80056F0C, "AdvanceSeedMaker", "li r3, 1", "blr")
        rel = replace(function(0x803AC29C, "PositionIcons", "blr"), module="wlp1", offset=0xE6DC)
        with tempfile.TemporaryDirectory() as temp, redirect_stdout(StringIO()):
            out = Path(temp)
            write_index(out, [main, rel])
            self.assertEqual(lookup(out, "fn_80056F0C"), lookup(out, "AdvanceSeedMaker"))
            self.assertEqual(lookup(out, "fn_2_E6DC"), lookup(out, "PositionIcons"))
            self.assertEqual(lookup(out, "fn_80056F10"), [])
            self.assertEqual(lookup(out, "fn_3_E6DC"), [])

    @unittest.skipUnless(Path("build/tools/dtk").is_file(), "DTK not installed locally")
    def test_codewarrior_method_names(self):
        names = {"__ct__14LivestockQueueFv", "Append__14PathBlocks<Ul>FRCUl",
                 "@24@__dt__9FarmPlotsFv", "@580@16@__dt__9FarmPlotsFv", "IgnoreRucksackFocus"}
        self.assertEqual(demangle(names, Path("build/tools/dtk")), {
            "__ct__14LivestockQueueFv": "LivestockQueue::LivestockQueue()",
            "Append__14PathBlocks<Ul>FRCUl": "PathBlocks<unsigned long>::Append(const unsigned long&)",
            "@24@__dt__9FarmPlotsFv": "@24@FarmPlots::~FarmPlots()",
            "@580@16@__dt__9FarmPlotsFv": "@580@16@FarmPlots::~FarmPlots()",
            "IgnoreRucksackFocus": "IgnoreRucksackFocus",
        })

    def test_frame_helpers_preserve_arguments(self):
        f = function(0x100, "outer", "bl _savegpr_24", "mr r31, r3", "bl process",
                     "bl _restgpr_24", "blr")
        with tempfile.TemporaryDirectory() as temp:
            write_frame_calls(Path(temp), [f])
            self.assertEqual((Path(temp) / "frames.tsv").read_text(),
                             "0x00000100\tsave\t24\n0x0000010C\trest\t24\n")
        body = parse(f, {})
        self.assertEqual([s.call for s in body.steps if s.call], ["process"])
        self.assertEqual(infer({"outer": body})[0]["outer"], BITS["r3"])

    def test_float_helpers(self):
        f = function(0x200, "math", "bl _savefpr_25", "bl _restfpr_25", "blr")
        with tempfile.TemporaryDirectory() as temp:
            write_frame_calls(Path(temp), [f])
            self.assertEqual((Path(temp) / "frames.tsv").read_text(),
                             "0x00000200\tsavef\t25\n0x00000204\trestf\t25\n")
            with self.assertRaises(ValueError):
                write_frame_calls(Path(temp), [function(0x300, "other", "bl _savefpr_16")])

    def test_module_address_space(self):
        text = ".fn _prolog, global\n/* 00000010 0000010C */\tb .L_00000014\n.L_00000014:\n"
        self.assertEqual(rebase("main", text), text)
        self.assertEqual(rebase("wlp1", text),
                         ".fn wlp1_prolog, global\n/* 8039DBD0 0000010C */\tb .L_8039DBD4\n.L_8039DBD4:\n")

    def test_calls_and_registers(self):
        functions = [
            function(0x100, "outer", "li r4, 3", "bl middle", "stw r3, 0(r31)", "blr"),
            function(0x200, "middle", "b inner"),
            function(0x300, "inner", "add r3, r3, r4", "blr"),
        ]
        args, results = infer({f.name: parse(f, {}) for f in functions})
        self.assertEqual(args["outer"], BITS["r3"])
        self.assertEqual(args["middle"], BITS["r3"] | BITS["r4"])
        self.assertEqual(results, {"outer": 0, "middle": BITS["r3"], "inner": BITS["r3"]})
        with tempfile.TemporaryDirectory() as temp, redirect_stdout(StringIO()):
            write_index(Path(temp), functions)
            with (Path(temp) / "functions.tsv").open() as stream:
                records = list(csv.DictReader(stream, delimiter="\t"))
        self.assertEqual(records[1]["callers"], "outer")
        self.assertEqual(records[1]["callees"], "inner")
        self.assertEqual(records[1]["status"], "unmatched")

    def test_branch_and_jump_table(self):
        switch = function(0x100, "switch", "lis r6, jumptable_20@ha", "bctr",
                          "li r4, 0", "blr", "mr r3, r4", "blr")
        body = parse(switch, {"jumptable_20": [8, 16]})
        self.assertEqual(body.steps[1].successors, (2, 4))
        self.assertEqual(infer({"switch": body})[0]["switch"], BITS["r4"])
        branch = function(0x200, "branch", "cmpwi r3, 0", "bne .L_0000020C",
                          "li r4, 0", "stw r4, 4(r3)", "blr")
        self.assertEqual(infer({"branch": parse(branch, {})})[0]["branch"],
                         BITS["r3"] | BITS["r4"])
