"""Exercise the console display conversion without a disc, a GPU or Dolphin."""

import unittest

import numpy as np

from .xfb import decode, scanout


class DisplayTests(unittest.TestCase):
    def test_luma_order_and_shared_chroma(self):
        # Each YUYV pair has two separate luma samples and one chroma sample.
        pair = np.array([[[16, 128], [235, 128]]], dtype=np.uint8)
        np.testing.assert_array_equal(decode(pair), [[[0, 0, 0], [255, 255, 255]]])

    def test_black_white_and_mixed_pair(self):
        pixels = np.array([[[0, 0, 0]] * 2 + [[255, 255, 255]] * 2 +
                           [[255, 0, 0], [0, 0, 255]]], dtype=np.uint8)
        # The first two pairs also occur in Dolphin's initial logo frames.
        np.testing.assert_array_equal(scanout(pixels), [
            [[0, 1, 0], [0, 1, 0], [253, 255, 253], [253, 255, 253],
             [150, 25, 149], [103, 0, 102]]])

    def test_vertical_filter(self):
        pixels = np.zeros((3, 2, 3), dtype=np.uint8)
        pixels[1] = 255
        np.testing.assert_array_equal(scanout(pixels)[:, 0],
                                      [[61, 64, 61], [126, 129, 126], [61, 64, 61]])
