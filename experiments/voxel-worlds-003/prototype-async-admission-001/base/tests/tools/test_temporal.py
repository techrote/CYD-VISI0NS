import math
import sys
import unittest
from pathlib import Path
from PIL import Image

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"tools"))
from temporal_review import difference


class TemporalObservationTests(unittest.TestCase):
    def test_small_single_channel_change_is_counted(self):
        before=Image.new("RGB",(2,1),(0,0,0))
        after=before.copy();after.putpixel((1,0),(1,0,0))
        observed=difference(before,after)
        self.assertAlmostEqual(observed["rgb_mean_absolute_change"],1/6)
        self.assertAlmostEqual(observed["rgb_rms_change"],math.sqrt(1/6))
        self.assertEqual(observed["maximum_channel_change"],1)
        self.assertEqual(observed["changed_pixel_fraction"],0.5)

    def test_identical_and_full_range_frames(self):
        black=Image.new("RGB",(2,2),(0,0,0))
        white=Image.new("RGB",(2,2),(255,255,255))
        self.assertEqual(difference(black,black),{
            "rgb_mean_absolute_change":0,"rgb_rms_change":0,
            "maximum_channel_change":0,"changed_pixel_fraction":0})
        self.assertEqual(difference(black,white),{
            "rgb_mean_absolute_change":255,"rgb_rms_change":255,
            "maximum_channel_change":255,"changed_pixel_fraction":1})
