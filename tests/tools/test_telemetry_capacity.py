"""Formatter regression: accepted signed zero must not shrink capacity proofs."""
import importlib.util
from pathlib import Path
import unittest

SPEC=importlib.util.spec_from_file_location('capacity',Path(__file__).parents[1]/'display/check_telemetry_capacity.py')
capacity=importlib.util.module_from_spec(SPEC);SPEC.loader.exec_module(capacity)

class UnitControlFormatTests(unittest.TestCase):
    def test_signed_zero_and_fractional_trailing_zeroes(self):
        for token in ('%.5f','%.6f'):
            bound=capacity.unit_float_bound(token)
            self.assertEqual(bound,token % -0.0)
            for value in (-0.0,0.0,0.13,0.87,0.99999994,1.0):
                emitted=token % value
                self.assertGreaterEqual(len(bound),len(emitted))
        self.assertEqual('%.6f' % 0.13,'0.130000')
        self.assertEqual('%.6f' % 0.87,'0.870000')

    def test_unknown_precision_requires_review(self):
        with self.assertRaises(AssertionError):capacity.unit_float_bound('%.7f')

if __name__=='__main__':unittest.main()
