"""Small rejection tests for lossless motion GIF qualification."""
from pathlib import Path
import tempfile
import unittest

from PIL import Image

from report_interference_motion import validate_animation


class AnimationValidation(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.addCleanup(self.directory.cleanup)
        self.path = Path(self.directory.name) / "review.gif"
        palette = [value for index in range(256) for value in (index, 255 - index, index // 2)]
        self.frames = [Image.new("P", (8, 6), index) for index in (3, 12, 29)]
        for frame in self.frames:
            frame.putpalette(palette)
        self.durations = [80, 80, 600]

    def save(self, frames=None, durations=None, loop=0):
        frames = frames or self.frames
        frames[0].save(self.path, save_all=True, append_images=frames[1:], optimize=False,
                       duration=durations or self.durations, disposal=2, loop=loop)

    def test_exact_rgb_and_timeline(self):
        self.save()
        receipt = validate_animation(self.path, self.frames, self.durations)
        self.assertEqual(receipt["total_duration_ms"], 760)
        self.assertEqual(receipt["final_input_pause_ms"], 600)
        self.assertTrue(receipt["decoded_rgb_and_timeline_exact"])
        self.assertEqual(receipt["input_frame_bindings"], receipt["decoded_frame_bindings"])

    def test_reject_changed_rgb(self):
        changed = [frame.copy() for frame in self.frames]
        changed[1].putpixel((2, 3), 99)
        self.save(changed)
        with self.assertRaisesRegex(ValueError, "RGB or presentation timeline"):
            validate_animation(self.path, self.frames, self.durations)

    def test_reject_changed_duration_and_loop(self):
        self.save(durations=[80, 90, 600])
        with self.assertRaisesRegex(ValueError, "RGB or presentation timeline"):
            validate_animation(self.path, self.frames, self.durations)
        self.save(loop=1)
        with self.assertRaisesRegex(ValueError, "loop"):
            validate_animation(self.path, self.frames, self.durations)

    def test_coalesced_identical_frames(self):
        # The expected repeated input is represented by one longer encoded
        # frame; decoded segmentation differs but the exact timeline agrees.
        self.save(durations=[160, 80, 600])
        expected = [self.frames[0], self.frames[0], self.frames[1], self.frames[2]]
        receipt = validate_animation(self.path, expected, [80, 80, 80, 600])
        self.assertEqual(receipt["input_frames"], 4)
        self.assertEqual(receipt["decoded_frames"], 3)
        self.assertEqual(receipt["total_duration_ms"], 840)


if __name__ == "__main__":
    unittest.main()
