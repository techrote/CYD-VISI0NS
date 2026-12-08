"""Synthetic-only fixed-N1 guards; no serial link is constructed."""
from __future__ import annotations

import importlib.util
import json
from pathlib import Path
import tempfile
import unittest

HERE = Path(__file__).resolve().parent
SPEC = importlib.util.spec_from_file_location("radiance_fixed_n1_capture", HERE / "capture.py")
assert SPEC is not None and SPEC.loader is not None
rig = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(rig)


def bench_events(request_id: int) -> list[dict]:
    return ([dict(type="bench_begin", request_id=request_id)] +
            [dict(type="sample", request_id=request_id, i=index) for index in range(rig.SAMPLES)] +
            [dict(type="bench_end", request_id=request_id)] +
            [dict(type=kind, request_id=request_id) for kind in rig.STATUS_ORDER])


def raw_fixture(tx_in_window: bool = False) -> list[dict]:
    request_id = 95000
    rows = [dict(t_ns=50, direction="tx", hex=f"@{request_id} bench 96\n".encode().hex())]
    timestamp = 110
    for event in bench_events(request_id):
        rows.append(dict(t_ns=timestamp, direction="rx",
                         hex=(json.dumps(event, separators=(",", ":")) + "\n").encode().hex()))
        if tx_in_window and event["type"] == "sample" and event["i"] == 4:
            timestamp += 1
            rows.append(dict(t_ns=timestamp, direction="tx", hex=b"@95001 status\n".hex()))
        timestamp += 1
    return rows


def window_fixture() -> dict:
    return dict(request_id=95000, state="CLOSED", tx_blocked=True,
                start_ns=100, end_ns=300, elapsed_ns=200,
                start_event_index=0, end_event_index=2 + rig.SAMPLES + len(rig.STATUS_ORDER),
                start_boundary="after bench command flush",
                end_boundary="after bench_end and complete post-end status quartet")


class FixedN1CaptureGuards(unittest.TestCase):
    def test_offline_plan_needs_no_receipt_or_serial_transport(self):
        old_receipt, old_link = rig.load_install_receipt, rig.load_generic_link_class
        try:
            rig.load_install_receipt = lambda *_args, **_kwargs: self.fail("offline plan must not load an install receipt")
            rig.load_generic_link_class = lambda: self.fail("offline plan must not import the COM transport")
            plan = rig.plan_document()
        finally:
            rig.load_install_receipt, rig.load_generic_link_class = old_receipt, old_link
        self.assertEqual([row["profile"] for row in plan["profiles"]], ["baseline", "combined"])
        for profile in plan["profiles"]:
            modes = {row["mode"]: row for row in profile["modes"]}
            self.assertEqual(modes["stellar-once"]["cases"][0]["name"], "radiance-nebula p2")
            self.assertEqual(len(modes["stellar-repeat"]["cases"]), 3)
            self.assertEqual(len(modes["matrix"]["cases"]), 9)
        self.assertTrue(any("paused" in item for item in plan["bench_begin_excludes"]))
        self.assertNotIn("model default", plan["global_commands"])

    def test_raw_audit_persists_and_replays_every_no_tx_boundary(self):
        with tempfile.TemporaryDirectory() as directory:
            raw_path = Path(directory) / "uart.jsonl"
            rows = raw_fixture()
            raw_path.write_text("".join(json.dumps(row, separators=(",", ":")) + "\n" for row in rows),
                                encoding="ascii")
            windows = [window_fixture()]
            audit = rig.audit_raw_uart(raw_path, [{"request_id": 95000, "command": "bench 96"}], windows)
        self.assertEqual(audit["timed_windows"], 1)
        self.assertEqual(audit["samples"], rig.SAMPLES)
        self.assertEqual(windows[0]["first_rx_ns"], 110)
        self.assertEqual(windows[0]["last_rx_ns"], 211)

    def test_raw_audit_rejects_tx_during_window_and_missing_bounds(self):
        expected = [{"request_id": 95000, "command": "bench 96"}]
        with tempfile.TemporaryDirectory() as directory:
            raw_path = Path(directory) / "uart.jsonl"
            rows = raw_fixture(tx_in_window=True)
            raw_path.write_text("".join(json.dumps(row, separators=(",", ":")) + "\n" for row in rows),
                                encoding="ascii")
            with self.assertRaisesRegex(ValueError, "host TX occurred"):
                rig.audit_raw_uart(raw_path, expected, [window_fixture()])
            rows = raw_fixture()
            raw_path.write_text("".join(json.dumps(row, separators=(",", ":")) + "\n" for row in rows),
                                encoding="ascii")
            with self.assertRaisesRegex(ValueError, "timed-window count"):
                rig.audit_raw_uart(raw_path, expected, [])

    def test_real_a1_initial_status_matches_receipt_slot_and_allows_amber_arena(self):
        package = rig.load_package("baseline")
        receipt = rig.load_json(rig.A1_INSTALL_RECEIPT_FIXTURE)
        installation = rig.load_install_receipt(rig.A1_INSTALL_RECEIPT_FIXTURE, package)
        snapshot = receipt.get("last_valid_snapshot")
        if snapshot is None:
            accepted = [case for case in receipt.get("cases", [])
                        if case.get("self_test_event", {}).get("pass") is True and case.get("snapshot_after")]
            snapshot = accepted[-1]["snapshot_after"]
        self.assertEqual(snapshot["status"]["arena_used"], 101376,
                         "initial Amber worker status must not be constrained to Radiance arena use")
        rig.validate_live_install_slot(snapshot, installation, package)
        other_slot = rig.APP0 if installation["installation_snapshot"]["running_offset"] == rig.APP1 else rig.APP1
        for mutation in (
            lambda row: row["ota_status"].update(running_offset=other_slot, selected_offset=other_slot),
            lambda row: row["ota_status"].update(selected_offset=other_slot),
        ):
            bad = {key: dict(value) for key, value in snapshot.items()}
            mutation(bad)
            with self.assertRaises(ValueError):
                rig.validate_live_install_slot(bad, installation, package)

    def test_closed_failed_setup_replays_real_global_status_quartets(self):
        result = rig.load_json(rig.FAILED_SETUP_RESULTS_FIXTURE)
        uart_path = rig.FAILED_SETUP_UART_FIXTURE
        package = rig.load_package("baseline")
        self.assertEqual(result["outcome"], "FAILED_NO_RETRY")
        self.assertIn("global capture profile", result["error"])
        self.assertEqual(result["cohorts"], [])
        transactions = result["transactions"]
        self.assertEqual(len(transactions), 1 + len(rig.GLOBAL_COMMANDS))
        self.assertEqual(result["initial_status"], transactions[0]["bundle"])
        expected_state = {}
        self.assertEqual(transactions[0]["command"], "status")
        rig.validate_bundle(transactions[0]["bundle"], package, expected=expected_state,
                            request_id=transactions[0]["request_id"], strict_profile=False)
        self.assertEqual(transactions[0]["bundle"]["status"]["scene"], "amber003-worker")
        self.assertEqual(transactions[0]["bundle"]["status"]["arena_used"], 101376)
        for row, (command, changes) in zip(transactions[1:], rig.GLOBAL_COMMANDS, strict=True):
            self.assertEqual(row["command"], command)
            self.assertNotEqual(command, "model default")
            expected_state.update(changes)
            rig.validate_bundle(row["bundle"], package, expected=expected_state,
                                request_id=row["request_id"])
            self.assertEqual(row["bundle"]["status"]["scene"], "amber003-worker")
            self.assertEqual(row["bundle"]["status"]["arena_used"], 101376)
        global_expected = {key: value for key, value in rig.COMMON_STATUS.items() if key != "model"}
        self.assertEqual(expected_state, global_expected)
        self.assertNotIn("model default", [row["command"] for row in transactions])
        self.assertEqual(rig.sha256(uart_path), result["raw_uart_sha256"])
        raw_audit = rig.audit_raw_uart(
            uart_path,
            [{"request_id": row["request_id"], "command": row["command"]} for row in transactions],
            [],
        )
        self.assertEqual(raw_audit["correlated_status_quartets"], len(transactions))
        self.assertEqual(raw_audit["samples"], 0)

    def test_timed_window_saves_start_and_closed_bounds(self):
        request_id = 95000
        events = bench_events(request_id)

        class FakeLink:
            records: list[dict] = []
            buffer = bytearray()

            def begin_timed(self, rid: int) -> None:
                self.asserted_request_id = rid
                self.timed_started_ns = 123
                self.timed_start_event_index = len(self.records)

            def wait(self, predicate, _timeout: float, _label: str):
                self.records.extend(events)
                return predicate(self.records)

            def finish_timed(self) -> None:
                self.timed_finished_ns = 456
                self.timed_end_event_index = len(self.records)

        link = FakeLink()
        window = dict(request_id=request_id, state="PLANNED", tx_blocked=False)
        persisted = []
        result = rig.timed_window(link, request_id, window, lambda: persisted.append(dict(window)))
        self.assertEqual(len(result), 5)
        self.assertEqual([item["state"] for item in persisted], ["ACTIVE", "CLOSED"])
        self.assertEqual((window["start_ns"], window["end_ns"], window["elapsed_ns"]), (123, 456, 333))
        self.assertEqual(window["end_event_index"] - window["start_event_index"], 102)


if __name__ == "__main__":
    unittest.main(verbosity=2)
