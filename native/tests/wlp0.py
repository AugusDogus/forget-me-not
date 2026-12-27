"""Select the bound board code and its game imports for the native WLP0 test."""

import shlex
import sys
from pathlib import Path


def inputs(folder, image):
    return shlex.split((folder / "bound" / image / "inputs").read_text())


def board_inputs(folder):
    # Leave out other scene tables and shared code with separate game definitions.
    for path in inputs(folder, "wlp0"):
        name = Path(path).name
        if ("/src/wlp0/methods/" in path or name.startswith("wlp0_methods_") or
                name.endswith("MiniStates8037E2B8.cpp.o") or name == "adjustments.o"):
            yield path
    for path in inputs(folder, "game"):
        if path.endswith(("Agc.cpp.o", "Random.cpp.o", "TaskCallbacks.cpp.o", "ListsInline.cpp.o")):
            yield path


if __name__ == "__main__":
    build, response = map(Path, sys.argv[1:])
    response.write_text("".join(f'"{path}"\n' for path in board_inputs(build)))
