"""Check bound scalar signatures, e.g. python3 native/tests/static_abi.py build/windows/native."""

import re
import sys
from pathlib import Path

# Clang emits each signature and each global alias on one line.
SIGNATURE = re.compile(r"^(define|declare) ([^@]+)@([\w.$-]+)\((.*)\)")
ARGUMENT = re.compile(r"(?:^|, )(ptr|i\d+|float|double)(?= |,|$)")
ALIAS = re.compile(r"^@([\w.$-]+) = .*\balias .*, ptr @([\w.$-]+)")


def linked_units(folder):
    # Follow the link inputs so stale IR from removed files is ignored.
    for image in ("game", "wlp0", "wlp1", "wlp2"):
        for entry in (folder / f"{image}.rsp").read_text().splitlines():
            yield Path(entry.strip('"')).with_suffix(".ll")


def floating_mismatch(actual, expected):
    return actual != expected and (actual in ("float", "double") or expected in ("float", "double"))


def check(folder):
    definitions, aliases, imports = {}, {}, []
    for unit in linked_units(folder):
        with unit.open() as source:
            for line in source:
                if alias := ALIAS.match(line):
                    aliases[alias[1]] = alias[2]
                if not (match := SIGNATURE.match(line)):
                    continue
                kind, attributes, name, params = match.groups()
                if name.startswith("llvm.") or "internal " in attributes or "private " in attributes:
                    continue
                signature = (unit.name, attributes.split()[-1], ARGUMENT.findall(params))
                if kind == "define":
                    definitions[name] = signature
                else:
                    imports.append((name, signature))

    errors = []
    for name, (caller, result, supplied) in imports:
        provider = definitions.get(aliases.get(name, name))
        if not provider:
            continue
        owner, returns, expected = provider
        if result != "void" and floating_mismatch(result, returns):
            errors.append(f"{caller} expects {result} from {name}, but {owner} returns {returns}.")
        # Win64 assigns integer and floating registers by argument position.
        # Stack slots after the fourth argument also need a full-width pointer.
        for index, (actual, wanted) in enumerate(zip(supplied, expected), 1):
            narrow = index > 4 and wanted in ("ptr", "i64") and actual not in ("ptr", "i64")
            if floating_mismatch(actual, wanted) or narrow:
                errors.append(f"{caller} passes {actual} to {name} argument {index}, but {owner} expects {wanted}.")
    if errors:
        sys.exit("Check the host declarations and symbol bindings.\n" + "\n".join(sorted(errors)))


if __name__ == "__main__":
    check(Path(sys.argv[1]))
