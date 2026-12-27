"""Draw the README treemaps from the four GYWEE9 symbol lists without a disc."""

import re
from bisect import bisect_right
from collections import Counter
from pathlib import Path
from typing import NamedTuple

ROOT = Path(__file__).resolve().parents[1]
CONFIG = ROOT / "config" / "GYWEE9"
WIDTH, HEIGHT, TOP = 1024, 568, 39
FONT = "-apple-system, 'Segoe UI', 'Noto Sans', Helvetica, Arial, sans-serif"
THEMES = {
    "progress.svg": ("#ffffff", "#1f2328", "#59636e"),
    "progress-dark.svg": ("#0d1117", "#f0f6fc", "#a7b3c2"),
}
COLORS = {
    "Farm life": ("#32764f", "#ffffff"),
    "Valley": ("#226e83", "#ffffff"),
    "Engine": ("#edb853", "#2d2516"),
    "Modules": ("#ad4d36", "#ffffff"),
    "Libraries": ("#56647b", "#ffffff"),
}

# First function in each stretch of related code in main.dol. The labels
# describe the main subject, not recovered translation unit boundaries.
RANGES = {
    0x80003100: ("Libraries", "Runtime"),
    0x80005980: ("Engine", "Game loop and saves"),
    0x80015F34: ("Valley", "World maps"),
    0x80027F28: ("Engine", "Motion"),
    0x8002FDF8: ("Farm life", "Player actions"),
    0x8004FA98: ("Farm life", "Inventory"),
    0x800589D0: ("Valley", "Residents and family"),
    0x80082B94: ("Engine", "Camera and shadows"),
    0x800878B8: ("Farm life", "Barn"),
    0x8008E390: ("Farm life", "Crops and trees"),
    0x800A5D5C: ("Farm life", "Livestock"),
    0x800D701C: ("Valley", "Sky and effects"),
    0x800E0250: ("Farm life", "Menus and cooking"),
    0x800FB130: ("Engine", "Text and prompts"),
    0x80107E44: ("Valley", "Events"),
    0x801128A0: ("Valley", "Conversations"),
    0x80129284: ("Engine", "Camera and shadows"),
    0x801298B8: ("Engine", "Audio"),
    0x8012AD44: ("Engine", "Camera and shadows"),
    0x80130C60: ("Farm life", "Orders"),
    0x80137F70: ("Valley", "Locations and seasons"),
    0x80148F78: ("Valley", "Weather and terrain"),
    0x80159560: ("Valley", "Pets and wildlife"),
    0x8016F0D0: ("Farm life", "Fishing"),
    0x80174D64: ("Engine", "Scenes and display"),
    0x80189B88: ("Engine", "Audio"),
    0x8018E048: ("Engine", "Files and collision"),
    0x8019C020: ("Engine", "Rendering"),
    0x801B0A18: ("Libraries", "Dolphin SDK"),
    0x801D3434: ("Libraries", "MusyX"),
    0x801F4904: ("Libraries", "Dolphin SDK"),
    0x801FC0B4: ("Libraries", "THP video"),
    0x80203B4C: ("Libraries", "Dolphin SDK"),
    0x80203E9C: ("Libraries", "HAL SysDolphin"),
    0x8022EAF4: ("Libraries", "MetroTRK"),
    0x80235844: ("Libraries", "Runtime"),
}
MODULES = {"wlp0": "Minigames", "wlp1": "Menus and saves", "wlp2": "Rooms"}
FUNCTION = re.compile(r"^(\S+) = \.(?:init|text):(0x\w+); // type:function size:(0x\w+)", re.M)


def code_sizes() -> dict[str, Counter[str]]:
    groups = {kind: Counter() for kind in COLORS}
    starts = sorted(RANGES)
    functions = 0
    for module in ("", *MODULES):
        symbols = (CONFIG / module / "symbols.txt").read_text()
        for name, offset, size in FUNCTION.findall(symbols):
            # objdiff treats the exception vector table as a section, not a function.
            if name == "TRKExceptionVectors":
                continue
            if module:
                kind, label = "Modules", MODULES[module]
            else:
                start = starts[bisect_right(starts, int(offset, 16)) - 1]
                kind, label = RANGES[start]
            groups[kind][label] += int(size, 16)
            functions += 1
    total = sum(group.total() for group in groups.values())
    if (functions, total) != (15328, 2945736):
        raise ValueError(f"Check the symbol lists. Counted {functions:,} functions and {total:,} bytes")
    return groups


class Rect(NamedTuple):
    x: float
    y: float
    w: float
    h: float


def squarify(items: list[tuple[str, int]], area: Rect) -> dict[str, Rect]:
    """Squarified treemap (Bruls, Huizing, van Wijk) of items sorted from large to small."""
    placed: dict[str, Rect] = {}
    items = sorted(items, key=lambda item: -item[1])
    x, y, w, h = area
    while items:
        scale = w * h / sum(size for _, size in items)
        side = min(w, h)

        def worst(count: int) -> float:
            row = [size * scale for _, size in items[:count]]
            depth = sum(row) / side
            return max(max(depth * depth / a, a / (depth * depth)) for a in row)

        count = 1
        while count < len(items) and worst(count + 1) <= worst(count):
            count += 1
        depth = sum(size for _, size in items[:count]) * scale / side
        at = 0.0
        for name, size in items[:count]:
            length = size * scale / depth
            placed[name] = Rect(x, y + at, depth, length) if w >= h else Rect(x + at, y, length, depth)
            at += length
        x, y, w, h = (x + depth, y, w - depth, h) if w >= h else (x, y + depth, w, h - depth)
        items = items[count:]
    return placed


def inset(rect: Rect, by: float) -> Rect:
    return Rect(rect.x + by, rect.y + by, max(rect.w - 2 * by, 1), max(rect.h - 2 * by, 1))


def tile(rect: Rect, name: str, size: int, fill: str, ink: str) -> str:
    x, y, w, h = rect
    out = [
        f'<g fill="{ink}"><title>{name}, {size:,} bytes of code</title>',
        f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" rx="4" fill="{fill}"/>',
    ]
    pad = 5 if w < 90 else 8
    words = name.split()
    options = [[name]] + [[" ".join(words[:i]), " ".join(words[i:])] for i in range(1, len(words))]
    options.append(words)
    options.sort(key=lambda lines: (len(lines), max(map(len, lines))))
    for font in (17, 15, 13, 11):
        for lines in options:
            height = len(lines) * (font + 2)
            if max(map(len, lines)) * font * 0.6 + 2 * pad > w or height + 11 > h:
                continue
            for i, line in enumerate(lines):
                baseline = y + 6 + font + i * (font + 2)
                out.append(f'<text x="{x + pad:.1f}" y="{baseline:.1f}" font-size="{font}" font-weight="600">{line}</text>')
            if height + 28 <= h and w > 51:
                module = next((key for key, title in MODULES.items() if title == name), "")
                prefix = f"{module} · " if module else ""
                out.append(f'<text x="{x + pad:.1f}" y="{y + height + 21:.1f}" font-size="12">{prefix}{size / 1024:.0f} KiB</text>')
            return "".join(out) + "</g>"
    raise ValueError(f"Tile too small for {name}")


def draw(groups: dict[str, Counter[str]], background: str, ink: str, muted: str) -> str:
    totals = {kind: group.total() for kind, group in groups.items()}
    total = sum(totals.values())
    out = [
        f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {WIDTH} {HEIGHT}" width="{WIDTH}" height="{HEIGHT}" role="img" font-family="{FONT}">',
        f'<title>Harvest Moon: A Wonderful Life. All {total:,} bytes of measured PowerPC code by system.</title>',
        f'<rect width="{WIDTH}" height="{HEIGHT}" fill="{background}"/>',
    ]
    for i, (kind, size) in enumerate(totals.items()):
        x = 2 + i * 154
        share = f"{100 * size / total:.0f}%"
        out.append(f'<rect x="{x}" y="10" width="14" height="14" rx="3" fill="{COLORS[kind][0]}"/>')
        out.append(f'<text x="{x + 20}" y="22" font-size="15" fill="{ink}">{kind} <tspan fill="{muted}">{share}</tspan></text>')
    out.append(f'<text x="{WIDTH - 2}" y="22" font-size="15" text-anchor="end" fill="{muted}">{total:,} bytes of PowerPC code</text>')
    for kind, area in squarify(list(totals.items()), Rect(0, TOP, WIDTH, HEIGHT - TOP)).items():
        for name, rect in squarify(list(groups[kind].items()), inset(area, 2)).items():
            out.append(tile(inset(rect, 1), name, groups[kind][name], *COLORS[kind]))
    return "\n".join([*out, "</svg>", ""])


if __name__ == "__main__":
    sizes = code_sizes()
    for file, colors in THEMES.items():
        (ROOT / "assets" / file).write_text(draw(sizes, *colors))
