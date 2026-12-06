"""Synthetic-only tests. These fixtures never instantiate a serial connection."""
from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from PIL import Image

import analyze
import batch_compare_rig as rig
from capture import _planned_configuration
import generate_oracles


def fixed_case() -> dict:
    case = dict(rig.plan("smoke")[0])
    case["telemetry_drops_baseline"] = 0
    return case


def status_bundle(request_id: int, step: int, case: dict) -> dict:
    status = {
        "type": "status", "request_id": request_id, "scene": case["scene"], "preset": case["preset"],
        "palette": case["palette"], "seed": case["seed"], "step": step, "telemetry_drops": 0,
        "input_drops": 0, "dropped_steps": 0, "clamped_simulation_us": 0,
        "worker_stack_hwm_bytes": 256, "loop_stack_hwm_bytes": 512, "arena_used": 50000,
    }
    return {
        "status": status,
        "touch_status": {"type": "touch_status", "request_id": request_id},
        "resource_status": {"type": "resource_status", "request_id": request_id},
        "ota_status": {"type": "ota_status", "request_id": request_id},
    }


def typed_identity_bundle(request_id: int = 70000) -> dict:
    status = {field: 0 for field in rig.STATUS_INTEGER_FIELDS}
    status.update(type="status", request_id=request_id, cpu_ticks=[1, 2, 3, 4], x=0.5, y=0.5,
                  horizon_override_row=-1, arena_capacity=101376, arena_used=50000, strip_bytes=20480,
                  bench_steps=4)
    status.update({field: False for field in rig.STATUS_BOOLEAN_FIELDS})
    status.update({field: "fixture" for field in rig.STATUS_STRING_FIELDS if field != "type"})
    status["type"] = "status"

    touch = {field: 1 for field in rig.TOUCH_INTEGER_FIELDS}
    touch.update(type="touch_status", request_id=request_id, scope="fixture")

    resource = {field: 1 for field in rig.RESOURCE_INTEGER_FIELDS}
    resource.update(type="resource_status", request_id=request_id, scene="fixture",
                    **{rig.RESOURCE_STRIP_HEAP_FIELD: [1, 1]},
                    compute_supported=True, scope="fixture", benchmark_static_bytes=11776)

    ota = {field: 1 for field in rig.OTA_INTEGER_FIELDS}
    ota.update(type="ota_status", request_id=request_id, source_commit="a" * 40,
               source_tree_sha256="b" * 64, qualification_reject=False)
    return {"status": status, "touch_status": touch, "resource_status": resource, "ota_status": ota}


def write_synthetic_native_manifest(directory: Path) -> tuple[Path, dict]:
    package = {
        "source_commit": rig.CANDIDATE_SOURCE_COMMIT,
        "source_tree_sha256": rig.CANDIDATE_SOURCE_TREE,
        "image_sha256": "a" * 64,
        "source_dirty": False,
    }
    preset = rig.plan("smoke")[0]
    image = Image.new("RGB", (320, 240), (0, 0, 0))
    png_path = directory / "frame.png"
    raw_path = directory / "frame.rgb565le"
    image.save(png_path)
    pixels = rig.native_helpers.rgb565(image)
    raw_path.write_bytes(pixels)
    row = {
        "scene": preset["scene"], "preset": preset["preset"], "palette": preset["palette"],
        "seed": preset["seed"], "steps": 504, "arena_bytes": preset["arena_bytes"],
        "frame_hash": rig.native_helpers.fnv(pixels), "state_hash": "fedcba9876543210",
        "params": [0.5, 0.5], "horizon_row": -1, "hud": False, "compute_modes_match": [0, 1],
        "png": png_path.name, "rgb565le": raw_path.name,
        "png_sha256": rig.digest(png_path), "rgb565le_sha256": rig.digest(raw_path),
    }
    commands_path = directory / "native-commands.jsonl"
    commands_path.write_text("", encoding="utf-8")
    manifest = {
        "scope": "NATIVE HOST SOFTWARE ORACLES; no physical FPS/LCD/optical result",
        "profile": "fixed", "plan_profile": "smoke", "plan_repeats": 1,
        "package_source_commit": package["source_commit"],
        "package_source_tree_sha256": package["source_tree_sha256"],
        "firmware_inputs_dirty": False, "package_image_sha256": package["image_sha256"],
        "native_executable": "fixture-native.exe", "native_executable_sha256": "c" * 64,
        "generator_sha256": "d" * 64, "native_commands_sha256": rig.digest(commands_path),
        "native_source_dirty": True,
        "native_build_identity": rig.native_build_marker(package, True),
        "source_lineage_sha256": rig.digest(rig.HERE / "SOURCE-LINEAGE.json"),
        "optional_batch_patch_inputs": rig.OPTIONAL_BATCH_PATCH_INPUTS,
        "helper_sha256": {"fixture.py": "e" * 64},
        "records": [row],
    }
    manifest_path = directory / "manifest.json"
    manifest_path.write_text(json.dumps(manifest), encoding="utf-8")
    return manifest_path, package


def make_fixed_cohort(case: dict, *, bad_index: bool = False) -> dict:
    rid = 900
    begin = {
        "type": "bench_begin", "request_id": rid, "scene": case["scene"], "preset": case["preset"],
        "palette": case["palette"], "seed": case["seed"], "model": "default", "source": "candidate",
        "samples": 96, "warmup": 30, "x": 0.5, "y": 0.5, "horizon_override_row": -1,
        "hud": False, "damage": False, "cap_fps": 0, "strip_rows": 16, "parallel": True,
        "compute": True, "transport": "window", "prepare_before_wait": True,
        "batch_updates": case["batch_updates"], "bench_steps": 4,
        "simulation": "fixed-steps-per-present", "steps_per_present": 4,
    }
    samples = []
    for i in range(96):
        row = {field: 1 for field in rig.PHASES}
        row.update(type="sample", request_id=rid, i=i + int(bad_index and i == 2), interval_us=50000,
                   heap_free=120000, largest_block=80000, steps=4, generated_pixels=76800,
                   transmitted_pixels=76800, submissions=15, skipped_tiles=0)
        samples.append(row)
    end = {
        "type": "bench_end", "request_id": rid, "samples": 96, "external_commands": 0,
        "telemetry_drops": 0, "frame_hash_scope": "post-window-software-raster",
        "frame_hash": "0123456789abcdef", "state_hash": "fedcba9876543210",
        "batch_updates": case["batch_updates"], "bench_steps": 4, "steps_per_present": 4, "app_step_end": 504,
    }
    configured = status_bundle(800, 0, case)
    post = status_bundle(rid, 504, case)
    return dict(case=case, begin=begin, samples=samples, end=end, configured_status=configured, post_status=post)


def make_trace_cohort(case: dict, steps_per_sample: int) -> dict:
    rid = 901
    begin = {
        "type": "trace_begin", "request_id": rid, "scene": case["scene"], "preset": case["preset"],
        "palette": case["palette"], "seed": case["seed"], "model": "default", "source": "candidate",
        "samples": 96, "warmup": 30, "x": 0.5, "y": 0.5, "horizon_override_row": -1,
        "hud": False, "damage": False, "cap_fps": 30, "strip_rows": 16, "parallel": True,
        "compute": True, "transport": "window", "prepare_before_wait": True,
        "batch_updates": True, "bench_steps": 1, "simulation": "interactive-accumulator",
        "app_step_begin": 0, "dropped_steps_begin": 0, "clamped_simulation_us_begin": 0, "accumulator_us_begin": 0,
    }
    samples = []
    for i in range(96):
        row = {field: 1 for field in rig.PHASES}
        row.update(type="sample", request_id=rid, i=i, interval_us=33333, heap_free=120000, largest_block=80000,
                   steps=steps_per_sample, generated_pixels=76800, transmitted_pixels=76800,
                   submissions=15, skipped_tiles=0)
        samples.append(row)
    app_step_end = 120 + 96 * steps_per_sample
    end = {
        "type": "trace_end", "request_id": rid, "samples": 96, "external_commands": 0,
        "telemetry_drops": 0, "frame_hash_scope": "post-window-software-raster",
        "frame_hash": "0123456789abcdef", "state_hash": "fedcba9876543210",
        "batch_updates": True, "bench_steps": 1, "simulation": "interactive-accumulator",
        "app_step_collect_begin": 120, "app_step_end": app_step_end,
        "dropped_steps_collect_begin": 0, "dropped_steps_end": 0,
        "clamped_simulation_us_collect_begin": 0, "clamped_simulation_us_end": 0,
        "accumulator_us_collect_begin": 1000, "accumulator_us_end": 1200,
    }
    configured = status_bundle(801, 0, case)
    post = status_bundle(rid, app_step_end, case)
    return dict(case=case, begin=begin, samples=samples, end=end, configured_status=configured, post_status=post)


def raw_row(timestamp: int, direction: str, payload: bytes) -> dict:
    return {"t_ns": timestamp, "direction": direction, "hex": payload.hex()}


def raw_stream(*, tx_inside: bool = False) -> list[dict]:
    rid = 70000
    records = [raw_row(1, "tx", f"@{rid} bench 96\n".encode("ascii"))]
    stamp = 2

    def rx(event: dict) -> None:
        nonlocal stamp
        records.append(raw_row(stamp, "rx", (json.dumps(event, separators=(",", ":")) + "\n").encode("ascii")))
        stamp += 1

    rx({"type": "bench_begin", "request_id": rid})
    for index in range(96):
        rx({"type": "sample", "request_id": rid, "i": index})
        if tx_inside and index == 25:
            records.append(raw_row(stamp, "tx", b"@70001 status\n"))
            stamp += 1
    rx({"type": "bench_end", "request_id": rid})
    for kind in sorted(rig.STATUS_TYPES):
        rx({"type": kind, "request_id": rid})
    return records


def make_smoke_capture(directory: Path) -> tuple[dict, dict, dict, dict]:
    package = {
        "path": "mock-package", "source_commit": "candidate", "source_tree_sha256": "1" * 64,
        "source_dirty": False, "image_sha256": "2" * 64,
    }
    installation = {"path": "mock-install.json", "sha256": "3" * 64, "self_test_pass": True}
    cases = rig.plan("smoke")
    transactions = []
    cohorts = []
    raw_rows = []
    stamp = 1
    request_id = 4000
    previous_bundle = None
    initial_bundle = None
    final_bundle = None
    timed_index = 0

    def log_tx(rid: int, command: str) -> None:
        nonlocal stamp
        raw_rows.append(raw_row(stamp, "tx", f"@{rid} {command}\n".encode("ascii")))
        stamp += 1

    def log_rx(event: dict) -> None:
        nonlocal stamp
        raw_rows.append(raw_row(stamp, "rx", (json.dumps(event, separators=(",", ":")) + "\n").encode("ascii")))
        stamp += 1

    plan_commands = [{"command": "status", "kind": "status"}]
    plan_commands.extend({"command": command, "kind": "status"} for command, _ in rig.GLOBAL_COMMANDS)
    for planned in cases:
        plan_commands.extend({"command": command, "kind": "status"} for command, _ in _planned_configuration(planned))
        plan_commands.append({"command": "bench 96", "kind": "timed"})

    for planned_tx in plan_commands:
        command = planned_tx["command"]
        kind = planned_tx["kind"]
        rid = request_id
        request_id += 1
        log_tx(rid, command)
        transaction = {"request_id": rid, "command": command, "kind": kind}
        if kind == "status":
            case = cases[min(timed_index, len(cases) - 1)]
            bundle = status_bundle(rid, 0, case)
            for event_type in sorted(rig.STATUS_TYPES):
                log_rx(bundle[event_type])
            transaction["bundle"] = bundle
            transactions.append(transaction)
            previous_bundle = bundle
            if initial_bundle is None:
                initial_bundle = bundle
            final_bundle = bundle
        else:
            case = dict(cases[timed_index])
            case["telemetry_drops_baseline"] = previous_bundle["status"]["telemetry_drops"]
            cohort = make_fixed_cohort(case)
            cohort["begin"]["request_id"] = rid
            cohort["end"]["request_id"] = rid
            for sample in cohort["samples"]:
                sample["request_id"] = rid
            cohort["configured_status"] = previous_bundle
            cohort["post_status"] = status_bundle(rid, 504, case)
            log_rx(cohort["begin"])
            for sample in cohort["samples"]:
                log_rx(sample)
            log_rx(cohort["end"])
            for event_type in sorted(rig.STATUS_TYPES):
                log_rx(cohort["post_status"][event_type])
            cohort["case"] = case
            cohort["final_App_steps"] = 504
            cohorts.append(cohort)
            transactions.append(transaction)
            previous_bundle = cohort["post_status"]
            final_bundle = cohort["post_status"]
            timed_index += 1

    raw_path = directory / "uart.jsonl"
    raw_path.write_text("".join(json.dumps(row) + "\n" for row in raw_rows), encoding="utf-8")
    raw = rig.raw_uart(raw_path, "fixed")
    data = {
        "outcome": "CAPTURED_PENDING_ANALYSIS", "profile": "smoke", "repeats": 1, "finished_utc": "synthetic",
        "invalid_attempts": [], "hardware_contract": rig.HARDWARE_CONTRACT, "build_contract": rig.BUILD_CONTRACT,
        "approved_candidate_source": rig.APPROVED_CANDIDATE_SOURCE,
        "port": rig.PORT, "dtr": False, "rts": False,
        "rig_package": package, "rig_installation": installation, "source_tree_sha256": package["source_tree_sha256"],
        "firmware_sha256": package["image_sha256"], "catalog_sha256": rig.digest(rig.CATALOG_PATH),
        "representatives_sha256": rig.digest(rig.REPRESENTATIVE_PATH), "samples_per_cohort": 96,
        "source_lineage_sha256": rig.digest(rig.HERE / "SOURCE-LINEAGE.json"),
        "optional_batch_patch_inputs": rig.OPTIONAL_BATCH_PATCH_INPUTS,
        "warmup_frames": 30, "rig_plan": cases, "transactions": transactions, "cohorts": cohorts,
        "initial_status": initial_bundle, "final_status": final_bundle,
    }
    return data, package, installation, raw


class BatchComparisonOfflineTests(unittest.TestCase):
    def test_profile_sizes_and_fixed_endpoints(self):
        smoke = rig.plan("smoke")
        self.assertEqual(len(smoke), 2)
        self.assertEqual([row["batch_updates"] for row in smoke], [False, True])
        self.assertTrue(all(row["bench_steps"] == 4 and 126 * row["bench_steps"] == 504 for row in smoke))

        ordinary = rig.plan("ordinary-enabled")
        self.assertEqual(len(ordinary), 72)
        self.assertTrue(all(row["batch_updates"] and row["cap_fps"] == 30 for row in ordinary))
        self.assertEqual(len({(row["scene"], row["preset"]) for row in ordinary}), 72)

        fixed = rig.plan("fixed-attribution")
        self.assertEqual(len(fixed), 32)
        self.assertEqual([row["batch_updates"] for row in fixed[:4]], [False, True, True, False])
        self.assertEqual({row["donor_pr"] for row in fixed}, {28, 30, 31, 32, 33, 34, 35, 36})
        self.assertTrue(all(row["bench_steps"] == 4 and row["cap_fps"] == 0 for row in fixed))

        ordinary_abba = rig.plan("optional-ordinary-attribution", repeats=2)
        self.assertEqual(len(ordinary_abba), 64)
        self.assertEqual([row["batch_updates"] for row in ordinary_abba[:4]], [False, True, True, False])
        self.assertTrue(all(row["cap_fps"] == 30 and row["bench_steps"] == 1 for row in ordinary_abba))

    def test_candidate_gate_identifies_baseline_commit_or_tree(self):
        self.assertTrue(rig.baseline_candidate({"source_commit": rig.BASELINE_SOURCE_COMMIT, "source_tree_sha256": "new"}))
        self.assertTrue(rig.baseline_candidate({"source_commit": "new", "source_tree_sha256": rig.BASELINE_SOURCE_TREE}))
        self.assertFalse(rig.baseline_candidate({"source_commit": "new", "source_tree_sha256": "new"}))

    def test_physical_package_admits_only_the_root_approved_clean_fingerprint(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            flags = list(rig.BUILD_CONTRACT["required_flags"])
            manifest = {"build": {
                "environment": rig.ENV,
                "resolved_build_flags": flags,
                "optimization": "O3",
                "dependency_optimization": "O2",
            }}
            (root / "manifest.json").write_text(json.dumps(manifest), encoding="utf-8")
            package = {
                "path": str(root), "source_commit": rig.CANDIDATE_SOURCE_COMMIT,
                "source_tree_sha256": rig.CANDIDATE_SOURCE_TREE, "source_dirty": False,
                "image_sha256": "5" * 64,
            }
            with patch.object(rig.baseline, "load_package", return_value=package), \
                    patch.object(rig.native_helpers, "load_fingerprint", return_value=(rig.CANDIDATE_SOURCE_TREE, False)):
                self.assertEqual(rig.load_package(root, physical_candidate=True), package)

            baseline = dict(package, source_commit=rig.BASELINE_SOURCE_COMMIT, source_tree_sha256=rig.BASELINE_SOURCE_TREE)
            with patch.object(rig.baseline, "load_package", return_value=baseline), \
                    patch.object(rig.native_helpers, "load_fingerprint", return_value=(rig.BASELINE_SOURCE_TREE, False)):
                with self.assertRaises(ValueError):
                    rig.load_package(root, physical_candidate=True)

    def test_strict_raw_parser_accepts_ordered_quartet_and_rejects_window_tx(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "uart.jsonl"
            path.write_text("".join(json.dumps(row) + "\n" for row in raw_stream()), encoding="utf-8")
            parsed = rig.raw_uart(path, "fixed")
            self.assertEqual(list(parsed["cohorts"]), [70000])
            self.assertEqual(len(parsed["cohorts"][70000]["samples"]), 96)
            self.assertEqual(len(parsed["statuses"][70000]), 4)

            path.write_text("".join(json.dumps(row) + "\n" for row in raw_stream(tx_inside=True)), encoding="utf-8")
            with self.assertRaises(ValueError):
                rig.raw_uart(path, "fixed")

            malformed = raw_stream()
            for record in malformed:
                if record["direction"] != "rx":
                    continue
                event = json.loads(bytes.fromhex(record["hex"]))
                if event.get("type") == "status":
                    event["request_id"] = 70000.0
                    record["hex"] = (json.dumps(event, separators=(",", ":")) + "\n").encode("ascii").hex()
                    break
            path.write_text("".join(json.dumps(row) + "\n" for row in malformed), encoding="utf-8")
            with self.assertRaises(ValueError):
                rig.raw_uart(path, "fixed")

    def test_status_quartet_and_identity_reject_coercible_numeric_types(self):
        base = typed_identity_bundle()
        rows = [base[kind] for kind in ("status", "touch_status", "resource_status", "ota_status")]
        rows[0]["request_id"] = 70000.0
        with self.assertRaises(ValueError):
            rig.status_rows(rows, 70000)

        mutations = (
            ("status", "request_id", 70000.0),
            ("touch_status", "request_id", 70000.0),
            ("resource_status", "request_id", 70000.0),
            ("ota_status", "request_id", 70000.0),
            ("status", "ready", 1),
            ("status", "source_dirty", 0),
            ("status", "cores", 2.0),
            ("status", "cpu_mhz", 240.0),
            ("status", "strip_bytes", 20480.0),
            ("resource_status", "benchmark_static_bytes", 11776.0),
            ("ota_status", "running_offset", 1638400.0),
            ("touch_status", "poll_gap_us_max", 198795.0),
        )
        for category, field, bad_value in mutations:
            with self.subTest(category=category, field=field):
                bundle = typed_identity_bundle()
                bundle[category][field] = bad_value
                with patch.object(rig.baseline, "identity", lambda *args, **kwargs: None):
                    with self.assertRaises(ValueError):
                        rig.identity(bundle, {})

    def test_actual_candidate_first_status_quartet_matches_strict_identity_schema(self):
        fixture_path = rig.HERE / "fixtures" / "candidate-status-quartet-001.json"
        fixture = json.loads(fixture_path.read_text(encoding="utf-8-sig"))
        bundle = {event["type"]: event for event in fixture["events"]}
        self.assertEqual(set(bundle), rig.STATUS_TYPES)
        with patch.object(rig.baseline, "identity", lambda *args, **kwargs: None):
            rig.identity(bundle, {})

    def test_cohort_rejects_float_end_request_id(self):
        case = fixed_case()
        with patch.object(rig, "identity", lambda *args, **kwargs: None):
            invalid = make_fixed_cohort(case)
            invalid["end"]["request_id"] = 900.0
            with self.assertRaises(ValueError):
                rig.cohort(invalid, {"source_commit": "candidate"}, "smoke")

    def test_native_manifest_rejects_bool_preset_and_float_endpoint_before_indexing(self):
        with tempfile.TemporaryDirectory() as directory:
            manifest_path, package = write_synthetic_native_manifest(Path(directory))
            native, index, _ = rig.native_manifest(manifest_path, package)
            self.assertEqual(native["records"][0]["steps"], 504)
            self.assertEqual(len(index), 1)

            original = json.loads(manifest_path.read_text(encoding="utf-8"))
            for field, bad_value in (("preset", False), ("steps", 504.0)):
                with self.subTest(field=field):
                    manifest = json.loads(json.dumps(original))
                    manifest["records"][0][field] = bad_value
                    manifest_path.write_text(json.dumps(manifest), encoding="utf-8")
                    with self.assertRaises(ValueError):
                        rig.native_manifest(manifest_path, package)

    def test_native_identity_accepts_clean_or_dirty_flag_only_for_exact_commit_and_tree(self):
        package = {
            "source_commit": rig.CANDIDATE_SOURCE_COMMIT,
            "source_tree_sha256": rig.CANDIDATE_SOURCE_TREE,
        }
        for native_dirty in (False, True):
            marker = rig.native_build_marker(package, native_dirty)
            valid = {
                "source": package["source_commit"][:12], "source_dirty": native_dirty,
                "build_identity": marker,
            }
            self.assertEqual(rig.validate_native_identity(valid, package), (native_dirty, marker))

            wrong_commit = dict(valid, source="f" * 12)
            with self.assertRaises(ValueError):
                rig.validate_native_identity(wrong_commit, package)
            wrong_tree = dict(valid, build_identity=marker[:-1] + ("0" if marker[-1] != "0" else "1"))
            with self.assertRaises(ValueError):
                rig.validate_native_identity(wrong_tree, package)
            wrong_dirty_type = dict(valid, source_dirty=int(native_dirty))
            with self.assertRaises(ValueError):
                rig.validate_native_identity(wrong_dirty_type, package)

    def test_native_generator_records_exact_clean_and_dirty_host_flags(self):
        request = rig.plan("smoke")[0]
        package = {
            "source_commit": rig.CANDIDATE_SOURCE_COMMIT,
            "source_tree_sha256": rig.CANDIDATE_SOURCE_TREE,
            "image_sha256": "a" * 64,
            "source_dirty": False,
        }
        pixels = bytes(320 * 240 * 2)
        frame_hash = rig.native_helpers.fnv(pixels)
        budget = request["arena_bytes"]

        for native_dirty in (False, True):
            with tempfile.TemporaryDirectory() as directory:
                root = Path(directory) / "rig"
                root.mkdir()
                (root / "SOURCE-LINEAGE.json").write_text("synthetic lineage\n", encoding="utf-8")
                exe = root / "visions.exe"
                exe.write_bytes(b"synthetic native executable")
                output = root / "oracles"

                def fake_native(command, **kwargs):
                    ppm = Path(command[command.index("--out") + 1])
                    ppm.write_bytes(b"P6\n320 240\n255\n" + bytes(320 * 240 * 3))
                    compute = command[command.index("--compute") + 1] == "1"
                    meta = {
                        "schema": 1, "evidence": "native-host",
                        "source": package["source_commit"][:12], "source_dirty": native_dirty,
                        "build_identity": rig.native_build_marker(package, native_dirty),
                        "scene": request["scene"], "preset": request["preset"],
                        "palette": request["palette"], "seed": request["seed"], "steps": 504,
                        "model": "default", "compute": compute, "arena_bytes": budget,
                        "frame_hash": frame_hash, "state_hash": "fedcba9876543210",
                    }
                    return json.dumps(meta)

                with patch.object(rig, "HERE", root), \
                        patch.object(rig.native_helpers, "load_fingerprint", return_value=(rig.CANDIDATE_SOURCE_TREE, False)), \
                        patch.object(generate_oracles.subprocess, "check_output", side_effect=fake_native):
                    result = generate_oracles.generate(
                        exe, package,
                        [rig.oracle_key(request["scene"], request["preset"], request["palette"], request["seed"], 504)],
                        output, "fixed", "smoke", 1, {},
                    )
                self.assertIs(result["manifest"]["native_source_dirty"], native_dirty)
                self.assertEqual(result["manifest"]["native_build_identity"],
                                 rig.native_build_marker(package, native_dirty))

    def test_fixed_cohort_requires_exact_sample_indices_and_n4_endpoint(self):
        case = fixed_case()
        package = {"source_commit": "candidate"}
        with patch.object(rig, "identity", lambda *args, **kwargs: None):
            valid = make_fixed_cohort(case)
            self.assertEqual(rig.cohort(valid, package, "smoke"), 504)
            invalid = make_fixed_cohort(case, bad_index=True)
            with self.assertRaises(ValueError):
                rig.cohort(invalid, package, "smoke")

    def test_ordinary_cohort_keeps_its_actual_step_endpoint(self):
        case = dict(rig.plan("ordinary-enabled")[0])
        case["telemetry_drops_baseline"] = 0
        package = {"source_commit": "candidate"}
        with patch.object(rig, "identity", lambda *args, **kwargs: None):
            slower = make_trace_cohort(case, 1)
            faster = make_trace_cohort(case, 2)
            self.assertEqual(rig.cohort(slower, package, "ordinary-enabled"), 216)
            self.assertEqual(rig.cohort(faster, package, "ordinary-enabled"), 312)

    def test_fixed_native_coverage_is_exact_504_step_key(self):
        required = rig.required_native_keys("smoke")
        self.assertEqual(len(required), 1)
        only = next(iter(required))
        self.assertEqual(only[-1], 504)
        with self.assertRaises(ValueError):
            rig.required_native_keys("ordinary-enabled")

    def test_analyzer_accepts_mocked_closed_smoke_plan_and_rejects_endpoint_drift(self):
        with tempfile.TemporaryDirectory() as directory:
            data, package, installation, raw = make_smoke_capture(Path(directory))
            with patch.object(rig, "identity", lambda *args, **kwargs: None):
                rows = analyze.structure(data, package, installation, raw)
                self.assertEqual(len(rows), 2)
                self.assertEqual({steps for _, steps in rows}, {504})
                divergent = json.loads(json.dumps(data))
                divergent["cohorts"][1]["end"]["state_hash"] = "0000000000000000"
                with self.assertRaises(ValueError):
                    analyze.structure(divergent, package, installation, raw)

    def test_smoke_analysis_reports_the_one_off_on_pair(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            data, package, installation, raw = make_smoke_capture(root)
            data["capture_path"] = str(root)
            native_record = {"path": "mock-native/manifest.json", "sha256": "4" * 64}
            data["native_oracles"] = native_record
            native = {
                "profile": "fixed", "plan_profile": "smoke", "plan_repeats": 1,
                "source_lineage_sha256": rig.digest(rig.HERE / "SOURCE-LINEAGE.json"),
                "optional_batch_patch_inputs": rig.OPTIONAL_BATCH_PATCH_INPUTS,
            }
            index = {key: {} for key in rig.required_native_keys("smoke")}
            (root / "results.json").write_text("{}\n", encoding="utf-8")
            with patch.object(rig, "identity", lambda *args, **kwargs: None), patch.object(rig, "check_native", lambda *args, **kwargs: None):
                report = analyze.audit(data, package, installation, raw, native, index, native_record)
            self.assertEqual(report["cohorts"], 2)
            self.assertEqual(len(report["comparisons"]), 1)
            self.assertEqual(report["comparisons"][0]["endpoint_relation"], "same 504-step native endpoint")


if __name__ == "__main__":
    unittest.main()
