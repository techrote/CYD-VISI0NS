import copy
from contextlib import redirect_stderr
import importlib.util
import io
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest


SCRIPT = Path(__file__).resolve().parents[1] / "radiance_pair.py"
SPEC = importlib.util.spec_from_file_location("radiance_pair", SCRIPT)
rp = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(rp)


def snapshot(source, tree, offset, **status_changes):
    status = {
        "ready": True,
        "mac": rp.MAC,
        "board": rp.BOARD_STATUS,
        "build_identity": f"VISIONS_BUILD:{source[:12]}:clean:{tree}",
        "source_dirty": False,
        "touch_ready": True,
        **rp.PROFILE,
    }
    status.update(status_changes.get("status", {}))
    ota = {
        "state_result": 0,
        "slot_bytes": rp.SLOT_BYTES,
        "running_offset": offset,
        "selected_offset": offset,
        "inactive_offset": rp.APP1 if offset == rp.APP0 else rp.APP0,
        "source_commit": source,
        "source_tree_sha256": tree,
        "image_state": rp.IMAGE_VALID,
        "qualification_reject": False,
        **status_changes.get("ota", {}),
    }
    return {"status": status, "ota_status": ota}


class RadiancePairTests(unittest.TestCase):
    def test_real_packages_and_initial_a6_receipt_admit_offline(self):
        plan = rp.build_plan()
        self.assertEqual(plan["packages"]["baseline"]["image_sha256"], rp.PACKAGES["baseline"]["image_sha256"])
        self.assertEqual(plan["packages"]["combined"]["image_sha256"], rp.PACKAGES["combined"]["image_sha256"])
        self.assertEqual(Path(plan["packages"]["baseline"]["package"]), rp.package_path("baseline"))
        self.assertEqual(Path(plan["packages"]["combined"]["package"]), rp.package_path("combined"))
        self.assertEqual(plan["packages"]["source244"]["running_offset"], rp.APP0)
        self.assertEqual(plan["packages"]["source244"]["qualified_return_receipt_sha256"], rp.A6_RECEIPT_SHA256)

    def test_variant_manifest_and_image_pins_reject_changed_hash(self):
        _, info = rp.load_package("baseline")
        rp.check_package_pin(info, "baseline")
        altered = copy.deepcopy(info)
        altered["image_sha256"] = "0" * 64
        with self.assertRaisesRegex(ValueError, "image SHA-256"):
            rp.check_package_pin(altered, "baseline")

    def test_variant_manifest_rejects_wrong_environment_or_mac(self):
        _, info = rp.load_package("combined")
        altered = copy.deepcopy(info)
        altered["manifest"]["build"]["environment"] = "wrong-env"
        with self.assertRaisesRegex(ValueError, "build environment"):
            rp.check_package_pin(altered, "combined")
        altered = copy.deepcopy(info)
        altered["manifest"]["target_mac"] = "00:11:22:33:44:55"
        with self.assertRaisesRegex(ValueError, "another MAC"):
            rp.check_package_pin(altered, "combined")

    def test_confirmation_token_is_variant_and_stage_bound(self):
        self.assertEqual(rp.expected_token("baseline-a1"), "baseline-a1:b4a64a7afda8:0a872f7e")
        self.assertNotEqual(rp.expected_token("combined-b1"), rp.expected_token("baseline-a1"))

    def test_physical_port_is_hard_pinned_to_com28(self):
        rp.validate_physical_port("COM28")
        with self.assertRaisesRegex(ValueError, "pinned to COM28"):
            rp.validate_physical_port("COM29")
        args = SimpleNamespace(stage="baseline-a1", port="COM29", physical=True, commit=True,
                               confirm=rp.expected_token("baseline-a1"), out_dir=Path("unused"), prior=None)
        with self.assertRaisesRegex(ValueError, "pinned to COM28"):
            rp.physical_run(args)
        parser = rp.make_parser()
        with redirect_stderr(io.StringIO()), self.assertRaises(SystemExit):
            parser.parse_args(["run", "--stage", "baseline-a1", "--out-dir", "unused",
                               "--confirm", rp.expected_token("baseline-a1"), "--port", "COM29"])

    def test_hello_gate_checks_target_source_mac_and_capacity(self):
        q, _ = rp.load_package("baseline")
        payload = q.protocol.HELLO.pack(
            bytes.fromhex(rp.MAC.replace(":", "")),
            rp.BOARD_HELLO.encode("ascii"),
            bytes.fromhex(rp.R_COMMIT), rp.SLOT_BYTES, rp.APP1, bytes.fromhex(rp.R_TREE),
        )
        frame = SimpleNamespace(payload=payload)
        rp.validate_hello(frame, q, expected_running_source=rp.R_COMMIT,
                          expected_running_tree=rp.R_TREE, target_offset=rp.APP1)
        with self.assertRaisesRegex(ValueError, "HELLO target"):
            rp.validate_hello(frame, q, expected_running_source=rp.R_COMMIT,
                              expected_running_tree=rp.R_TREE, target_offset=rp.APP0)
        with self.assertRaisesRegex(ValueError, "running source commit"):
            rp.validate_hello(frame, q, expected_running_source=rp.A6_COMMIT,
                              expected_running_tree=rp.R_TREE, target_offset=rp.APP1)

    def test_live_a6_profile_and_slot_admit(self):
        rp.check_live_snapshot(snapshot(rp.A6_COMMIT, rp.A6_TREE, rp.APP0),
                               source=rp.A6_COMMIT, tree=rp.A6_TREE, offset=rp.APP0)

    def test_live_profile_rejects_mac_clock_geometry_and_slot_changes(self):
        bad_values = [
            snapshot(rp.A6_COMMIT, rp.A6_TREE, rp.APP0, status={"mac": "00:00:00:00:00:00"}),
            snapshot(rp.A6_COMMIT, rp.A6_TREE, rp.APP0, status={"cpu_mhz": 160}),
            snapshot(rp.A6_COMMIT, rp.A6_TREE, rp.APP0, status={"psram_bytes": 8 * 1024 * 1024}),
            snapshot(rp.A6_COMMIT, rp.A6_TREE, rp.APP0, ota={"selected_offset": rp.APP1}),
            snapshot(rp.A6_COMMIT, rp.A6_TREE, rp.APP0, ota={"image_state": 1}),
            snapshot(rp.A6_COMMIT, rp.A6_TREE, rp.APP0, ota={"qualification_reject": True}),
        ]
        for bad in bad_values:
            with self.subTest(status=bad):
                with self.assertRaises(ValueError):
                    rp.check_live_snapshot(bad, source=rp.A6_COMMIT, tree=rp.A6_TREE, offset=rp.APP0)

    def test_transition_receipt_requires_exact_stage_variant_hash_and_slot(self):
        identity = rp.PACKAGES["baseline"]
        with tempfile.TemporaryDirectory(dir=rp.RECEIPTS) as temporary:
            path = Path(temporary) / "receipt.json"
            live = snapshot(rp.R_COMMIT, rp.R_TREE, rp.APP1)
            uart_path = Path(temporary) / "install.uart.jsonl"
            uart_path.write_bytes(b"test-only fake log\n")
            data = {
                "schema": 1,
                "outcome": "PASS",
                "stage": "baseline-a1",
                "suite": "radiance-exact-baseline-a1",
                "expected_mac": rp.MAC,
                "package_identity": {"variant": "baseline", "environment": identity["environment"],
                                     "manifest_sha256": identity["manifest_sha256"],
                                     "image_sha256": identity["image_sha256"], "image_bytes": identity["image_bytes"],
                                     "source_commit": identity["source_commit"],
                                     "source_tree_sha256": identity["source_tree_sha256"]},
                "running_offset": rp.APP1,
                "target_offset": rp.APP1,
                "last_valid_snapshot": live,
                "cases": [{"name": "baseline-a1-retained-first-frame", "status": "PASS",
                           "self_test_event": {"pass": True}, "snapshot_after": live,
                           "uart_log": uart_path.name,
                           "uart_log_sha256": rp.sha256_file(uart_path)}],
            }
            path.write_text(json.dumps(data), encoding="utf-8")
            rp.validate_transition_receipt(path, stage="baseline-a1", variant="baseline")
            wrong = copy.deepcopy(data)
            wrong["stage"] = "combined-b1"
            path.write_text(json.dumps(wrong), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "stage"):
                rp.validate_transition_receipt(path, stage="baseline-a1", variant="baseline")
            wrong = copy.deepcopy(data)
            wrong["package_identity"]["image_sha256"] = "0" * 64
            path.write_text(json.dumps(wrong), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "image_sha256"):
                rp.validate_transition_receipt(path, stage="baseline-a1", variant="baseline")

    def test_prior_transition_cannot_skip_required_stage(self):
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "wrong-stage.json"
            path.write_text(json.dumps({"schema": 1, "outcome": "PASS", "stage": "baseline-a1"}), encoding="utf-8")
            with self.assertRaises(ValueError):
                rp.validate_prior("baseline-a2", path)

    def test_plan_has_one_combined_install_and_b2_is_no_flash(self):
        plan = rp.build_plan()
        seq = {item["stage"]: item for item in plan["sequence"]}
        self.assertTrue(seq["combined-b1"]["flash"])
        self.assertFalse(seq["combined-b2"]["flash"])
        self.assertEqual(seq["combined-b2"]["target_offset"], seq["combined-b1"]["target_offset"])

    def test_plan_discloses_runtime_variant_identity_limit_and_hold_state(self):
        plan = rp.build_plan()
        self.assertIn("do not expose the variant's full BIN hash", " ".join(plan["invariants"]))
        self.assertEqual(plan["packages"]["baseline"]["status"], "HOLD_BUILD_EVIDENCE_ONLY")


if __name__ == "__main__":
    unittest.main()
