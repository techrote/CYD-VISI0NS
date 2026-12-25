"""Synthetic process lifecycle checks for run_frozen_capture.cleanup_child.

These tests use only fake process objects; they create no subprocesses and no
serial/port objects.
"""
import subprocess
import sys
import unittest

from pathlib import Path

EVIDENCE = Path(__file__).resolve().parents[3] / "evidence" / "pr-scenes-028-036-physical001"
sys.path.insert(0, str(EVIDENCE))
import run_frozen_capture as launcher


class FakeProcess:
    pid = 424242

    def __init__(self, mode):
        self.mode = mode
        self.returncode = {"exited": 0}.get(mode)
        self.signals = []
        self.actions = []
        self.wait_calls = 0

    def poll(self):
        return self.returncode

    def send_signal(self, signal):
        self.signals.append(signal)
        if self.mode == "graceful":
            self.returncode = 0
        elif self.mode == "signal-error":
            raise OSError("synthetic signal error")

    def terminate(self):
        self.actions.append("terminate")
        if self.mode == "terminate":
            self.returncode = -15

    def kill(self):
        self.actions.append("kill")
        if self.mode in ("kill", "wait-error"):
            self.returncode = -9

    def wait(self, timeout):
        self.wait_calls += 1
        if self.mode == "unreaped":
            raise subprocess.TimeoutExpired("synthetic-child", timeout)
        if self.mode == "terminate" and self.wait_calls == 1:
            raise subprocess.TimeoutExpired("synthetic-child", timeout)
        if self.mode == "kill" and self.wait_calls <= 2:
            raise subprocess.TimeoutExpired("synthetic-child", timeout)
        if self.mode == "wait-error" and self.wait_calls == 1:
            raise OSError("synthetic wait error")
        if self.mode == "wait-error" and self.wait_calls == 2:
            raise subprocess.TimeoutExpired("synthetic-child", timeout)
        if self.mode == "signal-error":
            self.returncode = 0
        if self.returncode is None:
            return None
        return self.returncode


class CleanupTests(unittest.TestCase):
    def test_already_exited_child_is_reaped(self):
        result = launcher.cleanup_child(FakeProcess("exited"))
        self.assertFalse(result["still_running"])
        self.assertEqual(result["exit_code"], 0)
        self.assertEqual(result["actions"], [])

    def test_graceful_interrupt_path(self):
        process = FakeProcess("graceful")
        result = launcher.cleanup_child(process)
        self.assertFalse(result["still_running"])
        self.assertEqual(result["exit_code"], 0)
        self.assertEqual([item["action"] for item in result["actions"]], ["interrupt"])

    def test_terminate_fallback_path(self):
        process = FakeProcess("terminate")
        result = launcher.cleanup_child(process)
        self.assertFalse(result["still_running"])
        self.assertEqual(result["exit_code"], -15)
        self.assertEqual([item["action"] for item in result["actions"]], ["interrupt", "terminate"])

    def test_kill_fallback_path(self):
        process = FakeProcess("kill")
        result = launcher.cleanup_child(process)
        self.assertFalse(result["still_running"])
        self.assertEqual(result["exit_code"], -9)
        self.assertEqual([item["action"] for item in result["actions"]], ["interrupt", "terminate", "kill"])

    def test_unreaped_child_is_reported(self):
        process = FakeProcess("unreaped")
        result = launcher.cleanup_child(process)
        self.assertTrue(result["still_running"])
        self.assertIsNone(result["exit_code"])
        self.assertEqual([item["action"] for item in result["actions"]], ["interrupt", "terminate", "kill"])

    def test_signal_error_is_recorded_then_waited(self):
        process = FakeProcess("signal-error")
        result = launcher.cleanup_child(process)
        self.assertFalse(result["still_running"])
        self.assertEqual(result["exit_code"], 0)
        self.assertIn("signal_error", result["actions"][0])

    def test_wait_error_is_recorded_then_falls_through(self):
        process = FakeProcess("wait-error")
        result = launcher.cleanup_child(process)
        self.assertFalse(result["still_running"])
        self.assertEqual(result["exit_code"], -9)
        self.assertIn("wait_error", result["actions"][0])
        self.assertEqual([item["action"] for item in result["actions"]], ["interrupt", "terminate", "kill"])


if __name__ == "__main__":
    unittest.main(verbosity=2)
