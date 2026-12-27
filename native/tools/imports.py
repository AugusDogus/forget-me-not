"""Expose only the game and SDK symbols needed by the three scene modules."""

import subprocess
import sys
from pathlib import Path

output, *images = sys.argv[1:]
names = set()
provided = set()
for image in images:
    symbols = subprocess.check_output(["llvm-nm", "--dynamic", "--format=posix", image],
                                      text=True)
    for line in symbols.splitlines():
        name, kind, *_ = line.split()
        if kind == "U":
            names.add(name.split("@")[0])
        elif kind.isupper():
            provided.add(name)
Path(output).write_text("{\n" + "".join(f'  "{name}";\n' for name in sorted(names - provided)) + "};\n")
