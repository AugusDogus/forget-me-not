"""Capture live options on the title screen. Pass --screenshots NEW_DIR to keep the PNGs."""

import argparse
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

try:
    from PIL import Image, ImageChops, ImageStat
except ImportError:
    Image = None


def skip(reason: str) -> None:
    print(f"Skipping desktop test. {reason}", file=sys.stderr)
    sys.exit(77)


def virtual_display(root: Path, xvfb: Path, command: list[str | Path], *, picker: bool = False) -> None:
    """Run only on a new X server with a temporary home, disabled hardware input and dummy audio."""
    if not os.access(xvfb, os.X_OK):
        skip("Install xvfb-run to start a private X server.")
    path = f"{xvfb.parent}:{os.environ['PATH']}"
    programs = ["Xvfb", "xauth"]
    if picker:
        programs.extend(["zenity", "xdotool"])
    for tool in programs:
        if not shutil.which(tool, path=path):
            skip(f"Install {tool} to run this check.")
    env = {key: os.environ[key] for key in ("LD_LIBRARY_PATH", "VK_DRIVER_FILES", "VK_ICD_FILENAMES",
                                           "ASAN_OPTIONS", "UBSAN_OPTIONS", "LP_NUM_THREADS") if key in os.environ}
    for name in ("HOME", "XDG_RUNTIME_DIR", "XDG_DATA_HOME", "XDG_CACHE_HOME", "XDG_CONFIG_HOME", "TMPDIR"):
        directory = root / name
        directory.mkdir(mode=0o700)
        env[name] = str(directory)
    env.update(PATH=path, AWL_TEST_VIRTUAL_DISPLAY="1", SDL_VIDEO_DRIVER="x11", SDL_AUDIO_DRIVER="dummy",
               SDL_JOYSTICK_HIDAPI="0", SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT="0xface/0xcafe")
    if picker:
        env.update(SDL_FILE_DIALOG_DRIVER="zenity", GDK_BACKEND="x11", GSK_RENDERER="cairo",
                   GTK_A11Y="none", GTK_USE_PORTAL="0", GSETTINGS_BACKEND="memory", GIO_USE_VFS="local",
                   DBUS_SESSION_BUS_ADDRESS=f"unix:path={root}/no-session-bus")
    subprocess.run([xvfb, "-a", "-s", "-screen 0 1280x800x24", *command], cwd=root, env=env, check=True)


def verify(root: Path) -> None:
    enhancements = ("resolution", "motion", "filtering", "lighting")
    for frame, scale in (("original", 1), ("repeat", 1), ("restored", 2), ("reopened", 2), ("bound", 2)):
        with Image.open(root / f"{frame}.png") as image:
            if image.size != (640 * scale, 448 * scale):
                sys.exit(f"F9 comparison expected {scale}x on {frame}, got {image.size}")

    # Aurora fits the render target to the existing window on each aspect
    # change. Map the result back to the game's coordinates for region checks.
    def load(name: str, width: int):
        with Image.open(root / f"{ratio}-{name}.png") as source:
            if abs(source.height - source.width * 448 / width) > 1:
                sys.exit(f"{ratio} {name} has the wrong proportions at {source.size}")
            if name in enhancements and source.size != (2 * width, 896):
                sys.exit(f"{ratio} {name} lost the selected 2x resolution at {source.size}")
            return source.convert("RGB").resize((width, 448), Image.Resampling.NEAREST)

    def text(page: str, label: str, box: tuple[int, int, int, int], minimum: int, *, selected: bool = False) -> None:
        # The dimmed backdrop stays below the white/mint glyphs. The selected
        # binding and title shortcut instead use the font's yellow highlight.
        region = pages[page].crop(box)
        channel = region.getchannel("G")
        if selected:
            channel = ImageChops.subtract(region.getchannel("R"), region.getchannel("B"))
        pixels = sum(channel.histogram()[90 if selected else 210:])
        if pixels < minimum:
            sys.exit(f"{ratio} {page} is missing {label} in {box} ({pixels} bright pixels)")

    ratios = (("4x3", 640), ("16x9", 796), ("16x10", 716), ("21x9", 1046))
    for index, (ratio, width) in enumerate(ratios):
        target = ratios[(index + 1) % len(ratios)][1]
        margin = (width - 640) // 2
        captures = ("title", "home", "display", *enhancements, "sound", "keyboard", "gamepad", "resumed")
        full = {page: load(page, width) for page in captures}
        pages = {page: image.crop((margin, 0, margin + 640, 448)) for page, image in full.items()}
        for page in ("title", "resumed"):
            text(page, "title logo", (130, 50, 510, 211), 10000)
            text(page, "options shortcut", (74, 390, 566, 421), 200, selected=True)
        text("home", "heading", (204, 80, 438, 116), 200)
        text("home", "hand cursor", (188, 122, 228, 160), 60)
        text("home", "navigation guide", (63, 333, 578, 364), 300)
        for page, y in (("display", 126), ("resolution", 158), ("motion", 190),
                        ("filtering", 222), ("lighting", 254), ("sound", 125)):
            text(page, "selected row", (100, y, 325, y + 32), 240, selected=True)
            text(page, "current value", (421, y, 579, y + 32), 60, selected=True)
        for page in ("keyboard", "gamepad"):
            text(page, "heading", (220, 47, 424, 83), 240)
            text(page, "A binding", (440, 90, 580, 124), 85, selected=True)
            text(page, "action names", (98, 127, 250, 346), 180)
            text(page, "bindings", (320, 127, 575, 346), 350 if page == "keyboard" else 800)

        # Both sides must come from the same paused title frame, even at 21:9.
        dimmed = full["resumed"].point(lambda value: round(value * 2 / 3))
        difference = ImageChops.difference(full["home"], dimmed)
        for edge in (0, width - margin - 38):
            strip = (edge, 0, edge + margin + 38, 448)
            if (max(ImageStat.Stat(difference.crop(strip)).mean) > 3 or
                    ImageStat.Stat(full["home"].crop(strip).convert("L")).stddev[0] < 8):
                sys.exit(f"{ratio} options lost the paused scene at {strip}")
        resized = load("resize", target)
        if target > width:
            border = (target - width) // 2 - 4  # Ignore filtering at the frozen image edge.
            for edge in (0, target - border):
                if resized.crop((edge, 0, edge + border, 448)).convert("L").getextrema()[1] > 8:
                    sys.exit(f"{ratio} left a bright margin after widening the paused scene")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("xvfb", type=Path)
    parser.add_argument("binary", type=Path)
    parser.add_argument("disc", type=Path)
    parser.add_argument("--screenshots", type=Path)
    args = parser.parse_args()
    if Image is None or not hasattr(Image, "Resampling"):
        skip("Install Pillow 9.1 or newer to check the rendered frames.")
    with tempfile.TemporaryDirectory() as work:
        root = Path(work)
        command = [args.binary.resolve(), "--iso", args.disc.resolve(), "--card", root / "card", "--frames", "1250"]
        virtual_display(root, args.xvfb.resolve(), command)
        if args.screenshots:
            args.screenshots.mkdir(parents=True)
            for image in root.glob("*.png"):
                shutil.copyfile(image, args.screenshots / image.name)
        settings = (root / "card/settings.ini").read_text().splitlines()
        for entry in ("key_a = =", "key_b = F9", "aspect = 4:3", "resolution = 2", "interpolate = on",
                      "filtering = on", "pixel_lighting = on"):
            if entry not in settings:
                sys.exit(f"Options did not save {entry!r}.")
        verify(root)


if __name__ == "__main__":
    main()
