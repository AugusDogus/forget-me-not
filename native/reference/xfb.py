"""Convert GYWEE9 framebuffers to RGB at the same stage of the display copy."""

import numpy as np


def decode(pixels: np.ndarray) -> np.ndarray:
    """Expand a GameCube Y0 Cb Y1 Cr framebuffer using limited-range BT.601."""
    pixels = pixels.astype(np.int32)
    y = 298 * (pixels[:, :, 0] - 16)
    u = np.repeat(pixels[:, ::2, 1], 2, axis=1) - 128
    v = np.repeat(pixels[:, 1::2, 1], 2, axis=1) - 128
    rgb = np.stack((y + 409 * v, y - 100 * u - 208 * v, y + 516 * u), axis=2)
    return np.clip((rgb + 128) >> 8, 0, 255).astype(np.uint8)


def _quantize(component: np.ndarray) -> np.ndarray:
    # Dolphin 2609 WriteXFBEncoder rounds the sample then divides by 256
    # for a UNORM8 target. The tested Vulkan backend rounds 127.5 down.
    rounded = np.rint(component).astype(np.int32)
    return rounded - (rounded >= 128)


def scanout(efb: np.ndarray) -> np.ndarray:
    """Model Dolphin's GXCopyDisp for the native RGB screenshot taken before it."""
    # GXNtsc480IntDf uses taps 8+8, 10+12+10, 8+8, with a divisor of 64.
    rows = np.pad(efb.astype(np.int32), ((1, 1), (0, 0), (0, 0)), mode="edge")
    rgb = (rows[:-2] + 2 * rows[1:-1] + rows[2:]) >> 2
    pixels = np.empty((*rgb.shape[:2], 2), dtype=np.uint8)
    r, g, b = rgb.transpose(2, 0, 1)
    pixels[:, :, 0] = _quantize((66 * r + 129 * g + 25 * b) / 255 + 16)
    # Chroma uses the average of each adjacent horizontal pair.
    r, g, b = (rgb[:, ::2] + rgb[:, 1::2]).transpose(2, 0, 1)
    pixels[:, ::2, 1] = _quantize((-38 * r - 74 * g + 112 * b) / 510 + 128)
    pixels[:, 1::2, 1] = _quantize((112 * r - 94 * g - 18 * b) / 510 + 128)
    return decode(pixels)
