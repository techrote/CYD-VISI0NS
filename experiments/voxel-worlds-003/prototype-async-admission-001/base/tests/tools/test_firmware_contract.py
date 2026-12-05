"""Cross-language protocol regression checks using an actual-source model transcript."""
import copy
import json
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from verify_firmware_model import validate_transcript


class FirmwareContract(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((ROOT / "tests/firmware/evidence/source-model-normal.json").read_text())

    def test_actual_source_transcript(self):
        result = validate_transcript(self.receipt)
        self.assertTrue(result["pass"])
        self.assertGreaterEqual(result["kernel_cohorts_validated"], 1)
        self.assertEqual(result["physical_cyd"], "NOT-RUN")

    def test_inflated_numerical_tolerance(self):
        receipt = copy.deepcopy(self.receipt)
        next(r for r in receipt["records"] if r.get("type") == "kernel_check")["limit"] += 1
        with self.assertRaisesRegex(ValueError, "tolerance"):
            validate_transcript(receipt)

    def test_missing_restoration(self):
        receipt = copy.deepcopy(self.receipt)
        index = next(i for i, r in enumerate(receipt["records"]) if r.get("type") == "kernels_restore")
        receipt["records"].pop(index)
        with self.assertRaises(ValueError):
            validate_transcript(receipt)

    def test_conflicting_exact_output(self):
        receipt = copy.deepcopy(self.receipt)
        result = next(r for r in receipt["records"] if r.get("type") == "kernel_result" and r["id"] == "oscillator_unrolled")
        result["output_hash"] = "0000000000000000"
        with self.assertRaisesRegex(ValueError, "hashes disagree"):
            validate_transcript(receipt)

    def test_cannot_relabel_as_physical(self):
        receipt = copy.deepcopy(self.receipt)
        receipt["physical"] = "PASS"
        with self.assertRaisesRegex(ValueError, "explicitly synthetic"):
            validate_transcript(receipt)


if __name__ == "__main__":
    unittest.main()
