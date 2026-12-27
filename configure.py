#!/usr/bin/env python3

###
# Generates build files for the project.
# This file also includes the project configuration,
# such as compiler flags and the object matching status.
#
# Usage:
#   python3 configure.py
#   ninja
#
# Append --help to see available options.
###

import argparse
import sys
import json
from pathlib import Path

from tools.libraries import add_libraries, dsp_program
from tools.project import (
    Object,
    ProjectConfig,
    calculate_progress,
    generate_build,
    is_windows,
)

# Game versions
DEFAULT_VERSION = 0
VERSIONS = [
    "GYWEE9",  # 0
]

parser = argparse.ArgumentParser()
parser.add_argument(
    "mode",
    choices=["configure", "progress"],
    default="configure",
    help="script mode (default: configure)",
    nargs="?",
)
parser.add_argument(
    "-v",
    "--version",
    choices=VERSIONS,
    type=str.upper,
    default=VERSIONS[DEFAULT_VERSION],
    help="version to build",
)
parser.add_argument(
    "--build-dir",
    metavar="DIR",
    type=Path,
    default=Path("build"),
    help="base build directory (default: build)",
)
parser.add_argument(
    "--audiator",
    metavar="BINARY",
    type=Path,
    help="path to gc-audiator for the MusyX DSP program (optional on x86-64 Linux)",
)
parser.add_argument(
    "--binutils",
    metavar="BINARY",
    type=Path,
    help="path to binutils (optional)",
)
parser.add_argument(
    "--compilers",
    metavar="DIR",
    type=Path,
    help="path to compilers (optional)",
)
parser.add_argument(
    "--map",
    action="store_true",
    help="generate map file(s)",
)
parser.add_argument(
    "--debug",
    action="store_true",
    help="build with debug info (non-matching)",
)
if not is_windows():
    parser.add_argument(
        "--wrapper",
        metavar="BINARY",
        type=Path,
        help="path to wibo or wine (optional)",
    )
parser.add_argument(
    "--dtk",
    metavar="BINARY | DIR",
    type=Path,
    help="path to decomp-toolkit binary or source (optional)",
)
parser.add_argument(
    "--objdiff",
    metavar="BINARY | DIR",
    type=Path,
    help="path to objdiff-cli binary or source (optional)",
)
parser.add_argument(
    "--sjiswrap",
    metavar="EXE",
    type=Path,
    help="path to sjiswrap.exe (optional)",
)
parser.add_argument(
    "--ninja",
    metavar="BINARY",
    type=Path,
    help="path to ninja binary (optional)",
)
parser.add_argument(
    "--verbose",
    action="store_true",
    help="print verbose output",
)
parser.add_argument(
    "--non-matching",
    dest="non_matching",
    action="store_true",
    help="builds equivalent (but non-matching) or modded objects",
)
parser.add_argument(
    "--warn",
    dest="warn",
    type=str,
    choices=["all", "off", "error"],
    help="how to handle warnings",
)
parser.add_argument(
    "--no-progress",
    dest="progress",
    action="store_false",
    help="disable progress calculation",
)
args = parser.parse_args()

config = ProjectConfig()
config.version = str(args.version)
version_num = VERSIONS.index(config.version)

# Apply arguments
config.build_dir = args.build_dir
config.dtk_path = args.dtk
config.objdiff_path = args.objdiff
config.binutils_path = args.binutils
config.compilers_path = args.compilers
config.generate_map = args.map
config.non_matching = args.non_matching
config.sjiswrap_path = args.sjiswrap
config.ninja_path = args.ninja
config.progress = args.progress
if not is_windows():
    config.wrapper = args.wrapper
# Don't build asm unless we're --non-matching
if not config.non_matching:
    config.asm_dir = None

# Tool versions
config.binutils_tag = "2.42-2"
config.compilers_tag = "20251118"
config.dtk_tag = "v1.9.1"
config.objdiff_tag = "v3.8.3"
config.sjiswrap_tag = "v1.2.2"
config.wibo_tag = "1.0.3"

# Project
config.config_path = Path("config") / config.version / "config.yml"
config.check_sha_path = Path("config") / config.version / "build.sha1"
config.asflags = [
    "-mgekko",
    "--strip-local-absolute",
    "-I include",
    f"-I build/{config.version}/include",
    f"--defsym BUILD_VERSION={version_num}",
]
config.ldflags = [
    "-fp hardware",
    "-nodefaults",
]
if args.debug:
    config.ldflags.append("-g")  # Or -gdwarf-2 for Wii linkers
if args.map:
    config.ldflags.append("-mapunused")
    # config.ldflags.append("-listclosure") # For Wii linkers

# Use for any additional files that should cause a re-configure when modified
config.reconfig_deps = [Path("tools/libraries.py")]

# Optional numeric ID for decomp.me preset
# Can be overridden in libraries or objects
config.scratch_preset_id = None

# Base flags, common to most GC/Wii games.
# Generally leave untouched, with overrides added below.
cflags_base = [
    "-nodefaults",
    "-proc gekko",
    "-align powerpc",
    "-enum int",
    "-fp hardware",
    "-Cpp_exceptions off",
    "-O4,s",
    "-inline auto",
    '-pragma "cats off"',
    '-pragma "warn_notinlined off"',
    "-maxerrors 1",
    "-nosyspath",
    "-RTTI off",
    "-fp_contract on",
    "-str reuse",
    "-multibyte",  # For Wii compilers, replace with `-enc SJIS`
    "-i include",
    f"-i build/{config.version}/include",
    f"-DBUILD_VERSION={version_num}",
    f"-DVERSION_{config.version}",
]

# Debug flags
if args.debug:
    # Or -sym dwarf-2 for Wii compilers
    cflags_base.extend(["-sym on", "-DDEBUG=1"])
else:
    cflags_base.append("-DNDEBUG=1")

# Warning flags
if args.warn == "all":
    cflags_base.append("-W all")
elif args.warn == "off":
    cflags_base.append("-W off")
elif args.warn == "error":
    cflags_base.append("-W error")

# Metrowerks library flags
cflags_runtime = [
    *cflags_base,
    "-use_lmw_stmw on",
    "-str reuse,pool,readonly",
    "-gccinc",
    "-common off",
    "-inline deferred",
    "-O4,p",
]

# REL flags
cflags_rel = [
    *cflags_base,
    "-sdata 0",
    "-sdata2 0",
    "-str noreadonly",
    "-pool off",
]

config.linker_version = "GC/2.6"


config.warn_missing_config = True
config.libs = [
    {
        "lib": "Modules",
        "mw_version": "GC/2.6",
        "cflags": cflags_rel,
        "objects": [
            Object(True, "wlp0/RelocationMinigame.cpp"),
            Object(True, "wlp1/RelocationConsole.cpp"),
            Object(True, "wlp2/RelocationRoom.cpp"),
        ],
    },
    {
        "lib": "Game",
        "mw_version": "GC/2.6",
        "cflags": cflags_base,
        "objects": [
            Object(True, "sdk/ExceptionVectors.s"),
            Object(True, "sdk/Arc.cpp", mw_version="GC/1.3.2", extra_cflags=["-O4,p"]),
            Object(True, "game/Memory.cpp"),
            Object(True, "game/PackedArray.cpp", mw_version="GC/1.3.2"),
            Object(True, "game/Axes.cpp"),
            Object(True, "game/Debug.cpp", extra_cflags=["-Cpp_exceptions on"]),
            Object(True, "game/Screen.cpp"),
            Object(True, "game/Dvd.cpp", extra_cflags=["-char unsigned"],
                   layout=config.config_path.parent / "layout/game/Dvd.json"),
            Object(True, "game/DvdErrorPalette.cpp", mw_version="GC/1.3.2", extra_cflags=["-char unsigned"]),
            # The five I4 images come from the verified DOL via the DTK split.
            Object(False, "assets/DvdErrorImages.i4"),
            dsp_program(config, args.audiator),
            Object(True, "game/Random.cpp"),
            Object(True, "game/Frame.cpp"),
            Object(True, "game/FrameCallback.cpp"),
            Object(True, "game/GameTimeVtable.cpp", source="game/GameTime.cpp",
                   mw_version="GC/1.3.2", layout=config.config_path.parent / "layout/game/GameTime.json"),
            Object(True, "game/GameTime.cpp", mw_version="GC/1.3.2",
                   layout=config.config_path.parent / "layout/game/GameTime.json"),
            Object(True, "game/Weather.cpp"),
            Object(True, "game/EventBits.cpp"),
            Object(True, "game/FrameEvents.cpp"),
            Object(True, "game/SceneTiming.cpp"),
            Object(True, "game/Scene.cpp"),
            Object(True, "game/Main.cpp"),
            Object(True, "game/SceneGroups.cpp"),
            Object(True, "game/DrawPasses.cpp"),
            Object(True, "game/TaskList.cpp", extra_cflags=["-inline noauto"],
                   layout=config.config_path.parent / "layout/game/TaskList.json"),
            Object(True, "game/Task.cpp",
                   layout=config.config_path.parent / "layout/game/Task.json"),
            Object(True, "game/MotionData.cpp", mw_version="GC/1.3.2", extra_cflags=["-char unsigned"]),
            Object(True, "game/CharDesignData.cpp", mw_version="GC/1.3.2", extra_cflags=["-char unsigned"]),
            Object(True, "game/Camera.cpp",
                   layout=config.config_path.parent / "layout/game/Camera.json"),
        ],
    },
    {
        "lib": "Runtime.PPCEABI.H",
        "mw_version": config.linker_version,
        "cflags": cflags_runtime,
        "objects": [
            Object(True, "Runtime.PPCEABI.H/__init_cpp_exceptions.cpp"),
            Object(True, "sdk/mkdd/Runtime/NMWException.cp", src_dir=Path("."),
                   source="libs/mkdd/libs/PowerPC_EABI_Support/src/Runtime/NMWException.cp",
                   mw_version="GC/1.3.2", extra_cflags=[
                       "-Cpp_exceptions on", "-i libs/mkdd/include",
                       "-i libs/mkdd/libs/PowerPC_EABI_Support/include",
                   ]),
        ],
    },
]

# Code with known function boundaries but no surviving translation unit names.
# Each manifest lists the functions from one source in their original link order.
for path in sorted((config.config_path.parent / "methods").rglob("*.json")):
    config.reconfig_deps.append(path)
    spec = json.loads(path.read_text())
    source = Path(spec["source"])
    # Shared code uses REL-compatible addressing, including when the DOL
    # also links a copy. Each module supplies its own symbol names.
    module = path.parent.name
    target = Path(module, *source.parts[1:])
    config.libs.append({
        "lib": source.stem,
        "mw_version": spec.get("compiler", "GC/2.6"),
        "cflags": cflags_rel if module != "game" or source.parts[0] == "shared" else cflags_base,
        "objects": [
            Object(True, str(target.with_name(unit + source.suffix)), source=str(source),
                   layout=path, extra_cflags=spec.get("extra_cflags", []))
            for unit in spec["units"]
        ],
    })

add_libraries(config)

config.progress_each_module = args.verbose
# Optional extra arguments to `objdiff-cli report generate`
config.progress_report_args = [
    # Marks relocations as mismatching if the target value is different
    # Default is "functionRelocDiffs=none", which is most lenient
    # "--config functionRelocDiffs=data_value",
]

if args.mode == "configure":
    # Write build.ninja and objdiff.json
    generate_build(config)
elif args.mode == "progress":
    # Print progress information
    calculate_progress(config)
else:
    sys.exit("Unknown mode: " + args.mode)
