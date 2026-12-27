"""Check bound function signatures, e.g. python3 native/tests/static_abi.py build/windows/native."""

import re
import sys
from pathlib import Path

# Clang emits each signature and each global alias on one line.
SIGNATURE = re.compile(r"^(define|declare) ([^@]+)@([\w.$-]+)\((.*)\)")
ARGUMENT = re.compile(r"(?:^|, )(ptr|i\d+|float|double)(?= |,|$)")
ALIAS = re.compile(r"^@([\w.$-]+) = .*\balias .*, ptr @([\w.$-]+)")
DIRECT_CALL = re.compile(r"\bcall [^@]*@([\w.$-]+)\(")


def linked_units(folder):
    # Follow the link inputs so stale IR from removed files is ignored.
    for image in ("game", "wlp0", "wlp1", "wlp2"):
        for entry in (folder / f"{image}.rsp").read_text().splitlines():
            yield Path(entry.strip('"')).with_suffix(".ll")


def floating_mismatch(actual, expected):
    return actual != expected and (actual in ("float", "double") or expected in ("float", "double"))


def narrow_argument(actual, expected, index):
    if not actual.startswith("i") or not (expected.startswith("i") or expected == "ptr"):
        return False
    # Win64 may write only the low byte or word of a register. Writing a
    # 32-bit register clears its high bits, but a 32-bit stack store does not.
    written = max(8, int(actual[1:]))  # Clang passes i1 booleans as bytes.
    if index <= 4 and written == 32:
        written = 64
    return written < (64 if expected == "ptr" else int(expected[1:]))


def check(folder):
    definitions, aliases, imports = {}, {}, []
    calls = set()
    for unit in linked_units(folder):
        with unit.open() as source:
            for line in source:
                if "call " in line and (call := DIRECT_CALL.search(line)):
                    calls.add((unit.name, call[1]))
                if alias := ALIAS.match(line):
                    aliases[alias[1]] = alias[2]
                if not (match := SIGNATURE.match(line)):
                    continue
                kind, attributes, name, params = match.groups()
                if name.startswith("llvm.") or "internal " in attributes or "private " in attributes:
                    continue
                signature = (unit.name, attributes.split()[-1], ARGUMENT.findall(params), "sret(" in params)
                if kind == "define":
                    definitions[name] = signature
                else:
                    imports.append((name, signature))

    errors = []
    for name, (caller, result, supplied, caller_sret) in imports:
        provider = definitions.get(aliases.get(name, name))
        if not provider:
            continue
        owner, returns, expected, callee_sret = provider
        # AArch64 passes the hidden result pointer in x8, outside the regular
        # arguments. Vtable-only declarations may have incomplete signatures.
        if (caller, name) in calls and caller_sret != callee_sret:
            errors.append(f"{caller} and {owner} disagree on the hidden result pointer for {name}.")
        if result != "void" and floating_mismatch(result, returns):
            errors.append(f"{caller} expects {result} from {name}, but {owner} returns {returns}.")
        # Win64 assigns integer and floating registers by argument position.
        for index, (actual, wanted) in enumerate(zip(supplied, expected), 1):
            if floating_mismatch(actual, wanted) or narrow_argument(actual, wanted, index):
                errors.append(f"{caller} passes {actual} to {name} argument {index}, but {owner} expects {wanted}.")
    if errors:
        sys.exit("Check the host declarations and symbol bindings.\n" + "\n".join(sorted(errors)))


if __name__ == "__main__":
    check(Path(sys.argv[1]))
