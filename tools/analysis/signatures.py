"""Estimate the registers each function reads on entry and returns to callers.

Only volatile argument registers participate in the analysis. Types and
indirect calls still need manual recovery. Results are hints for Ghidra.
"""

import re
from collections import defaultdict
from pathlib import Path
from typing import NamedTuple

from .index import Function

GPRS = [f"r{i}" for i in range(3, 11)]
FPRS = [f"f{i}" for i in range(1, 14)]
BITS = {name: 1 << i for i, name in enumerate(GPRS + FPRS)}
RESULTS = BITS["r3"] | BITS["f1"]
INSTRUCTION = re.compile(r"^/\* ([0-9A-F]{8}) .*?\*/\s*([^\s]+)[ \t]*(.*)$", re.MULTILINE)
REGISTER = re.compile(r"\b[rf]\d{1,2}\b")
LABEL = re.compile(r"\.L_([0-9A-F]{8})")
HELPERS = ("_savegpr_", "_restgpr_", "_savefpr_", "_restfpr_", "__save_gpr",
           "__restore_gpr", "__save_fpr", "__restore_fpr")
DOUBLE = {"fadd", "fsub", "fmul", "fdiv", "fmadd", "fmsub", "stfd", "fctiwz", "frsp"}
# Dolphin/OS/OSUtil.h declares OSTime as s64 in r3:r4 and OSTick as u32 in r3.
# A caller using only one half of the time base cannot reveal the return width.
SDK_RETURNS = {"OSGetTime": "s64", "__OSGetSystemTime": "s64", "OSGetTick": "u32"}


class Step(NamedTuple):
    reads: int
    writes: int
    successors: tuple[int, ...]
    call: str | None


class Body(NamedTuple):
    steps: list[Step]
    variadic: bool
    doubles: int


def mask(registers: list[str]) -> int:
    return sum(BITS.get(r, 0) for r in set(registers))


def parse(f: Function, tables: dict[str, list[int]]) -> Body:
    instructions = INSTRUCTION.findall(f.assembly)
    positions = {int(pc, 16): i for i, (pc, _, _) in enumerate(instructions)}
    targets = {positions[f.address + offset] for name in re.findall(r"jumptable_\w+", f.assembly)
               for offset in tables.get(name, []) if f.address + offset in positions}
    steps = []
    defined = doubles = 0
    variadic = False
    for i, (_, op, args) in enumerate(instructions):
        op = op.rstrip("+-")
        registers = REGISTER.findall(args)
        reads = writes = 0
        # The extra slot at len(instructions) represents the function exit.
        successors = (i + 1,)
        call = None
        label = LABEL.search(args)
        if op == "bl" or (op == "b" and not label):
            name = args.partition("+")[0].strip('"')
            if not name.startswith(HELPERS):
                call = name
            if op == "b":
                successors = (len(instructions),)
        elif op in ("bctrl", "blrl"):
            call = "?"
        elif op in ("blr", "rfi"):
            successors = (len(instructions),)
        elif op == "bctr":
            successors = tuple(sorted(targets))
        elif op.startswith("b"):
            if op == "bne" and "cr1" in args and "stfd f1," in f.assembly:
                variadic = True
            dest = positions.get(int(label[1], 16), len(instructions)) if label else len(instructions)
            successors = (dest,) if op == "b" else (i + 1, dest)
        elif op in ("stmw", "lmw", ".4byte") or op.startswith("cr"):
            pass
        elif op.startswith(("st", "cmp", "fcmp", "mt", "dcb", "icb", "tw", "psq_st")):
            reads = mask(registers)
            if op.startswith("st") and op.rstrip("x").endswith("u"):
                writes = mask(registers[1:2])
        else:
            reads, writes = mask(registers[1:]), mask(registers[:1])
            if op.startswith("rlwimi"):
                reads |= writes
            if op.startswith("l") and op.rstrip("x").endswith("u"):
                writes |= mask(registers[1:2])
        if op in DOUBLE:
            doubles |= reads & ~defined
        defined |= writes | reads
        if call:
            defined = -1
        steps.append(Step(reads, writes, successors, call))
    return Body(steps, variadic, doubles)


def solve(body: Body, args: dict[str, int], result: int) -> tuple[int, dict[str, int]]:
    live = [0] * len(body.steps) + [result]
    returns = defaultdict(int)
    changed = True
    while changed:
        changed = False
        for i in range(len(body.steps) - 1, -1, -1):
            reads, writes, successors, call = body.steps[i]
            after = 0
            for successor in successors:
                after |= live[successor]
            if call:
                returns[call] |= after & RESULTS
                before = args.get(call, 0)
            else:
                before = reads | (after & ~writes)
            if live[i] != before:
                live[i] = before
                changed = True
    return live[0], returns


def count(mask: int, registers: list[str]) -> int:
    # Discard isolated scratch registers separated by a large hole.
    positions = [0] + [i for i, reg in enumerate(registers, 1) if mask & BITS[reg]]
    while len(positions) > 1 and positions[-1] - positions[-2] > 3:
        positions.pop()
    return positions[-1]


def infer(bodies: dict[str, Body]) -> tuple[dict[str, int], dict[str, int]]:
    callers = defaultdict(set)
    for name, body in bodies.items():
        for step in body.steps:
            if step.call in bodies:
                callers[step.call].add(name)

    args = {n: BITS["r3"] if b.variadic else 0 for n, b in bodies.items()}
    results = dict.fromkeys(bodies, 0)
    work = set(bodies)
    while work:
        n = work.pop()
        if bodies[n].variadic:
            continue
        live, _ = solve(bodies[n], args, 0)
        if live & ~args[n]:
            args[n] |= live
            work.update(callers[n])

    # A return register matters only if a caller consumes it, including through
    # a tail call or another function that just returns the result unmodified.
    work = set(bodies)
    while work:
        n = work.pop()
        _, used = solve(bodies[n], args, results[n])
        for callee, bits in used.items():
            if callee in results and bits & ~results[callee]:
                results[callee] |= bits
                work.add(callee)
    return args, results


def write_signatures(out: Path, entries: list[Function], tables: dict[str, list[int]]) -> None:
    bodies = {f.name: parse(f, tables) for f in entries}
    args, results = infer(bodies)
    types = {0: "-", BITS["r3"]: "i", BITS["f1"]: "f", RESULTS: "?"}
    with (out / "sigs.tsv").open("w") as stream:
        stream.write("address\tname\tnint\tfloats\tret\tvariadic\n")
        for f in entries:
            n = f.name
            floats = "".join("d" if bodies[n].doubles & BITS[r] else "f"
                             for r in FPRS[:count(args[n], FPRS)])
            result = SDK_RETURNS.get(n, types[results[n]])
            stream.write(f"{f.entry}\t{n}\t{count(args[n], GPRS)}\t{floats or '-'}\t"
                         f"{result}\t{int(bodies[n].variadic)}\n")
