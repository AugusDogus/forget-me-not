"""Check cross-platform dialogue bindings in the generated game images."""

import re
import sys
from pathlib import Path

# CardConsole::Dialog is the scene's name for MenuDialog. The complete
# destructor of this abstract class is an illegal instruction on Darwin.
# Inspect the bound calls so cross builds can catch the bug without a disc.
bound = Path(sys.argv[1])
unit = bound / "wlp1" / "wlp1_methods_Logic0003A7F0.cpp.ll"
calls = re.findall(r"\bcall [^@\n]*@_ZN10MenuDialog(D[012])Ev\(", unit.read_text())
if set(calls) != {"D2"}:
    sys.exit(f"Expected only MenuDialog base destructor calls (D2) in {unit}, got {sorted(set(calls))}")

# The dialogue, playback and choice menu put four floats before their
# color words. Binding these calls to the colors-first overload positions
# glyphs off screen on Win64, even though the draw count stays correct.
for source in ("Logic80101C34", "Logic80103048", "Logic801057D0"):
    unit = bound / "game" / f"game_methods_{source}.cpp.ll"
    calls = re.findall(r"\bcall [^@\n]*@_ZN13MessageLayoutC1E(\w+)\(", unit.read_text())
    if set(calls) != {"iffffjj"}:
        sys.exit(f"Expected coordinates before colors in {unit}, got {sorted(set(calls))}")
