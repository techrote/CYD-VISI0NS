"""Offline negative controls; never reads physical campaign output."""
import copy
import json
from pathlib import Path
import unittest
import audit_completed

MANIFEST = json.loads((Path(__file__).resolve().parent / "manifest.json").read_text())
def fixture():
    o = MANIFEST["records"][0]
    case = {k: o[k] for k in ("scene", "preset", "palette", "seed")}
    case.update({"param_x": .5, "param_y": .5, "horizon_row": -1, "telemetry_drops_baseline": 0})
    begin = {k: o[k] for k in ("scene", "preset", "palette", "seed")}
    begin.update({"source": MANIFEST["package_source_commit"][:12], "request_id": 1001,
        "model": "default", "hud": False, "samples": 96, "warmup": 30,
        "simulation": "one-fixed-step-per-present", "x": .5, "y": .5,
        "horizon_override_row": -1, "compute": True, "parallel": True,
        "damage": False, "cap_fps": 0, "transport": "window"})
    end = {k: o[k] for k in ("frame_hash", "state_hash")}
    end.update({"samples": 96, "request_id": 1001, "external_commands": 0,
                "telemetry_drops": 0, "frame_hash_scope": "post-window-software-raster"})
    return {"outcome": "MEASURED", "invalid_attempts": [],
        "source_tree_sha256": MANIFEST["package_source_tree_sha256"],
        "firmware_sha256": MANIFEST["package_image_sha256"], "samples_per_cohort": 96,
        "cohorts": [{"case": case, "begin": begin, "end": end,
                     "samples": [{"request_id": 1001, "i": i, "steps": 1} for i in range(96)]}]}
class AuditTests(unittest.TestCase):
    def test_known_oracle(self):
        result = audit_completed.audit(fixture(), MANIFEST)
        self.assertEqual(result["outcome"], "HOST_TARGET_SOFTWARE_HASHES_MATCH")
        self.assertEqual((result["cohorts"], result["samples"]), (1, 96))
    def test_incomplete_capture(self):
        for state in ("RUNNING", "FAILED_CAPTURE", "FAILED_RESTORE", None):
            d = fixture(); d["outcome"] = state
            with self.assertRaises(ValueError): audit_completed.audit(d, MANIFEST)
    def test_changed_controls(self):
        for field, value in (("palette", 0), ("seed", 1), ("x", .6), ("y", .4),
                             ("horizon_override_row", 32), ("warmup", 29),
                             ("samples", 95), ("hud", True), ("source", "other")):
            d = fixture(); d["cohorts"][0]["begin"][field] = value
            with self.assertRaises(ValueError): audit_completed.audit(d, MANIFEST)
    def test_changed_end_hash(self):
        for field in ("frame_hash", "state_hash", "frame_hash_scope"):
            d = fixture(); d["cohorts"][0]["end"][field] = "0000000000000000"
            with self.assertRaises(ValueError): audit_completed.audit(d, MANIFEST)
    def test_sample_window(self):
        d = fixture(); d["cohorts"][0]["samples"].pop()
        with self.assertRaises(ValueError): audit_completed.audit(d, MANIFEST)
        d = fixture(); d["cohorts"][0]["samples"][5]["steps"] = 2
        with self.assertRaises(ValueError): audit_completed.audit(d, MANIFEST)
        d = fixture(); d["cohorts"].append(copy.deepcopy(d["cohorts"][0]))
        with self.assertRaises(ValueError): audit_completed.audit(d, MANIFEST)
    def test_identity(self):
        for field in ("firmware_sha256", "source_tree_sha256"):
            d = fixture(); d[field] = "0" * 64
            with self.assertRaises(ValueError): audit_completed.audit(d, MANIFEST)
    def test_loss_and_modification(self):
        for field, value in (("telemetry_drops", 1), ("external_commands", 1)):
            d = fixture(); d["cohorts"][0]["end"][field] = value
            with self.assertRaises(ValueError): audit_completed.audit(d, MANIFEST)
        d = fixture(); d["invalid_attempts"] = [{}]
        with self.assertRaises(ValueError): audit_completed.audit(d, MANIFEST)
if __name__ == "__main__": unittest.main(verbosity=2)
