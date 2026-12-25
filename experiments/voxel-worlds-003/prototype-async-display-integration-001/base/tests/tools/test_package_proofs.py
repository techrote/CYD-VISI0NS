"""File-binding rejection tests; the native process is always an explicit fake.

These fixtures qualify Python control/validation logic. Actual Windows GDI
execution is the separate hosted Windows gate.
"""
import contextlib
import copy
import hashlib
import io
import json
import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

TOOLS = Path(__file__).resolve().parents[2] / "tools"
sys.path.insert(0, str(TOOLS))
import package as packaging
from package import FIRMWARE_FILES, load_object, validate_rebuild_proof, validate_window_proof
from qualify_window import qualify

SHA = "123456789abc" + "d" * 28


def record(data):
    return {"sha256": hashlib.sha256(data).hexdigest(), "bytes": len(data)}


def native_receipt(source=SHA[:12]):
    return {"schema": 1, "evidence": "native-Windows-GDI-execution", "source": source,
            "pass": True, "paint_calls": 8, "pixel_probes": 638, "mismatches": 0,
            "channel_tolerance": 8, "interaction_pass": True, "scene": "interference",
            "model_controls_pass": True, "fullscreen_restore_pass": True,
            "frame_hash": "2202cae569fbb95e", "physical_cyd": "NOT-RUN"}


def bmp_fixture():
    pixels = b"\x13\x24\x35\x00"
    return (struct.pack("<2sIHHI", b"BM", 54 + len(pixels), 0, 0, 54)
            + struct.pack("<IiiHHIIiiII", 40, 1, -1, 1, 32, 0, len(pixels), 0, 0, 0, 0) + pixels)


def rebuild_fixture(folder):
    folder.mkdir()
    proof = {"schema": 1, "evidence": "independent-path-firmware-rebuild", "source": SHA,
             "source_date_epoch": 123456789, "physical_qualification": "NOT-RUN", "pass": True, "files": {}}
    for index, name in enumerate(FIRMWARE_FILES):
        data = (name + " deliberate non-flashable fixture " + str(index)).encode()
        (folder / name).write_bytes(data)
        proof["files"][name] = {"reference_sha256": record(data)["sha256"],
                                "rebuild_sha256": record(data)["sha256"], "bytes": len(data), "equal": True}
    return proof


def window_fixture(folder, dirty=False):
    exe, capture = folder / "visions.exe", folder / "window.bmp"
    raw = folder / "window.bmp.raw.json"
    exe.write_bytes(b"Non-executable fixture VISIONS_BUILD:" + SHA[:12].encode() + (b":dirty" if dirty else b":clean"))
    capture.write_bytes(bmp_fixture())
    original = native_receipt()
    raw.write_text(json.dumps(original) + "\n")
    proof = dict(original, source_dirty=dirty, wrapper_status="PASS")
    proof["artifact_binding"] = {
        "schema": 1, "catalog_identity": {"source": SHA[:12], "source_dirty": dirty,
            "build_identity": "VISIONS_BUILD:" + SHA[:12] + (":dirty" if dirty else ":clean")},
        "executable_before": record(exe.read_bytes()), "executable_after": record(exe.read_bytes()),
        "capture": record(capture.read_bytes()), "native_receipt": record(raw.read_bytes()),
        "list_exit_code": 0, "window_exit_code": 0,
    }
    return proof, exe, capture, raw


class RebuildBindingTests(unittest.TestCase):
    def test_all_five_current_files_are_required(self):
        with tempfile.TemporaryDirectory() as directory:
            folder = Path(directory) / "firmware"; proof = rebuild_fixture(folder)
            validate_rebuild_proof(proof, folder, SHA)
            for name in FIRMWARE_FILES:
                with self.subTest(missing=name):
                    changed = copy.deepcopy(proof); del changed["files"][name]
                    with self.assertRaises(ValueError): validate_rebuild_proof(changed, folder, SHA)
            changed = copy.deepcopy(proof); changed["files"]["unexpected.bin"] = changed["files"]["firmware.bin"]
            with self.assertRaises(ValueError): validate_rebuild_proof(changed, folder, SHA)

    def test_changed_file_rejected_even_with_same_length(self):
        with tempfile.TemporaryDirectory() as directory:
            folder = Path(directory) / "firmware"; proof = rebuild_fixture(folder)
            for name in FIRMWARE_FILES:
                with self.subTest(changed=name):
                    path = folder / name; original = path.read_bytes()
                    path.write_bytes(bytes([original[0] ^ 1]) + original[1:])
                    with self.assertRaises(ValueError): validate_rebuild_proof(proof, folder, SHA)
                    path.write_bytes(original)
            (folder / "boot_app0.bin").unlink()
            with self.assertRaises(OSError): validate_rebuild_proof(proof, folder, SHA)

    def test_false_inconsistent_or_malformed_records_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            folder = Path(directory) / "firmware"; proof = rebuild_fixture(folder)
            mutations = [lambda p: p.update(source="e" * 40), lambda p: p.update({"pass": False}),
                         lambda p: p.update({"pass": 1}),
                         lambda p: p.update(schema=True), lambda p: p.update(evidence="other"),
                         lambda p: p.update(physical_qualification="PASS")]
            # The misspelled key must not substitute for the mandatory pass.
            changed = copy.deepcopy(proof); del changed["pass"]; changed["pass_"] = True
            with self.assertRaises(ValueError): validate_rebuild_proof(changed, folder, SHA)
            for mutation in mutations:
                changed = copy.deepcopy(proof); mutation(changed)
                with self.assertRaises(ValueError): validate_rebuild_proof(changed, folder, SHA)
            for name in FIRMWARE_FILES:
                for key, value in (("equal", False), ("equal", 1), ("bytes", True), ("bytes", 0),
                                   ("bytes", 9999), ("reference_sha256", "0" * 64),
                                   ("rebuild_sha256", "1" * 64), ("reference_sha256", "invalid")):
                    with self.subTest(file=name, field=key, value=value):
                        changed = copy.deepcopy(proof); changed["files"][name][key] = value
                        with self.assertRaises(ValueError): validate_rebuild_proof(changed, folder, SHA)


class WindowBindingTests(unittest.TestCase):
    def test_matching_files_and_dirty_state_are_explicit(self):
        with tempfile.TemporaryDirectory() as directory:
            proof, exe, bmp, raw = window_fixture(Path(directory))
            validate_window_proof(proof, exe, bmp, raw, SHA)
            with self.assertRaises(ValueError): validate_window_proof(proof, exe, bmp, raw, SHA, True)
            proof, exe, bmp, raw = window_fixture(Path(directory), True)
            validate_window_proof(proof, exe, bmp, raw, SHA, True)
            with self.assertRaises(ValueError): validate_window_proof(proof, exe, bmp, raw, SHA)


class WindowWrapperTests(unittest.TestCase):
    def exercise(self, mode="success", dirty=False, allow_dirty=False):
        with tempfile.TemporaryDirectory() as directory:
            folder = Path(directory); exe = folder / "fake-native.exe"
            exe.write_bytes(b"This fixture is never executed")
            output = folder / "windows-window.bmp"; proof_path = folder / "windows-window.bmp.json"
            # A prior successful receipt and image must never satisfy a run
            # that produces no output, even if its source and binary match.
            output.write_bytes(bmp_fixture()); proof_path.write_text(json.dumps(native_receipt()))
            calls = []
            def fake_run(command, **kwargs):
                calls.append(command)
                self.assertEqual(command[0], str(exe.resolve()))
                self.assertGreater(kwargs["timeout"], 0)
                if command[1:] == ["list"]:
                    identity = {"schema": 1, "source": SHA[:12], "source_dirty": dirty,
                                "build_identity": "VISIONS_BUILD:" + SHA[:12] + (":dirty" if dirty else ":clean")}
                    return SimpleNamespace(returncode=1 if mode == "list-fail" else 0,
                                           stdout=json.dumps(identity), stderr="fixture list stderr")
                self.assertEqual(command[1:3], ["window-smoke", "--out"])
                generated = Path(command[3])
                self.assertNotEqual(generated, output)
                self.assertFalse(generated.exists())
                if mode == "timeout": raise subprocess.TimeoutExpired(command, kwargs["timeout"])
                if mode != "no-output":
                    generated.write_bytes(bmp_fixture())
                    native = native_receipt("e" * 12 if mode == "source-mismatch" else SHA[:12])
                    if mode == "native-fail": native["pass"] = False
                    generated.with_name(generated.name + ".json").write_text(json.dumps(native) + "\n")
                if mode == "exe-changed": exe.write_bytes(b"Different bytes after execution")
                return SimpleNamespace(returncode=2 if mode == "smoke-fail" else 0,
                                       stdout="fixture window output", stderr="fixture window stderr")
            failure = mode != "success" or dirty and not allow_dirty
            with patch("qualify_window.subprocess.run", side_effect=fake_run):
                if failure:
                    with self.assertRaises((ValueError, RuntimeError, OSError, subprocess.TimeoutExpired)):
                        qualify(exe, output, allow_dirty)
                    self.assertIs(load_object(proof_path)["pass"], False)
                    self.assertEqual(load_object(proof_path)["wrapper_status"], "FAIL")
                else:
                    proof = qualify(exe, output, allow_dirty)
                    validate_window_proof(proof, exe, output, folder / "windows-window.bmp.raw.json", SHA, dirty)
                    self.assertEqual(proof, load_object(proof_path))
                    self.assertEqual(proof["artifact_binding"]["executable_before"], record(exe.read_bytes()))
            self.assertEqual(calls[0][1], "list")
            if not failure: self.assertEqual([call[1] for call in calls], ["list", "window-smoke"])

    def test_real_command_sequence_and_bound_files_with_fake_process(self): self.exercise()
    def test_missing_outputs_reject_stale_prior_success(self): self.exercise("no-output")
    def test_execution_source_must_match_list(self): self.exercise("source-mismatch")
    def test_changed_executable_during_execution_rejected(self): self.exercise("exe-changed")
    def test_nonzero_execution_keeps_failed_receipt(self): self.exercise("smoke-fail")
    def test_native_failed_checks_are_not_promoted(self): self.exercise("native-fail")
    def test_timeout_is_a_failed_receipt(self): self.exercise("timeout")
    def test_list_failure_prevents_window_execution(self): self.exercise("list-fail")
    def test_dirty_execution_requires_explicit_local_flag(self):
        self.exercise(dirty=True)
        self.exercise(dirty=True, allow_dirty=True)

    def test_executable_cannot_be_the_output(self):
        with tempfile.TemporaryDirectory() as directory:
            exe = Path(directory) / "fixture.exe"; exe.write_bytes(b"keep")
            with self.assertRaises(ValueError): qualify(exe, exe)
            self.assertEqual(exe.read_bytes(), b"keep")


class PackageCopyBindingTests(unittest.TestCase):
    def test_normal_package_retains_bindings_and_local_mode_is_explicit(self):
        for local in (False, True):
            with self.subTest(local_unqualified=local), tempfile.TemporaryDirectory() as directory:
                folder = Path(directory); source = folder / "source"; source.mkdir()
                (source / "docs").mkdir(); (source / "third_party/notices").mkdir(parents=True)
                proof, exe, bmp, raw = window_fixture(folder)
                proof_path = folder / "window.bmp.json"; proof_path.write_text(json.dumps(proof))
                destination = folder / "package"
                def fake_git(*args):
                    if args[0] == "status": return ""
                    if args == ("rev-parse", "HEAD"): return SHA
                    self.fail("Unexpected git operation")
                def fake_archive(command, **kwargs):
                    self.assertIn("archive", command)
                    Path(command[command.index("--output") + 1]).write_bytes(b"deliberate archive fixture")
                    return SimpleNamespace(returncode=0)
                command = ["package.py", "--native", str(exe), "--out", str(destination)]
                command += ["--allow-dirty"] if local else ["--window-proof", str(proof_path)]
                with patch.object(packaging, "ROOT", source), patch.object(packaging, "git", side_effect=fake_git), \
                     patch.object(packaging.subprocess, "run", side_effect=fake_archive), \
                     patch.object(sys, "argv", command), contextlib.redirect_stdout(io.StringIO()):
                    packaging.main()
                manifest = load_object(destination / "manifest.json")
                self.assertIs(manifest["local_unqualified"], local)
                self.assertIs(manifest["source_dirty"], False)
                packaging.verify(destination, manifest)
                if not local:
                    qualification = destination / "qualification"
                    self.assertIn("qualification/windows-window.bmp.raw.json", manifest["files"])
                    validate_window_proof(load_object(qualification / "windows-window.bmp.json"), destination / exe.name,
                                          qualification / "windows-window.bmp", qualification / "windows-window.bmp.raw.json", SHA)
                else:
                    self.assertFalse((destination / "qualification").exists())

    def test_missing_default_proof_is_rejected_before_file_access(self):
        for option in ("--native", "--firmware"):
            command = ["package.py", option, "does-not-exist", "--out", "does-not-exist-either"]
            with patch.object(sys, "argv", command), contextlib.redirect_stderr(io.StringIO()) as error:
                with self.assertRaises(SystemExit) as raised: packaging.main()
            self.assertEqual(raised.exception.code, 2)
            self.assertIn("qualification requires", error.getvalue())

    def test_change_during_copy_is_rejected_before_manifest(self):
        with tempfile.TemporaryDirectory() as directory:
            folder = Path(directory); source = folder / "source"; source.mkdir()
            (source / "docs").mkdir(); (source / "third_party/notices").mkdir(parents=True)
            proof, exe, bmp, raw = window_fixture(folder)
            proof_path = folder / "window.bmp.json"; proof_path.write_text(json.dumps(proof))
            destination = folder / "package"
            original_copy = packaging.shutil.copy2
            def changed_copy(a, b, *args, **kwargs):
                result = original_copy(a, b, *args, **kwargs)
                if Path(b) == destination / exe.name:
                    Path(b).write_bytes(Path(b).read_bytes() + b"changed after validated input")
                return result
            def fake_git(*args):
                if args[0] == "status": return ""
                if args == ("rev-parse", "HEAD"): return SHA
                self.fail("Unexpected git operation")
            command = ["package.py", "--native", str(exe), "--window-proof", str(proof_path), "--out", str(destination)]
            with patch.object(packaging, "ROOT", source), patch.object(packaging, "git", side_effect=fake_git), \
                 patch.object(packaging.shutil, "copy2", side_effect=changed_copy), patch.object(sys, "argv", command):
                with self.assertRaisesRegex(ValueError, "executable changed or differs"):
                    packaging.main()
            self.assertFalse((destination / "manifest.json").exists())


class WindowArtifactMutationTests(unittest.TestCase):
    def test_each_changed_artifact_is_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            proof, exe, bmp, raw = window_fixture(Path(directory))
            for path in (exe, bmp, raw):
                with self.subTest(path=path.name):
                    data = path.read_bytes(); path.write_bytes(data + b" ")
                    with self.assertRaises(ValueError): validate_window_proof(proof, exe, bmp, raw, SHA)
                    path.write_bytes(data)
            raw.unlink()
            with self.assertRaises(OSError): validate_window_proof(proof, exe, bmp, raw, SHA)

    def test_incomplete_or_inconsistent_proof_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            proof, exe, bmp, raw = window_fixture(Path(directory))
            for key in ("artifact_binding", "source_dirty", "wrapper_status"):
                changed = copy.deepcopy(proof); del changed[key]
                with self.assertRaises(ValueError): validate_window_proof(changed, exe, bmp, raw, SHA)
            for key, value in (("source", "e" * 12), ("pass", False), ("interaction_pass", False),
                               ("model_controls_pass", False), ("fullscreen_restore_pass", False),
                               ("pixel_probes", 0), ("paint_calls", 1), ("mismatches", 1),
                               ("channel_tolerance", 99), ("wrapper_status", "FAIL")):
                changed = copy.deepcopy(proof); changed[key] = value
                with self.assertRaises(ValueError): validate_window_proof(changed, exe, bmp, raw, SHA)
            for key in ("executable_before", "executable_after", "capture", "native_receipt"):
                changed = copy.deepcopy(proof); changed["artifact_binding"][key]["sha256"] = "0" * 64
                with self.assertRaises(ValueError): validate_window_proof(changed, exe, bmp, raw, SHA)
            changed = copy.deepcopy(proof); changed["artifact_binding"]["catalog_identity"]["source"] = "f" * 12
            with self.assertRaises(ValueError): validate_window_proof(changed, exe, bmp, raw, SHA)
            changed = copy.deepcopy(proof); changed["artifact_binding"]["window_exit_code"] = False
            with self.assertRaises(ValueError): validate_window_proof(changed, exe, bmp, raw, SHA)

    def test_receipt_hash_does_not_replace_native_check_validation(self):
        with tempfile.TemporaryDirectory() as directory:
            proof, exe, bmp, raw = window_fixture(Path(directory))
            original = load_object(raw); original["mismatches"] = 1
            raw.write_text(json.dumps(original)); proof["mismatches"] = 1
            proof["artifact_binding"]["native_receipt"] = record(raw.read_bytes())
            with self.assertRaises(ValueError): validate_window_proof(proof, exe, bmp, raw, SHA)


if __name__ == "__main__":
    unittest.main()
