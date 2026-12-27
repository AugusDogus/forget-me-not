"""Compiler settings for the SDK, runtime, HAL and MusyX libraries."""

import json
from pathlib import Path

from tools.project import Object, ProjectConfig

SDK = [
    "-nodefaults", "-proc gekko", "-align powerpc", "-enum int", "-fp hardware",
    "-Cpp_exceptions off", "-w off", "-O4,p", "-inline auto", "-maxerrors 1",
    "-nosyspath", "-RTTI off", "-fp_contract on", "-multibyte",
]

KERO = [
    *SDK, "-str reuse", "-DNDEBUG=1", "-common off", "-char signed",
    "-use_lmw_stmw on", "-inline auto,deferred", "-i libs/kero/include",
    "-i libs/kero/include/PowerPC_EABI_Support/MetroTRK", "-i libs/kero/include/MSL",
]

LIBRARIES = {
    "fdlibm": ("GC/1.3", [
        *SDK, "-str reuse,pool,readonly", "-DNDEBUG=1", "-common off",
        "-char signed", "-use_lmw_stmw on", "-inline auto,deferred",
        "-i libs/fzero/include",
    ]),
    "bloodyroar": ("GC/1.3.2", [
        *SDK, "-str reuse", "-i libs/bloodyroar/include", "-DNDEBUG=1",
        "-DBUILD_VERSION=0", "-DVERSION_GBLE52",
    ]),
    "doshin": ("GC/1.3.2", [
        *SDK, "-O4,s", "-str reuse", "-fp_contract off", "-DNDEBUG=1", "-DDOLPHIN_SDK",
        "-i libs/ttyd/libs/dolsdk2004/include", "-i libs/ttyd/libs/dolsdk2004/include/libc",
        "-i include",
    ]),
    "kar": ("GC/1.3.2", [
        *SDK, "-str reuse", "-i libs/kar/include", "-DNDEBUG=1",
        "-DBUILD_VERSION=0", "-DVERSION_GKYE01", '-pragma "cats off"',
    ]),
    "kero": ("GC/1.3", [*KERO, "-str reuse,pool,readonly"]),
    "kero-trk": ("GC/1.3", [
        *KERO, "-rostr", "-sdata 0", "-sdata2 0",
    ]),
    # These HAL sources supply their own platform definitions.
    "xd-hsd": ("GC/1.3.2", [
        *SDK, "-str reuse", "-i libs/xd/include",
        "-i libs/xd/include/hsd_ref", "-i libs/xd/include/libc", "-DNDEBUG=1",
        "-DBUILD_VERSION=0", "-DVERSION_GXXE01",
    ]),
    "xd": ("GC/1.3.2", [
        *SDK, "-str reuse", "-i libs/xd/include", "-i libs/xd/include/sdk_ref",
        "-i libs/xd/include/hsd_ref", "-i libs/xd/include/libc", "-DNDEBUG=1",
        "-DBUILD_VERSION=0", "-DVERSION_GXXE01",
    ]),
    "pikmin2": ("GC/1.2.5n", [
        *SDK, "-str reuse", "-i libs/pikmin2/include", "-i libs/pikmin2/include/stl",
        "-DVERSION_GPVE01_D17", "-use_lmw_stmw on", "-str reuse,readonly",
        "-common off", "-str noreadonly",
    ]),
    "mkdd": ("GC/1.2.5n", [
        *SDK, "-use_lmw_stmw on", "-i libs/mkdd/include",
        "-i libs/mkdd/libs/PowerPC_EABI_Support/include", "-DBUILD_VERSION=1",
        "-DVERSION_GM4E01", "-DREGION_US=1", "-DMATCHING=1", "-DNDEBUG=1",
        "-fp fmadd", "-fp_contract off", "-char signed",
        "-str reuse", "-common off",
    ]),
    "ttyd": ("GC/1.2.5n", [
        *SDK, "-str reuse", "-common off", "-DDOLPHIN_SDK", "-DNDEBUG=1",
        "-use_lmw_stmw on", "-DSDK_REVISION=1", "-once",
        "-i libs/ttyd/libs/dolsdk2004/include",
        "-i libs/ttyd/libs/dolsdk2004/include/libc",
        "-i libs/ttyd/libs/dolsdk2004/src",
        "-i libs/ttyd/libs/dolsdk2004/src/card",
        "-i libs/ttyd/libs/dolsdk2004/src/os",
        "-i libs/ttyd/libs/dolsdk2004/src/gx",
        "-i libs/ttyd/libs/dolsdk2004/src/dvd",
        "-i libs/ttyd/libs/dolsdk2004/src/dsp",
    ]),
    "musyx": ("GC/1.3.2", [
        "-proc gekko", "-nodefaults", "-nosyspath", "-i libs/musyx/include",
        "-i libs/ttyd/libs/dolsdk2004/include", "-i libs/ttyd/libs/dolsdk2004/include/libc",
        "-DMUSY_VERSION_PATCH=0", "-inline auto,depth=4", "-O4,p", "-fp hard",
        "-enum int", "-sym on", "-Cpp_exceptions off", "-str reuse,pool,readonly",
        "-fp_contract off", "-DMUSY_TARGET=MUSY_TARGET_DOLPHIN",
        "-DMUSY_VERSION_MAJOR=2", "-DMUSY_VERSION_MINOR=0", "-maxerrors 1",
    ]),
}


def dsp_program(config: ProjectConfig, audiator: Path | None) -> Object:
    """Compile the MusyX 2.0.0 program in DSP link order, then embed it in the DOL."""
    src = Path("libs/musyx/src/musyx/dsp")
    files = ("Vectors", "Main", "Compressor", "Studio", "Voice", "Buses", "Sources",
             "Mixers", "Tables", "Surround", "Interrupts", "NextProgram")
    program = config.out_path() / "dsp/musyx.bin"
    steps = []
    if audiator is None:
        package = config.build_dir / "tools/gc-audiator"
        audiator = package / "bin/gc-audiator"
        steps.append({
            "rule": "download_tool",
            "outputs": package,
            "implicit_outputs": [audiator],
            "implicit": config.tools_dir / "download_tool.py",
            "variables": {"tool": "gc-audiator", "tag": "v0.1.0"},
        })
    config.extra_tools.append(audiator)
    config.custom_build_rules = [{
        "name": "dsp",
        "command": '"$audiator" cc -O2 -Ilibs/musyx/include $in -o $out',
        "description": "DSP $out",
    }]
    steps.append({
        "rule": "dsp",
        "outputs": program,
        "implicit_outputs": [program.with_suffix(s) for s in (".elf", ".map", ".bin.h")],
        "inputs": [src / f"{name}.c" for name in files],
        "implicit": [audiator, src / "Musyx.h", src / "Protocol.h",
                     Path("libs/musyx/include/musyx/version.h")],
        "variables": {"audiator": audiator},
    })
    config.custom_build_steps = {"pre-compile": steps}
    return Object(True, "sdk/musyx/DspSlave.s", extra_asflags=[f"-I {program.parent}"],
                  as_deps=[program])


def add_libraries(config: ProjectConfig) -> None:
    """Each source may contribute several noncontiguous groups of functions."""
    root = config.config_path.parent / "libraries"
    for name, (compiler, flags) in LIBRARIES.items():
        objects = []
        for manifest in sorted((root / name).rglob("*.json")):
            config.reconfig_deps.append(manifest)
            spec = json.loads(manifest.read_text())
            directory = Path("sdk") / manifest.parent.relative_to(root)
            for unit in spec["units"]:
                objects.append(Object(
                    True, str(directory / f"{unit}.c"), source=spec["source"],
                    layout=manifest, mw_version=spec.get("compiler", compiler),
                    extra_cflags=spec.get("extra_cflags", []),
                ))
        config.libs.append({
            "lib": name,
            "src_dir": Path("."),
            "mw_version": compiler,
            "cflags": flags,
            "objects": objects,
        })
