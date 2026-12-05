"""Offline evidence-validator checks; no serial dependency or hardware access."""
from copy import deepcopy
import json
from pathlib import Path
import tempfile
import unittest
import analyze
import campaign

BASE = campaign.ROOT / "experiments/voxel-worlds-001/evidence/native-rendering-renaissance-001"

class ValidatorTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.package = campaign.load_package(BASE / "installed-image-001/ota-app-only")
        cls.receipt = campaign.verify_install(BASE / "ota-install-final-002/receipt.json", cls.package)
        cls.data = json.loads((BASE / "final-physical-campaign-002/results.json").read_text(encoding="utf-8"))

    def fixture(self):
        c = deepcopy(self.data["cohorts"][0])
        d = {"outcome": "MEASURED", "invalid_attempts": [], "rig_package": self.package,
             "firmware_sha256": self.package["image_sha256"], "source_tree_sha256": self.package["source_tree_sha256"],
             "initial_status": self.data["initial_status"], "final_status": self.data["final_status"],
             "rig_plan": [c["case"]], "cohorts": [c]}
        raw = {c["begin"]["request_id"]: {k: deepcopy(c[k]) for k in ("begin", "samples", "end")}}
        return d, c, raw

    def test_known_physical_record_and_package(self):
        d, c, raw = self.fixture()
        campaign.validate_cohort(c, self.package)
        result = analyze.audit(d, self.package, raw)
        self.assertEqual(result["pooled"]["samples"], 96)
        self.assertEqual(result["pooled"]["passes_12fps"], 96)
        self.assertEqual(result["pooled"]["passes_28fps"], 0)

    def test_profile_plans(self):
        self.assertEqual(len(campaign.make_plan("qualification", 2)), 36)
        k = campaign.make_plan("kernels", 2)
        self.assertEqual(len(k), 24)
        self.assertEqual({c["parallel"] for c in k}, {1})
        self.assertEqual({c["compute"] for c in k}, {0, 1})
        self.assertEqual(len({analyze.key(c) for c in k}), 24)

    def test_bad_live_identity(self):
        for field, value in (("mac", "00:00:00:00:00:00"), ("lcd_hz", 80000000), ("ready", False)):
            b = deepcopy(self.data["initial_status"])
            b["status"][field] = value
            with self.assertRaises(ValueError):
                campaign.verify_identity(b, self.package)
        for field, value in (("source_tree_sha256", "0" * 64), ("image_state", 1), ("selected_offset", 0x10000)):
            b = deepcopy(self.data["initial_status"])
            b["ota_status"][field] = value
            with self.assertRaises(ValueError):
                campaign.verify_identity(b, self.package)

    def test_missing_duplicate_wrong_request_and_partial_transfer(self):
        for mutate in (lambda c: c["samples"].pop(), lambda c: c["samples"].__setitem__(5, c["samples"][4]),
                       lambda c: c["samples"][0].update(request_id=999),
                       lambda c: c["samples"][0].update(transmitted_pixels=76799),
                       lambda c: c["end"].update(telemetry_drops=1),
                       lambda c: c["begin"].update(warmup=0),
                       lambda c: c.update(malformed_lines=[{"line_hex": "00"}])):
            _, c, _ = self.fixture()
            mutate(c)
            with self.assertRaises(ValueError):
                campaign.validate_cohort(c, self.package)

    def test_saved_result_cannot_replace_raw_evidence(self):
        d, c, raw = self.fixture()
        c["samples"][0]["interval_us"] += 1
        with self.assertRaises(ValueError):
            analyze.audit(d, self.package, raw)

    def test_missing_cohort_and_hash_divergence(self):
        d, c, raw = self.fixture()
        d["rig_plan"].append(dict(c["case"], repeat=99))
        with self.assertRaises(ValueError):
            analyze.audit(d, self.package, raw)

    def test_full_profile_plan_cannot_be_shortened(self):
        d, c, raw = self.fixture()
        with self.assertRaises(ValueError):
            analyze.audit(d, self.package, raw, campaign.make_plan("smoke", 1))
        d, c, raw = self.fixture()
        c2 = deepcopy(c)
        c2["case"]["repeat"] = 1
        for row in [c2["begin"], *c2["samples"], c2["end"]]:
            row["request_id"] = 999
        c2["end"]["state_hash"] = "ffffffffffffffff"
        d["rig_plan"].append(c2["case"])
        d["cohorts"].append(c2)
        raw[999] = {k: c2[k] for k in ("begin", "samples", "end")}
        with self.assertRaises(ValueError):
            analyze.audit(d, self.package, raw)

    def test_raw_packet_boundaries_and_bad_timed_row(self):
        _, c, _ = self.fixture()
        wire = b"".join((json.dumps(v) + "\n").encode() for v in [c["begin"], *c["samples"], c["end"]])
        with tempfile.TemporaryDirectory() as td:
            p = Path(td) / "uart.jsonl"
            chunks = [wire[:19], wire[19:1111], wire[1111:]]
            p.write_text("\n".join(json.dumps({"direction": "rx", "hex": chunk.hex()}) for chunk in chunks), encoding="ascii")
            self.assertEqual(len(analyze.raw_cohorts(p)), 1)
            bad = (json.dumps(c["begin"]) + "\nBROKEN\n").encode()
            p.write_text(json.dumps({"direction": "rx", "hex": bad.hex()}), encoding="ascii")
            with self.assertRaises(ValueError):
                analyze.raw_cohorts(p)
            begin = (json.dumps(c["begin"]) + "\n").encode()
            p.write_text("\n".join(json.dumps(r) for r in [
                {"direction": "rx", "hex": begin.hex()}, {"direction": "tx", "hex": "7374617475730a"}]), encoding="ascii")
            with self.assertRaises(ValueError):
                analyze.raw_cohorts(p)

if __name__ == "__main__":
    unittest.main(verbosity=2)
