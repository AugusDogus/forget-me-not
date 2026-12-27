"""Small, synthetic checks for visual regressions and incomplete captures."""

import tempfile
import unittest
from pathlib import Path

import numpy as np
from PIL import Image

from .compare import compare
from .visual import CHECKPOINTS, Route, difference, read_rgb, require_capture


class VisualTests(unittest.TestCase):
    def test_distinguish_noise_from_missing_detail(self):
        image = np.full((448, 640, 3), 120, dtype=np.uint8)
        self.assertTrue(difference(image, image + 1).matches)
        self.assertFalse(difference(image, image + 6).matches)
        # A missing icon in one corner has very little effect on global means.
        missing = image.copy()
        missing[-20:, -20:] = 0
        self.assertFalse(difference(image, missing).matches)
        self.assertFalse(difference(missing, image).matches)

    def test_detect_stripes_despite_zero_average_bias(self):
        image = np.full((448, 640, 3), 120, dtype=np.uint8)
        striped = image.copy()
        striped[:64, :80:2] += 24
        striped[:64, 1:80:2] -= 24
        self.assertFalse(difference(image, striped).matches)

    def test_reject_sparse_large_errors_in_a_single_channel(self):
        image = np.zeros((448, 640, 3), dtype=np.uint8)
        noisy = image.copy()
        noisy[::8, ::8, 0] = 33
        result = difference(image, noisy)
        self.assertAlmostEqual(result.outliers, 100 / 64)
        self.assertFalse(result.matches)

    def test_reject_wrong_frame_size(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "000201.png"
            Image.new("RGB", (640, 480)).save(path)
            with self.assertRaisesRegex(ValueError, "640x448"):
                read_rgb(path)

    def test_reject_missing_image_before_starting_replay(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory)
            for filename in ("trace.txt", "new-game.tape", "000003.png"):
                (path / filename).touch()
            with self.assertRaisesRegex(ValueError, "000201.png"):
                require_capture(Route.BEACH, path)

    def test_two_truncated_traces_are_incomplete(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "trace.txt"
            path.write_text("frame=1 scene=41 mode=-1 next=-1 events=2048 elapsed_ms=16 "
                            "buttons=0 pressed=0 released=0 repeat=0 interval=1 vi=36\n")
            with self.assertRaisesRegex(ValueError, "Expected 1800"):
                compare(path, path, expected_frames=1800)

    def test_checkpoints_follow_the_first_flush_and_fit_the_replay(self):
        for route, frames in CHECKPOINTS.items():
            with self.subTest(route=route):
                self.assertGreaterEqual(min(frames), 2)
                self.assertLessEqual(max(frames), route.value)
