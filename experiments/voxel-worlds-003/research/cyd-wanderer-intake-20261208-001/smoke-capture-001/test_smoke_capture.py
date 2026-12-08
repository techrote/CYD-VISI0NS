"""Synthetic rejection checks; these tests never construct a serial link."""
import copy
import json
from pathlib import Path
import tempfile
import unittest

import smoke_capture as rig


class SmokeCaptureTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.fixture = rig.load_json(rig.FIXTURE)
        cls.bundle = cls.fixture["bundle"]

    def test_real_new_board_startup_bundle_passes(self):
        rig.validate_bundle(self.bundle, request_id=0, strict_runtime_profile=False)
        self.assertEqual(self.bundle["status"]["mac"], rig.MAC)
        self.assertEqual(self.bundle["ota_status"]["running_offset"], rig.APP1)
        self.assertEqual(self.bundle["resource_status"]["strip_heap_bytes"], [10240, 10240])

    def test_rejects_wrong_mac(self):
        bundle = copy.deepcopy(self.bundle)
        bundle["status"]["mac"] = "b8:bb:11:82:b2:24"
        with self.assertRaisesRegex(ValueError, "live MAC"):
            rig.validate_bundle(bundle, request_id=0, strict_runtime_profile=False)

    def test_rejects_wrong_full_source_tree(self):
        bundle = copy.deepcopy(self.bundle)
        bundle["ota_status"]["source_tree_sha256"] = "0" * 64
        with self.assertRaisesRegex(ValueError, "OTA source tree"):
            rig.validate_bundle(bundle, request_id=0, strict_runtime_profile=False)

    def test_rejects_wrong_slot_or_nonvalid_state(self):
        bundle = copy.deepcopy(self.bundle)
        bundle["ota_status"]["running_offset"] = rig.APP0
        with self.assertRaisesRegex(ValueError, "running App1"):
            rig.validate_bundle(bundle, request_id=0, strict_runtime_profile=False)
        bundle = copy.deepcopy(self.bundle)
        bundle["ota_status"]["image_state"] = 1
        with self.assertRaisesRegex(ValueError, "running image state"):
            rig.validate_bundle(bundle, request_id=0, strict_runtime_profile=False)

    def test_rejects_stale_or_mixed_request_id(self):
        bundle = copy.deepcopy(self.bundle)
        bundle["resource_status"]["request_id"] = 9
        with self.assertRaisesRegex(ValueError, "status-burst correlation"):
            rig.validate_bundle(bundle, request_id=0, strict_runtime_profile=False)

    def test_pose_is_orderbound_and_rejects_schema_drift(self):
        bundle = copy.deepcopy(self.bundle)
        bundle["wander_pose"]["request_id"] = 0
        with self.assertRaisesRegex(ValueError, "wander_pose schema changed"):
            rig.validate_bundle(bundle, request_id=0, strict_runtime_profile=False)

    def test_rejects_strip_heap_shape_drift(self):
        bundle = copy.deepcopy(self.bundle)
        bundle["resource_status"]["strip_heap_bytes"] = 10240
        with self.assertRaisesRegex(ValueError, "actual two-strip list"):
            rig.validate_bundle(bundle, request_id=0, strict_runtime_profile=False)

    def test_raw_tx_audit_matches_pinned_generic_link_direction_schema(self):
        records = [
            {"direction": "tx", "t_ns": 10, "hex": b"fx 55\n".hex()},
            {"direction": "tx", "t_ns": 20, "hex": b"steer left\n".hex()},
            {"direction": "tx", "t_ns": 30, "hex": b"steer right\n".hex()},
            {"direction": "tx", "t_ns": 40, "hex": b"steer reverse\n".hex()},
            {"direction": "tx", "t_ns": 50, "hex": b"@94001 status\n".hex()},
        ]
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "uart.jsonl"
            path.write_text("".join(json.dumps(row) + "\n" for row in records), encoding="ascii")
            audit = rig.audit_tx_windows(path, [], [
                {"request_id": None, "command": "fx 55"},
                {"request_id": None, "command": "steer left"},
                {"request_id": None, "command": "steer right"},
                {"request_id": None, "command": "steer reverse"},
                {"request_id": 94001, "command": "status"},
            ])
            self.assertEqual(audit["host_tx_count"], 5)
            with self.assertRaisesRegex(ValueError, "host TX during a quiet window"):
                rig.audit_tx_windows(path, [{"start_ns": 19, "end_ns": 21}], [
                    {"request_id": None, "command": "fx 55"},
                    {"request_id": None, "command": "steer left"},
                    {"request_id": None, "command": "steer right"},
                    {"request_id": None, "command": "steer reverse"},
                    {"request_id": 94001, "command": "status"},
                ])

    def test_rejects_tagged_custom_fx_wire(self):
        records = [{"direction": "tx", "t_ns": 10, "hex": b"@1 fx 55\n".hex()}]
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "uart.jsonl"
            path.write_text(json.dumps(records[0]) + "\n", encoding="ascii")
            with self.assertRaisesRegex(ValueError, "TX sequence differs"):
                rig.audit_tx_windows(path, [], [{"request_id": None, "command": "fx 55"}])


if __name__ == "__main__":
    unittest.main(verbosity=2)
