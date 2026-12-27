"""Build desktop app icons from the memory card sprite with Pillow."""

from pathlib import Path

from PIL import Image


def scale(sprite: Image.Image, size: int, *, dock: bool = False) -> Image.Image:
    # Keep the original pixel grid at integer multiples. Filter only the small
    # in-between sizes requested by desktop scaling and leave room in the Dock.
    edge = size * 13 // 16 if dock and size >= 128 else size
    if edge % sprite.width == 0:
        pixels = sprite.resize((edge, edge), Image.Resampling.NEAREST)
    else:
        pixels = sprite.resize((edge, edge), Image.Resampling.LANCZOS)
    if size == edge:
        return pixels
    icon = Image.new("RGBA", (size, size))
    icon.paste(pixels, ((size - edge) // 2,) * 2)
    return icon


if __name__ == "__main__":
    source = Path(__file__).with_name("Forget-Me-Not.png")
    with Image.open(source) as sprite:
        windows = [scale(sprite, n) for n in (16, 24, 32, 48, 64, 128, 256)]
        windows[-1].save(source.with_suffix(".ico"), append_images=windows[:-1])
        windows[-1].save(source.with_name("Forget-Me-Not-256.png"))
        mac = [scale(sprite, n, dock=True) for n in (32, 64, 128, 256, 512, 1024)]
        mac[-1].save(source.with_suffix(".icns"), append_images=mac)
