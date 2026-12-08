#!/usr/bin/env python3
"""Offline regressions for WANDER startup bytes/text, evidence, and exit gate."""

from __future__ import annotations

import copy
import hashlib
import importlib.util
import json
from pathlib import Path
import sys
import unittest


HERE = Path(__file__).resolve().parent
MISSION = HERE.parent
HELPER_PATH = HERE / "wander_functional_smoke.py"
SPEC = importlib.util.spec_from_file_location("wander_functional_smoke_003", HELPER_PATH)
if SPEC is None or SPEC.loader is None:
    raise RuntimeError("cannot load the revision-003 helper")
HELPER = importlib.util.module_from_spec(SPEC)
sys.modules[SPEC.name] = HELPER
SPEC.loader.exec_module(HELPER)


RAW_HASHES = {
    "trial-b-001": "c3d26656990d32287597aaf33ea547d7652e5574a5f4eeaaf282fc33de8e5232",
    "trial-rts-001": "6133cb6f86ef82bda296c0cf2977356fd66a7f7fbf1f6d97cd015bf472c0a0df",
}
RUN002_RAW_SHA256 = "2a87497317176fa234fd8f149f99e7fb388a32dcf8706bece681abc930848c33"
RUN002_SESSION_SHA256 = "5fd880d0298fbab24e3850ab86d3d5f26d78cb34b29ceffef4e157fab876266e"


class ReplayRawPort:
    """Minimal readline source for replaying raw UART bytes through TeeAuditPort."""

    def __init__(self, lines: list[bytes]):
        self.lines = list(lines)

    def readline(self) -> bytes:
        return self.lines.pop(0) if self.lines else b""

    def write(self, data: bytes) -> int:
        if not isinstance(data, bytes):
            raise TypeError("replay writer expects bytes")
        return len(data)


class TextReadPort:
    def readline(self):
        return "not bytes"


def captured_startup_lines(trial_id: str) -> list[bytes]:
    raw_path = MISSION / trial_id / "uart.jsonl"
    raw_bytes = raw_path.read_bytes()
    if hashlib.sha256(raw_bytes).hexdigest() != RAW_HASHES[trial_id]:
        raise AssertionError(f"closed {trial_id} raw UART hash changed")

    rx_lines = []
    for line_number, source_line in enumerate(raw_bytes.splitlines(), 1):
        row = json.loads(source_line, object_pairs_hook=HELPER.reject_duplicate_pairs)
        if row.get("direction") == "rx":
            rx_lines.append(bytes.fromhex(row["hex"]))

    save0_at = next((i for i, line in enumerate(rx_lines) if b"save0 NOT_FOUND" in line), None)
    ready_at = next((i for i, line in enumerate(rx_lines) if b'"event":"LAB_READY"' in line), None)
    if save0_at is None or ready_at is None or save0_at >= ready_at:
        raise AssertionError(f"{trial_id} raw boot diagnostics/LAB_READY order missing")
    return rx_lines[save0_at : ready_at + 1]


def captured_run002_startup_lines() -> list[bytes]:
    physical_run = MISSION / "functional-smoke-002" / "physical-run-002"
    raw_path = physical_run / "uart.jsonl"
    raw_bytes = raw_path.read_bytes()
    if hashlib.sha256(raw_bytes).hexdigest() != RUN002_RAW_SHA256:
        raise AssertionError("closed functional-smoke-002 raw UART hash changed")

    rx_lines = []
    for line_number, source_line in enumerate(raw_bytes.splitlines(), 1):
        row = json.loads(source_line, object_pairs_hook=HELPER.reject_duplicate_pairs)
        if row.get("direction") == "rx":
            if not isinstance(row.get("hex"), str):
                raise AssertionError(f"functional-smoke-002 raw row {line_number}: RX hex is not text")
            rx_lines.append(bytes.fromhex(row["hex"]))

    save0_at = next((i for i, line in enumerate(rx_lines) if b"save0 NOT_FOUND" in line), None)
    save1_at = next((i for i, line in enumerate(rx_lines) if b"save1 NOT_FOUND" in line), None)
    ready_at = next((i for i, line in enumerate(rx_lines)
                     if b'"event":"LAB_READY"' in line), None)
    if save0_at is None or save1_at is None or ready_at is None:
        raise AssertionError("functional-smoke-002 raw UART is missing startup diagnostics or LAB_READY")
    if not (save0_at < save1_at < ready_at):
        raise AssertionError("functional-smoke-002 raw startup diagnostic order changed")
    return rx_lines[save0_at : ready_at + 1]


def passing_terminal_record() -> dict:
    return {
        "outcome": "FUNCTIONAL_SMOKE_PASS_RETURNED_TO_A6",
        "rollback_requested": True,
        "rollback_pass": True,
        "rollback_status": {"status": {"source": "244194ff7912"}, "ota_status": {"image_state": 2}},
        "actual_serial_settings": {"dtr": False, "rts": False},
        "uart_audit": {
            "game_command_plan_exact_match": True,
            "tx_during_persisted_no_tx_windows": 0,
            "raw_uart_sha256": "a" * 64,
        },
        "host_freeze_after_close": [],
        "postrun_source_package_validation": "PASS_UNCHANGED",
    }


class SaveDiagnosticsTests(unittest.TestCase):
    def test_uart_wrapper_and_gate_reject_wrong_text_bytes(self):
        with self.assertRaisesRegex(HELPER.SmokeError, "readline returned text"):
            HELPER.TeeAuditPort(TextReadPort()).readline()
        with self.assertRaisesRegex(HELPER.SmokeError, "UART write received text"):
            HELPER.TeeAuditPort(ReplayRawPort([])).write("c")
        with self.assertRaisesRegex(HELPER.SmokeError, "expects raw UART bytes"):
            HELPER.save_not_found_gate(["save0 NOT_FOUND"])

    def test_real_closed_boot_diagnostics_precede_lab_ready(self):
        for trial_id in RAW_HASHES:
            with self.subTest(trial=trial_id):
                lines = captured_startup_lines(trial_id)
                before_ready = HELPER.save_not_found_gate(lines)
                decoded = before_ready
                save0_at = next(i for i, line in enumerate(decoded) if "save0 NOT_FOUND" in line)
                save1_at = next(i for i, line in enumerate(decoded) if "save1 NOT_FOUND" in line)
                self.assertLess(save0_at, save1_at)
                self.assertIn("[Preferences.cpp:", decoded[save0_at])
                self.assertIn("[Preferences.cpp:", decoded[save1_at])

    def test_actual_run002_tee_readline_to_startup_gate_receipt(self):
        raw_startup = captured_run002_startup_lines()
        replay = HELPER.TeeAuditPort(ReplayRawPort(raw_startup))
        captured = []
        while True:
            line = replay.readline()
            if not line:
                break
            captured.append(line)
        self.assertEqual(replay.lines, captured)

        # This is the same bytes -> TeeAuditPort.lines -> startup-save receipt
        # path used after wait_lab_ready() in capture(). It catches a second
        # decode attempt on the list[str] returned by save_not_found_gate().
        receipt = HELPER.startup_save_gate_record(captured)
        self.assertEqual(receipt["both_absent_before_lab_ready"], True)
        self.assertEqual(receipt["save_event_before_lab_ready"], False)
        self.assertEqual(len(receipt["diagnostics"]), 2)
        self.assertTrue(all(type(line) is str for line in receipt["diagnostics"]))
        self.assertTrue(all("[Preferences.cpp:" in line for line in receipt["diagnostics"]))
        json.dumps(receipt, allow_nan=False)

    def test_actual_run002_failed_before_game_keys_and_returned_to_a6(self):
        session_path = MISSION / "functional-smoke-002" / "physical-run-002" / "session.json"
        raw = session_path.read_bytes()
        self.assertEqual(hashlib.sha256(raw).hexdigest(), RUN002_SESSION_SHA256)
        session = json.loads(raw, object_pairs_hook=HELPER.reject_duplicate_pairs)
        self.assertEqual(session["outcome"], "FAILED_OR_ABORTED")
        self.assertEqual(session["error"], "AttributeError: 'str' object has no attribute 'decode'")
        self.assertEqual(session["game_commands"], [])
        self.assertTrue(session["rollback_pass"])
        self.assertEqual(session["rollback_status"]["ota_status"]["running_offset"], 0x10000)
        self.assertEqual(session["rollback_status"]["ota_status"]["selected_offset"], 0x10000)
        self.assertEqual(session["rollback_status"]["ota_status"]["image_state"], 2)

    def test_missing_or_reordered_absence_diagnostic_fails_closed(self):
        lab_ready = b'{"type":"labbridge","event":"LAB_READY"}'
        with self.assertRaises(HELPER.SmokeError):
            HELPER.save_not_found_gate([b"save0 NOT_FOUND\r\n", lab_ready])
        with self.assertRaises(HELPER.SmokeError):
            HELPER.save_not_found_gate([b"save1 NOT_FOUND\r\n", b"save0 NOT_FOUND\r\n", lab_ready])

    def test_prior_save_event_still_fails_closed(self):
        with self.assertRaises(HELPER.SmokeError):
            HELPER.save_not_found_gate([
                b"save0 NOT_FOUND\r\n",
                b"save1 NOT_FOUND\r\n",
                b'{"type":"save","ok":true}\r\n',
                b'{"type":"labbridge","event":"LAB_READY"}',
            ])


class TerminalExitTests(unittest.TestCase):
    def test_complete_pass_and_b_rollback_exit_zero(self):
        self.assertEqual(HELPER.capture_exit_code(passing_terminal_record()), 0)

    def test_failed_final_audit_cannot_exit_zero(self):
        result = passing_terminal_record()
        result["outcome"] = "FAILED_UART_AUDIT"
        result["uart_audit_error"] = "raw UART TX audit mismatch"
        result.pop("uart_audit")
        self.assertIn("raw UART audit result is missing", HELPER.terminal_failure_reasons(result))
        self.assertEqual(HELPER.capture_exit_code(result), 1)

    def test_audit_close_freeze_package_or_rollback_failure_cannot_exit_zero(self):
        mutations = {
            "audit-mismatch": lambda x: x["uart_audit"].update(game_command_plan_exact_match=False),
            "close-error": lambda x: x.update(close_error="close failed"),
            "host-freeze-drift": lambda x: x.update(host_freeze_after_close=[{"path": "changed"}]),
            "postrun-package": lambda x: x.update(postrun_source_package_validation="FAIL"),
            "line-state": lambda x: x.update(actual_serial_settings={"dtr": False, "rts": True}),
            "rollback-missing": lambda x: x.update(rollback_pass=False),
        }
        for name, mutate in mutations.items():
            with self.subTest(case=name):
                result = passing_terminal_record()
                mutate(result)
                self.assertEqual(HELPER.capture_exit_code(result), 1)


if __name__ == "__main__":
    unittest.main(verbosity=2)
