"""Offline regressions for physical evidence collection; opens no serial port."""
import json
import unittest
from types import SimpleNamespace

from protocol import ACK, Frame, Kind, encode
from qualify import JsonLines, check_dual_slot_snapshot, assert_selection_unchanged


class QualificationEvidenceTests(unittest.TestCase):
    def test_coalesced_and_fragmented_binary_reply_preserves_following_json(self):
        event = {"type": "ota_session", "state": "error", "boot_selection_changed": False}
        raw = (b"boot noise\n" + encode(Frame(Kind.NAK, 1, 42, ACK.pack(1, 14))) +
               json.dumps(event).encode() + b"\n")
        for size in (1, 7, 128, len(raw)):
            reader = JsonLines()
            for start in range(0, len(raw), size):
                reader.feed_mixed(raw[start:start + size])
            self.assertEqual([r for r in reader.records if r.get("type") == "ota_session"], [event])

    def test_captured_reboot_event_replayed_exactly_once(self):
        port = SimpleNamespace(rx_capture=bytearray(
            encode(Frame(Kind.ACK, 9, 42, ACK.pack(9, 2))) +
            b'{"type":"ota_self_test","pass":true}\n'))
        reader = JsonLines()
        reader.feed_captured(port)
        reader.feed_captured(port)
        self.assertEqual(reader.records, [{"type": "ota_self_test", "pass": True}])
        port.rx_capture.extend(b'{"type":"ota_status","image_state":2}\n')
        reader.feed_captured(port)
        self.assertEqual(len(reader.records), 2)

    def test_bootstrap_state_is_not_accepted_as_post_commit_validation(self):
        snapshot = {"status": {"ready": True, "mac": "b8:bb:11:82:b2:24",
                               "board": "ESP32-2432S028R-ILI9341"},
                    "ota_status": {"state_result": 0, "running_offset": 0x10000,
                                   "selected_offset": 0x10000, "inactive_offset": 0x190000,
                                   "slot_bytes": 0x180000, "image_state": -1}}
        mac = snapshot["status"]["mac"]
        check_dual_slot_snapshot(snapshot, mac, allow_bootstrap_state=True)
        assert_selection_unchanged(snapshot, snapshot, mac)
        with self.assertRaises(RuntimeError):
            check_dual_slot_snapshot(snapshot, mac)
        changed = json.loads(json.dumps(snapshot))
        changed["ota_status"]["selected_offset"] = 0x190000
        with self.assertRaises(RuntimeError):
            assert_selection_unchanged(snapshot, changed, mac)


if __name__ == "__main__":
    unittest.main()
