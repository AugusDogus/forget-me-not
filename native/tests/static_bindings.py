"""Check the native base destructor selected for the card menu's virtual dialog."""

import re
import sys
from pathlib import Path

# CardConsole::Dialog is the scene's name for MenuDialog. The complete
# destructor of this abstract class is an illegal instruction on Darwin.
# Inspect the bound calls so cross builds can catch the bug without a disc.
unit = Path(sys.argv[1]) / "wlp1" / "wlp1_methods_Logic0003A7F0.cpp.ll"
calls = re.findall(r"\bcall [^@\n]*@_ZN10MenuDialog(D[012])Ev\(", unit.read_text())
if set(calls) != {"D2"}:
    sys.exit(f"Expected only MenuDialog base destructor calls (D2) in {unit}, got {sorted(set(calls))}")
