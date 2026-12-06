"""Offline package/uploader workflow tests; never open a physical serial port."""

from __future__ import annotations

import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import types
import unittest
from unittest.mock import patch

import package_candidate
from protocol import ACK, Decoder, Frame, HELLO, Kind, decode, encode
from test_protocol import MockReceiver
import uploader
from uploader import EXPECTED_BOARD, checked_package, normalize_mac, upload

MISSION_MAC = "b8:bb:11:82:b2:24"
SOURCE = "0123456789abcdef0123456789abcdef01234567"
SOURCE_TREE = "0123456789abcdef" * 4
SESSION = 0x13579BDF


def make_package(root: Path) -> bytes:
    marker = (b"VISIONS_BUILD:" + SOURCE[:12].encode("ascii") + b":clean:" +
              SOURCE_TREE.encode("ascii"))
    image = b"\xe9" + bytes(range(128)) + marker + bytes(range(64))
    firmware = root / "firmware" / "firmware.bin"
    firmware.parent.mkdir(parents=True)
    firmware.write_bytes(image)
    manifest = {
        "schema": 1,
        "package_type": "resident-serial-ota-app-only",
        "source_dirty": False,
        "source_commit": SOURCE,
        "source_tree_sha256": SOURCE_TREE,
        "target_mac": MISSION_MAC,
        "ota_slot_bytes": 0x180000,
        "qualification_fault": False,
        "qualification_fault": False,
        "hardware": {"board": EXPECTED_BOARD, "flash_bytes": 4194304, "requires_psram": False},
        "installation_images": [{"offset": 0x10000, "file": "firmware/firmware.bin"}],
        "files": {"firmware/firmware.bin": {
            "bytes": len(image), "sha256": hashlib.sha256(image).hexdigest()
        }},
    }
    (root / "manifest.json").write_text(json.dumps(manifest), encoding="utf-8")
    return image


class FakeSerial:
    """In-memory serial endpoint backed by the no-flash receiver oracle."""

    def __init__(self, receiver: MockReceiver, baudrate: int = 0,
                 timeout: float = 0, write_timeout: float = 0):
        self.receiver = receiver
        self.port = None
        self.baudrate = baudrate
        self.timeout = timeout
        self.write_timeout = write_timeout
        self.dtr = None
        self.rts = None
        self.opened = False
        self.closed = False
        self.output = bytearray()
        self.image_size = 4096
        self.running_source = bytes.fromhex("abcdef0123456789abcdef0123456789abcdef01")
        self.running_tree = bytes.fromhex(SOURCE_TREE)

    def open(self):
        if self.port != "COM28" or self.baudrate != 115200:
            raise AssertionError("unexpected serial endpoint settings")
        if self.dtr is not False or self.rts is not False:
            raise AssertionError("host would toggle modem lines and possibly reset board")
        self.opened = True

    def close(self):
        self.closed = True

    def reset_input_buffer(self):
        self.output.clear()

    def write(self, data: bytes) -> int:
        if data == b"upload 1\n":
            mac = bytes.fromhex(MISSION_MAC.replace(":", ""))
            board = EXPECTED_BOARD.encode("ascii").ljust(16, b"\0")
            hello = HELLO.pack(mac, board, self.running_source, 0x180000, 0x190000,
                               self.running_tree)
            self.output.extend(encode(Frame(Kind.HELLO, 0, SESSION, hello)))
        else:
            response = self.receiver.receive(data)
            self.output.extend(response)
        return len(data)

    def flush(self):
        pass

    def read(self, size: int) -> bytes:
        amount = min(size, len(self.output))
        result = bytes(self.output[:amount])
        del self.output[:amount]
        return result


class SerialUploaderTests(unittest.TestCase):
    def test_short_ack_does_not_pay_a_serial_read_timeout(self):
        # PySerial read(n) waits until n bytes arrive or its timeout expires.
        # The stop-and-wait receiver emits only this ACK until the next DATA.
        # Model that completion rule without sleeping in the host test.
        wire = encode(Frame(Kind.ACK, 7, SESSION, ACK.pack(7, 0)))
        class ShortReply:
            def __init__(self):
                self.pending = bytearray(wire)
                self.timeout_penalties = 0
            def read(self, size):
                if size > len(self.pending):
                    self.timeout_penalties += 1
                result = bytes(self.pending[:size])
                del self.pending[:size]
                return result
        port = ShortReply()
        result = uploader.read_frame(port, Decoder(), timeout=1)
        self.assertEqual(result.sequence, 7)
        self.assertEqual(port.timeout_penalties, 0)

    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.package = Path(self.temp.name)
        self.image = make_package(self.package)
        self.receiver = MockReceiver(MISSION_MAC, 0x180000, SESSION)
        self.port = FakeSerial(self.receiver, baudrate=115200, timeout=0.2, write_timeout=3)

    def tearDown(self):
        self.temp.cleanup()

    def run_upload(self, commit: bool = False, confirmed: bool = False, allow_dirty: bool = False,
                   allow_qualification_fault: bool = False):
        serial = types.SimpleNamespace(Serial=lambda **_kwargs: self.port)
        with patch.dict(sys.modules, {"serial": serial}), patch("uploader.source_tree_sha256", return_value=SOURCE_TREE):
            upload("COM28", self.package, MISSION_MAC, commit,
                   (lambda *_args: confirmed) if commit else None, allow_dirty,
                   allow_qualification_fault)

    def test_package_checks_image_marker_size_and_digest(self):
        with patch("uploader.source_tree_sha256", return_value=SOURCE_TREE):
            manifest, image, source, tree, dirty = checked_package(self.package)
        self.assertFalse(manifest["source_dirty"])
        self.assertEqual(image, self.image)
        self.assertEqual(source, SOURCE)
        self.assertEqual(tree, SOURCE_TREE)
        self.assertFalse(dirty)

    def test_full_system_hold_bundle_is_rejected(self):
        path = self.package / "manifest.json"
        manifest = json.loads(path.read_text(encoding="utf-8"))
        manifest["package_type"] = "full-system-hold"
        manifest["status"] = "HOLD_BUILD_EVIDENCE_ONLY"
        manifest["installation_images"] = [
            {"offset": 0x1000, "file": "firmware/bootloader.bin"},
            {"offset": 0x8000, "file": "firmware/partitions.bin"},
            {"offset": 0xE000, "file": "firmware/boot_app0.bin"},
            {"offset": 0x10000, "file": "firmware/firmware.bin"},
        ]
        path.write_text(json.dumps(manifest), encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "only an app-only package"):
            checked_package(self.package, allow_dirty=True, current_tree_sha256=SOURCE_TREE)

    def test_app_package_rejects_multiple_installation_images(self):
        path = self.package / "manifest.json"
        manifest = json.loads(path.read_text(encoding="utf-8"))
        manifest["installation_images"].append({"offset": 0x1000, "file": "firmware/bootloader.bin"})
        path.write_text(json.dumps(manifest), encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "exactly one app-only"):
            checked_package(self.package, current_tree_sha256=SOURCE_TREE)

    def test_candidate_004_is_rejected_and_companion_ota_bundle_matches_app(self):
        full_package = uploader.ROOT / "experiments/voxel-worlds-003/serial-ota-prototype/candidate-system-image-004"
        ota_package = full_package / "ota-app-only"
        if not full_package.is_dir() or not ota_package.is_dir():
            self.skipTest("candidate 004 companion packages are produced after the root freezes the build")
        full_manifest = json.loads((full_package / "manifest.json").read_text(encoding="utf-8"))
        with self.assertRaisesRegex(ValueError, "only an app-only package"):
            checked_package(full_package, allow_dirty=True,
                            current_tree_sha256=full_manifest["source_tree_sha256"])
        with patch("uploader.source_tree_sha256", return_value=full_manifest["source_tree_sha256"]):
            ota_manifest, image, source, tree, dirty = checked_package(ota_package, allow_dirty=True)
        self.assertEqual(ota_manifest["package_type"], "resident-serial-ota-app-only")
        self.assertEqual(ota_manifest["installation_images"],
                         [{"offset": 0x10000, "file": "firmware/firmware.bin"}])
        self.assertEqual(len(ota_manifest["files"]), 1)
        self.assertEqual(hashlib.sha256(image).hexdigest(),
                         full_manifest["files"]["firmware/firmware.bin"]["sha256"])
        self.assertEqual(ota_manifest["source_commit"], full_manifest["source_commit"])
        self.assertEqual(tree, full_manifest["source_tree_sha256"])
        self.assertEqual(dirty, full_manifest["source_dirty"])
        self.assertFalse(ota_manifest["qualification_fault"])

    def test_package_rejects_dirty_source_and_hash_mismatch(self):
        path = self.package / "manifest.json"
        manifest = json.loads(path.read_text(encoding="utf-8"))
        manifest["source_dirty"] = True
        path.write_text(json.dumps(manifest), encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "--allow-dirty"):
            with patch("uploader.source_tree_sha256", return_value=SOURCE_TREE):
                checked_package(self.package)
        manifest["source_dirty"] = False
        path.write_text(json.dumps(manifest), encoding="utf-8")
        firmware = self.package / "firmware" / "firmware.bin"
        firmware.write_bytes(firmware.read_bytes() + b"tamper")
        with self.assertRaisesRegex(ValueError, "size disagrees"):
            with patch("uploader.source_tree_sha256", return_value=SOURCE_TREE):
                checked_package(self.package)

    def test_tree_marker_mismatch_is_rejected(self):
        path = self.package / "manifest.json"
        manifest = json.loads(path.read_text(encoding="utf-8"))
        manifest["source_tree_sha256"] = "00" * 32
        path.write_text(json.dumps(manifest), encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "marker disagrees"):
            checked_package(self.package, current_tree_sha256="00" * 32)

    def test_stale_package_tree_is_rejected(self):
        with self.assertRaisesRegex(ValueError, "stale for this checkout"):
            checked_package(self.package, current_tree_sha256="ff" * 32)

    def test_dirty_development_package_requires_opt_in_and_commit(self):
        path = self.package / "manifest.json"
        manifest = json.loads(path.read_text(encoding="utf-8"))
        manifest["source_dirty"] = True
        path.write_text(json.dumps(manifest), encoding="utf-8")
        firmware = self.package / "firmware" / "firmware.bin"
        dirty_image = self.image.replace(b":clean:", b":dirty:")
        firmware.write_bytes(dirty_image)
        manifest["files"]["firmware/firmware.bin"] = {
            "bytes": len(dirty_image), "sha256": hashlib.sha256(dirty_image).hexdigest()
        }
        path.write_text(json.dumps(manifest), encoding="utf-8")
        with patch("uploader.source_tree_sha256", return_value=SOURCE_TREE):
            _, checked_image, _, _, dirty = checked_package(self.package, allow_dirty=True)
        self.assertTrue(dirty)
        self.assertEqual(checked_image, dirty_image)
        with self.assertRaisesRegex(ValueError, "both --allow-dirty and explicit --commit"):
            self.run_upload(allow_dirty=True)
        self.assertFalse(self.port.opened)
        self.run_upload(commit=True, confirmed=True, allow_dirty=True)
        self.assertEqual(self.receiver.state, "restart-ready")
        self.assertTrue(self.receiver.boot_selected)

    def test_rollback_reject_image_needs_explicit_fault_override(self):
        path = self.package / "manifest.json"
        manifest = json.loads(path.read_text(encoding="utf-8"))
        manifest["qualification_fault"] = True
        path.write_text(json.dumps(manifest), encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "--allow-qualification-fault"):
            self.run_upload()
        self.assertFalse(self.port.opened)
        with patch("uploader.source_tree_sha256", return_value=SOURCE_TREE):
            _, image, _, _, _ = checked_package(self.package, allow_qualification_fault=True)
        self.assertEqual(image, self.image)
        self.run_upload(commit=True, confirmed=True, allow_qualification_fault=True)
        self.assertTrue(self.receiver.boot_selected)

    def test_packager_resolves_inherited_optimization_when_platformio_available(self):
        try:
            import platformio.project.config
        except ImportError:
            self.skipTest("PlatformIO is required only for real build metadata resolution")
        baseline = package_candidate.configured_build_metadata("cyd-serial-ota-experimental")
        self.assertEqual(baseline["optimization"], "O2")
        self.assertIn("-DVISIONS_SERIAL_OTA_EXPERIMENT=1", baseline["resolved_build_flags"])
        comparison = package_candidate.configured_build_metadata("cyd-serial-ota-stormglass-lmn")
        self.assertEqual(comparison["optimization"], "O3")
        self.assertIn("-DVISIONS_SERIAL_OTA_EXPERIMENT=1", comparison["resolved_build_flags"])

    @patch.object(package_candidate, "configured_build_metadata", side_effect=lambda env: {
        "environment": env, "optimization": "O2", "dependency_optimization": "O2",
        "resolved_build_flags": ["-O2"], "resolved_build_src_flags": []})
    def test_packager_emits_full_migration_and_ota_only_packages(self, _metadata):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            tree = package_candidate.source_tree_sha256(package_candidate.ROOT)
            dirty = package_candidate.source_tree_dirty(package_candidate.ROOT)
            commit = subprocess.check_output(
                ["git", "-C", str(package_candidate.ROOT), "rev-parse", "HEAD"], text=True
            ).strip().lower()
            state = "dirty" if dirty else "clean"
            build_env = "cyd-serial-ota-experimental"
            build = root / build_env
            build.mkdir()
            marker = f"VISIONS_BUILD:{commit[:12]}:{state}:{tree}".encode("ascii")
            (build / "firmware.bin").write_bytes(b"\xe9" + marker + b"test-app")
            (build / "bootloader.bin").write_bytes(b"bootloader-test")
            (build / "partitions.bin").write_bytes(b"partition-test")
            (build / "boot_app0.bin").write_bytes(b"ota-seed-test")
            output = root / "candidate-system-image-004"
            full_manifest = package_candidate.package(build, output)
            ota_dir = output / "ota-app-only"
            ota_manifest, image, source, source_tree, _dirty = checked_package(
                ota_dir, allow_dirty=dirty, current_tree_sha256=tree
            )
            with self.assertRaisesRegex(ValueError, "only an app-only package"):
                checked_package(output, allow_dirty=dirty, current_tree_sha256=tree)
            self.assertEqual(full_manifest["package_type"], "full-system-hold")
            self.assertEqual(ota_manifest["package_type"], "resident-serial-ota-app-only")
            self.assertEqual(len(ota_manifest["installation_images"]), 1)
            self.assertEqual(ota_manifest["installation_images"][0]["offset"], 0x10000)
            self.assertEqual(ota_manifest["files"], {"firmware/firmware.bin": full_manifest["files"]["firmware/firmware.bin"]})
            self.assertEqual(hashlib.sha256(image).hexdigest(), full_manifest["files"]["firmware/firmware.bin"]["sha256"])
            self.assertEqual(source, commit)
            self.assertEqual(source_tree, tree)
            self.assertEqual(ota_manifest["source_tree_sha256"], full_manifest["source_tree_sha256"])
            self.assertEqual(ota_manifest["build"], full_manifest["build"])

            reject_build = root / "cyd-serial-ota-experimental-reject"
            reject_build.mkdir()
            for name in ("firmware.bin", "bootloader.bin", "partitions.bin", "boot_app0.bin"):
                shutil.copyfile(build / name, reject_build / name)
            reject_output = root / "candidate-system-image-004-reject"
            reject_manifest = package_candidate.package(reject_build, reject_output)
            reject_ota = reject_output / "ota-app-only"
            self.assertTrue(reject_manifest["qualification_fault"])
            self.assertEqual(reject_manifest["build"]["environment"], reject_build.name)
            self.assertEqual(reject_manifest["build"]["optimization"], "O2")
            with self.assertRaisesRegex(ValueError, "--allow-qualification-fault"):
                checked_package(reject_ota, allow_dirty=dirty, current_tree_sha256=tree)
            reject_ota_manifest, reject_image, *_ = checked_package(
                reject_ota, allow_dirty=dirty, current_tree_sha256=tree,
                allow_qualification_fault=True)
            self.assertTrue(reject_ota_manifest["qualification_fault"])
            self.assertEqual(hashlib.sha256(reject_image).hexdigest(),
                             reject_manifest["files"]["firmware/firmware.bin"]["sha256"])

    def test_mac_normalization_is_strict(self):
        self.assertEqual(normalize_mac("B8-BB-11-82-B2-24"), MISSION_MAC)
        with self.assertRaises(ValueError):
            normalize_mac("b8:bb:11:82:b2:zz")

    def test_target_mac_mismatch_is_rejected_before_serial_open(self):
        serial = types.SimpleNamespace(Serial=lambda **_kwargs: self.port)
        with patch.dict(sys.modules, {"serial": serial}), patch("uploader.source_tree_sha256", return_value=SOURCE_TREE):
            with self.assertRaisesRegex(ValueError, "pinned to a different mission MAC"):
                upload("COM28", self.package, "aa:bb:cc:00:11:22")
        self.assertFalse(self.port.opened)

    def test_default_stage_only_does_not_select_boot_slot(self):
        self.run_upload()
        self.assertTrue(self.port.opened)
        self.assertTrue(self.port.closed)
        self.assertEqual(self.receiver.state, "aborted")
        self.assertFalse(self.receiver.boot_selected)

    def test_commit_decline_aborts_staged_image(self):
        self.run_upload(commit=True, confirmed=False)
        self.assertEqual(self.receiver.state, "aborted")
        self.assertFalse(self.receiver.boot_selected)

    def test_commit_requires_positive_confirmation_after_verified_end(self):
        self.run_upload(commit=True, confirmed=True)
        self.assertEqual(self.receiver.state, "restart-ready")
        self.assertTrue(self.receiver.boot_selected)


if __name__ == "__main__":
    unittest.main()
