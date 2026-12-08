"""New-board-scoped fixed-N1 capture; plan is offline and capture is explicit."""
from __future__ import annotations

import argparse
from collections import defaultdict
from datetime import datetime, timezone
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import re
import sys
import time

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
INTAKE = ROOT / "experiments/voxel-worlds-003/evidence/fresh-cyd-intake-2026-12-08-001"
PACKAGE_DIR = INTAKE / "bootstrap-source244-001/ota-app-only"
INSTALL_RECEIPT = INTAKE / "resident-qualification-001/receipt.json"
NATIVE_EXE = ROOT / "out/pr-scenes-batch-native001/Release/visions.exe"
NATIVE_EXE_SHA256 = "cb9e28e3d2c65689ae1af07cddade5f33034692f994e42a66e6a630b73184fd4"
GENERIC_LINK_SOURCE = ROOT / "experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/capture_scene_matrix.py"
GENERIC_LINK_SHA256 = "638a74c81ffbd32c6a725df80a2334e038b8b813f0f53af33b0775fa47d7d666"

MAC = "b4:a6:4a:7a:fd:a8"
SOURCE_COMMIT = "244194ff7912dbb7edfe845def887e81677a584f"
SOURCE_TREE = "ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b"
APP_SHA256 = "a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da"
APP_BYTES = 986112
SLOT_BYTES = 1572864
VALID = 2
STATUS_TYPES = {"status", "touch_status", "resource_status", "ota_status"}
TIMED_KINDS = {"bench_begin", "sample", "bench_end"}
HEX16 = re.compile(r"[0-9a-f]{16}\Z")
HEX64 = re.compile(r"[0-9a-f]{64}\Z")
TX_LINE = re.compile(rb"@([1-9][0-9]*) ([ -~]+)\n\Z")
OWNER_ACK = "SOLE_COM28_OWNER_B4A64A7AFDA8_NO_TX_DURING_BENCH"

# Chosen from the closed fixed-N1 source-7d baseline: slowest p50 examples from
# three different PR families. The seed is each source-244 scene's default seed.
CASES = (
    dict(scene="atlas-biomes", preset=0, palette=3, seed=1096043586, arena_bytes=101376,
         name="Coral Labyrinth"),
    dict(scene="kinetic-life", preset=2, palette=2, seed=1263095372, arena_bytes=101376,
         name="Manta Drift"),
    dict(scene="radiance-nebula", preset=2, palette=2, seed=1380009038, arena_bytes=99328,
         name="Stellar Estuary"),
)
HARDWARE = dict(mac=MAC, board="ESP32-2432S028R-ILI9341", chip="ESP32-D0WD-V3", cores=2,
                cpu_mhz=240, flash_hz=40000000, flash_bytes=4194304, psram_bytes=0,
                lcd_hz=40000000, width=320, height=240, rotation=5)
COMMON = dict(model="default", x=0.5, y=0.5, horizon_override_row=-1, hud=False, damage=False,
              paused=False, cap_fps=0, strip_rows=16, parallel=True, compute=True,
              transport="window", prepare_before_wait=True, batch_updates=True, bench_steps=1)
# Actual `bench_begin` fields from main.cpp and retained source-244 UART do not
# include status-only `paused`; keep this distinct from the four-event status context.
BENCH_CONTEXT = dict(model="default", x=0.5, y=0.5, horizon_override_row=-1, hud=False, damage=False,
                     cap_fps=0, strip_rows=16, parallel=True, compute=True, transport="window",
                     prepare_before_wait=True, batch_updates=True, bench_steps=1)
SAMPLE_INTEGER_FIELDS = (
    "steps", "interval_us", "heap_free", "largest_block", "sim_us", "raster_us", "compose_us",
    "submit_us", "wait_us", "present_us", "main_render_us", "worker_render_us", "join_us",
    "service_gap_us", "service_us", "compare_us", "transfer_ownership_us", "completion_observed_us",
    "prepare_us", "generated_pixels", "transmitted_pixels", "submissions", "skipped_tiles",
)
GLOBAL_COMMANDS = (
    ("prepare 1", {"prepare_before_wait": True}),
    ("hud 0", {"hud": False}),
    ("cap 0", {"cap_fps": 0}),
    ("damage 0", {"damage": False}),
    ("transport window", {"transport": "window"}),
    ("pipeline 16", {"strip_rows": 16}),
    ("parallel 1", {"parallel": True}),
    ("compute 1", {"compute": True}),
    ("pause 0", {"paused": False}),
    ("horizon auto", {"horizon_override_row": -1}),
    ("params 0.500000 0.500000", {"x": 0.5, "y": 0.5}),
    ("batch 1", {"batch_updates": True}),
    ("benchsteps 1", {"bench_steps": 1}),
)


def demand(condition: bool, message: str) -> None:
    if not condition:
        raise ValueError(message)


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def fnv64(data: bytes) -> str:
    value = 14695981039346656037
    for byte in data:
        value = ((value ^ byte) * 1099511628211) & ((1 << 64) - 1)
    return f"{value:016x}"


def load_json(path: Path) -> dict:
    value = json.loads(path.read_text(encoding="utf-8"), object_pairs_hook=_reject_duplicate_pairs)
    demand(isinstance(value, dict), f"JSON root must be an object: {path}")
    return value


def _reject_duplicate_pairs(pairs: list[tuple[str, object]]) -> dict:
    value = {}
    for key, item in pairs:
        demand(key not in value, "duplicate JSON object key: " + key)
        value[key] = item
    return value


def current_firmware_fingerprint() -> tuple[str, bool]:
    helper = ROOT / "tools/source_tree_fingerprint.py"
    spec = importlib.util.spec_from_file_location("new_board_source_fingerprint", helper)
    demand(spec is not None and spec.loader is not None, "firmware source fingerprint helper unavailable")
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    exec(compile(helper.read_bytes(), str(helper), "exec"), module.__dict__)
    return module.source_tree_sha256(ROOT), module.source_tree_dirty(ROOT)


def load_package(path: Path = PACKAGE_DIR) -> dict:
    path = path.resolve()
    demand(path == PACKAGE_DIR.resolve(), "only the intake's new-MAC app-only package is admitted")
    manifest_path = path / "manifest.json"
    manifest = load_json(manifest_path)
    demand(manifest.get("package_type") == "resident-serial-ota-app-only", "app-only resident package required")
    demand(manifest.get("target_mac") == MAC and manifest.get("qualification_fault") is False,
           "package is not bound to the new board's normal image")
    demand(manifest.get("source_commit") == SOURCE_COMMIT and manifest.get("source_tree_sha256") == SOURCE_TREE and
           manifest.get("source_dirty") is False, "package firmware lineage differs")
    hardware = manifest.get("hardware", {})
    demand(hardware.get("board") == "ESP32-2432S028R" and hardware.get("chip") == "ESP32" and
           hardware.get("flash_bytes") == 4194304 and hardware.get("requires_psram") is False,
           "package hardware contract differs")
    demand(manifest.get("ota_slot_bytes") == SLOT_BYTES, "package OTA slot size differs")
    installation = manifest.get("installation_images", [])
    demand(installation == [{"offset": 65536, "file": "firmware/firmware.bin"}],
           "app-only package has unexpected installation regions")
    build = manifest.get("build", {})
    demand(build.get("environment") == "cyd-serial-ota-pr-scenes-028-036" and
           build.get("optimization") == "O3" and build.get("dependency_optimization") == "O2",
           "pinned source-244 app/dependency build required")
    required_flags = ("-DVISIONS_PR_SCENES_028_036=1", "-DVISIONS_STORMGLASS_LMN_EXPERIMENT=1",
                      "-DVISIONS_AMBER003_EXPERIMENT=1", "-DVISIONS_AMBER003_BOOT_SELF_TEST=1")
    flags = build.get("resolved_build_flags", [])
    demand(all(flag in flags for flag in required_flags), "package is missing a source-244 feature gate")
    image_path = path / "firmware/firmware.bin"
    info = manifest.get("files", {}).get("firmware/firmware.bin", {})
    demand(info.get("bytes") == APP_BYTES and image_path.stat().st_size == APP_BYTES and
           info.get("sha256") == APP_SHA256 and sha256(image_path) == APP_SHA256,
           "package app byte count/SHA differs from the qualified source-244 payload")
    marker = f"VISIONS_BUILD:{SOURCE_COMMIT[:12]}:clean:{SOURCE_TREE}".encode("ascii")
    image = image_path.read_bytes()
    demand(image[:1] == b"\xe9" and marker in image, "ESP image header or complete source/tree marker missing")
    current_tree, current_dirty = current_firmware_fingerprint()
    demand(current_tree == SOURCE_TREE and current_dirty is False,
           "current firmware source inputs differ from the clean target-bound app")
    return dict(path=str(path), source_commit=SOURCE_COMMIT, source_tree_sha256=SOURCE_TREE,
                source_dirty=False, image_sha256=APP_SHA256, image_bytes=APP_BYTES,
                manifest_sha256=sha256(manifest_path), manifest=manifest)


def validate_receipt_snapshot(snapshot: dict, package: dict) -> None:
    demand(isinstance(snapshot, dict), "retained qualification snapshot is missing")
    status, ota = snapshot.get("status", {}), snapshot.get("ota_status", {})
    demand(status.get("mac") == MAC and status.get("source_dirty") is False and
           status.get("source") == SOURCE_COMMIT[:12] and
           status.get("build_identity") == f"VISIONS_BUILD:{SOURCE_COMMIT[:12]}:clean:{SOURCE_TREE}",
           "qualification receipt live build/MAC differs")
    demand(ota.get("source_commit") == SOURCE_COMMIT and ota.get("source_tree_sha256") == SOURCE_TREE and
           ota.get("image_state") == VALID and ota.get("state_result") == 0 and
           ota.get("qualification_reject") is False and ota.get("running_offset") == 0x190000 and
           ota.get("selected_offset") == 0x190000 and ota.get("inactive_offset") == 0x10000 and
           ota.get("slot_bytes") == SLOT_BYTES,
           "qualification receipt does not show source-244 VALID in slot 0x190000")
    demand(package["image_sha256"] == APP_SHA256 and package["image_bytes"] == APP_BYTES,
           "receipt package image is not the pinned target app")


def load_install_receipt(path: Path = INSTALL_RECEIPT, package: dict | None = None) -> dict:
    package = package or load_package()
    path = path.resolve()
    demand(path == INSTALL_RECEIPT.resolve(), "only the new-board resident-qualification receipt is admitted")
    receipt = load_json(path)
    demand(receipt.get("outcome") == "PASS" and receipt.get("expected_mac") == MAC and
           receipt.get("port") == "COM28" and receipt.get("dtr") is False and receipt.get("rts") is False,
           "new-board retained normal-update PASS receipt required")
    demand(receipt.get("scope") == "One normal resident update/first-frame/VALID; no fault, rollback, timing or optical claim",
           "resident receipt has a different qualification scope")
    baseline = receipt.get("baseline_good_package", {})
    demand(baseline.get("path") == package["path"] and baseline.get("source_commit") == SOURCE_COMMIT and
           baseline.get("source_tree_sha256") == SOURCE_TREE and baseline.get("source_dirty") is False and
           baseline.get("image_sha256") == APP_SHA256 and baseline.get("image_bytes") == APP_BYTES,
           "retained receipt is not bound to the expected target app package")
    cases = receipt.get("cases", [])
    accepted = [case for case in cases if case.get("self_test_event", {}).get("pass") is True and
                case.get("snapshot_after")]
    demand(bool(accepted), "receipt lacks a retained first-frame self-test PASS")
    validate_receipt_snapshot(accepted[-1]["snapshot_after"], package)
    validate_receipt_snapshot(receipt.get("last_valid_snapshot"), package)
    return dict(path=str(path), sha256=sha256(path), outcome="PASS", self_test_pass=True,
                expected_mac=MAC, image_sha256=APP_SHA256)


def expected_native_keys() -> set[tuple]:
    return {(case["scene"], case["preset"], case["palette"], case["seed"], 126) for case in CASES}


def native_record_key(row: dict) -> tuple:
    demand(isinstance(row, dict), "native oracle record must be an object")
    demand(type(row.get("scene")) is str and bool(row["scene"]),
           "native oracle scene key must be a nonempty string")
    for field in ("preset", "palette", "seed", "steps"):
        demand(type(row.get(field)) is int and row[field] >= 0,
               "native oracle key must be a nonnegative exact integer: " + field)
    return tuple(row[name] for name in ("scene", "preset", "palette", "seed", "steps"))


def load_native_manifest(path: Path, package: dict) -> tuple[dict, dict, dict]:
    path = path.resolve()
    demand(path == (HERE / "native-oracles-002/manifest.json").resolve(),
           "native oracle manifest must be the new-board-local generated artifact")
    manifest = load_json(path)
    demand(manifest.get("scope") == "NATIVE HOST SOFTWARE ORACLES; no physical FPS/LCD/optical result" and
           manifest.get("profile") == "fixed-N1" and manifest.get("samples") == 96 and
           manifest.get("warmup_frames") == 30,
           "oracle manifest scope or workload differs")
    demand(manifest.get("schema") == 1 and manifest.get("target_mac") == MAC and
           manifest.get("package_manifest_sha256") == package["manifest_sha256"],
           "oracle manifest schema/target/package-manifest lineage differs")
    for key, expected in (("package_source_commit", SOURCE_COMMIT),
                          ("package_source_tree_sha256", SOURCE_TREE),
                          ("package_image_sha256", APP_SHA256),
                          ("native_executable_sha256", NATIVE_EXE_SHA256)):
        demand(manifest.get(key) == expected, "oracle manifest package/executable mismatch: " + key)
    demand(manifest.get("firmware_inputs_dirty") is False and manifest.get("firmware_source_fingerprint") == SOURCE_TREE,
           "current firmware source fingerprint differs from app package")
    demand(manifest.get("native_executable") == str(NATIVE_EXE.resolve()) and NATIVE_EXE.is_file() and
           sha256(NATIVE_EXE) == NATIVE_EXE_SHA256 and manifest.get("native_source_dirty") is True and
           manifest.get("native_build_identity") ==
           f"VISIONS_BUILD:{SOURCE_COMMIT[:12]}:dirty:{SOURCE_TREE}",
           "native oracle executable identity differs from the retained source-244 host evaluator")
    command_log = path.parent / "native-commands.jsonl"
    demand(manifest.get("native_commands_sha256") == sha256(command_log), "native command log hash mismatch")
    records = manifest.get("records", [])
    demand(isinstance(records, list), "native oracle records must be an array")
    index = {}
    for row in records:
        key = native_record_key(row)
        demand(key not in index, "duplicate native endpoint oracle")
        demand(key in expected_native_keys(), "unexpected native endpoint oracle")
        for field in ("frame_hash", "state_hash"):
            demand(isinstance(row.get(field), str) and HEX16.fullmatch(row[field]),
                   "native endpoint hash malformed: " + field)
        params = row.get("params")
        demand(isinstance(params, list) and len(params) == 2 and all(type(value) is float for value in params) and
               params == [0.5, 0.5], "native oracle parameters differ")
        _exact(row, "horizon_row", -1, "native oracle horizon")
        _exact(row, "hud", False, "native oracle HUD")
        compute_modes = row.get("compute_modes_match")
        demand(isinstance(compute_modes, list) and len(compute_modes) == 2 and
               all(type(value) is int for value in compute_modes) and compute_modes == [0, 1],
               "native compute parity differs")
        _exact(row, "arena_bytes", next(case["arena_bytes"] for case in CASES if case["scene"] == key[0]),
               "native oracle arena")
        for field in ("rgb565le", "png"):
            demand(type(row.get(field)) is str and Path(row[field]).name == row[field],
                   "native artifact reference must be a local filename: " + field)
        raw_path = path.parent / row["rgb565le"]
        png_path = path.parent / row["png"]
        demand(raw_path.resolve().parent == path.parent.resolve() and
               png_path.resolve().parent == path.parent.resolve(), "native artifact path escapes its evidence folder")
        demand(sha256(raw_path) == row.get("rgb565le_sha256") and raw_path.stat().st_size == 153600,
               "native RGB565 oracle file hash/size differs")
        demand(fnv64(raw_path.read_bytes()) == row["frame_hash"], "native raw frame hash differs")
        demand(sha256(png_path) == row.get("png_sha256"), "native preview hash differs")
        index[key] = row
    demand(set(index) == expected_native_keys(), "native oracle set does not cover the three planned endpoints")
    demand(len(records) == 3, "exactly three native endpoint oracles required")
    return manifest, index, dict(path=str(path), sha256=sha256(path))


def plan_cases() -> list[dict]:
    return [dict(case, ordinal=i, samples=96, warmup_frames=30, **COMMON) for i, case in enumerate(CASES)]


def scene_configuration_commands(case: dict) -> tuple[tuple[str, dict], ...]:
    # Selecting a scene constructs it with SceneModel::Default; firmware rejects
    # the model command for ordinary voxel scenes, so assert the status instead.
    return (
        ("scene " + case["scene"], {"scene": case["scene"], "preset": 0,
                                    "seed": case["seed"], "model": "default", "x": 0.5, "y": 0.5}),
        ("preset " + str(case["preset"]), {"preset": case["preset"]}),
        ("palette " + str(case["palette"]), {"palette": case["palette"]}),
    )


def plan_document(package: dict, installation: dict, oracle_record: dict) -> dict:
    commands = ["status", *(command for command, _ in GLOBAL_COMMANDS)]
    for case in plan_cases():
        commands.extend(command for command, _ in scene_configuration_commands(case))
        commands.append("bench 96")
    return dict(
        scope="OFFLINE PLAN; no COM link is constructed",
        target=dict(MAC=MAC, board=HARDWARE["board"], chip=HARDWARE["chip"], port="COM28"),
        package={key: package[key] for key in ("path", "source_commit", "source_tree_sha256", "image_sha256", "image_bytes")},
        retained_installation=installation, native_oracles=oracle_record,
        host_tools={
            "capture.py": sha256(Path(__file__).resolve()),
            "generate_oracles.py": sha256(HERE / "generate_oracles.py"),
            "generic_uart_source": sha256(GENERIC_LINK_SOURCE),
            "source_fingerprint_helper": sha256(ROOT / "tools/source_tree_fingerprint.py"),
        },
        cohort_count=len(CASES), timed_samples=len(CASES) * 96,
        fixed_configuration=COMMON, cases=plan_cases(), planned_commands=commands,
        dtr=False, rts=False, maximum_timed_rows=102,
        limits=["one explicitly attested COM28 owner", "no UART transmit while a bench request is active",
                "one capture attempt only; no retry or automatic restore", "no flash, reset, BOOT or ROM-loader commands"],
    )


def _exact(obj: dict, field: str, value, label: str = "context") -> None:
    demand(type(obj.get(field)) is type(value) and obj[field] == value, f"{label} mismatch: {field}")


def validate_bundle(bundle: dict, package: dict, expected: dict | None = None,
                    request_id: int | None = None) -> dict:
    demand(isinstance(bundle, dict) and set(bundle) == STATUS_TYPES, "complete four-event status bundle required")
    rows = [bundle[kind] for kind in ("status", "touch_status", "resource_status", "ota_status")]
    status, touch, resource, ota = (bundle[kind] for kind in ("status", "touch_status", "resource_status", "ota_status"))
    rid = status.get("request_id") if request_id is None else request_id
    demand(type(rid) is int and rid > 0, "positive integer request ID required")
    for row in rows:
        _exact(row, "request_id", rid, "status correlation")
    _exact(status, "type", "status")
    _exact(touch, "type", "touch_status")
    _exact(resource, "type", "resource_status")
    _exact(ota, "type", "ota_status")
    for field, value in HARDWARE.items():
        _exact(status, field, value, "hardware")
    for field, value in (("source", SOURCE_COMMIT[:12]), ("source_dirty", False),
                         ("build_identity", f"VISIONS_BUILD:{SOURCE_COMMIT[:12]}:clean:{SOURCE_TREE}"),
                         ("ready", True), ("failure", ""), ("touch_ready", True)):
        _exact(status, field, value, "live identity")
    _exact(status, "schema", 1, "status schema")
    _exact(status, "cpu_ticks", status.get("cpu_ticks"), "CPU telemetry")
    demand(isinstance(status.get("cpu_ticks"), list) and len(status["cpu_ticks"]) == 4 and
           all(type(v) is int and v >= 0 for v in status["cpu_ticks"]), "invalid CPU tick vector")
    for field in ("step", "seed", "preset", "palette", "heap_free", "heap_min", "largest_block",
                  "input_drops", "telemetry_drops", "dropped_steps", "clamped_simulation_us"):
        demand(type(status.get(field)) is int and status[field] >= 0, "invalid unsigned status field: " + field)
    demand(status["heap_free"] > 0 and status["largest_block"] > 0, "invalid internal heap observations")
    demand(type(status.get("parallel")) is bool and type(status.get("compute")) is bool and
           type(status.get("batch_updates")) is bool and type(status.get("prepare_before_wait")) is bool,
           "missing effective boolean settings")
    _exact(resource, "scene", status.get("scene"), "resource/status scene")
    _exact(resource, "uart_driver_tx_bytes", 0, "resource telemetry")
    _exact(touch, "input_drops", status.get("input_drops"), "touch/status input loss")
    _exact(ota, "source_commit", SOURCE_COMMIT, "OTA source commit")
    _exact(ota, "source_tree_sha256", SOURCE_TREE, "OTA source tree")
    for field, value in (("image_state", VALID), ("state_result", 0), ("qualification_reject", False),
                         ("slot_bytes", SLOT_BYTES)):
        _exact(ota, field, value, "OTA validity")
    running, selected, inactive = (ota.get(k) for k in ("running_offset", "selected_offset", "inactive_offset"))
    demand(running in (0x10000, 0x190000) and selected == running and
           inactive in (0x10000, 0x190000) and inactive != running,
           "running image is not the selected VALID OTA slot")
    demand(running == 0x190000, "new-board resident commit is expected in slot 0x190000")
    demand(package["image_sha256"] == APP_SHA256, "runtime package hash binding differs")
    for field, value in (expected or {}).items():
        _exact(status, field, value)
    return bundle


def validate_timed(cohort: dict, case: dict, package: dict, oracle: dict) -> dict:
    begin, end, samples = cohort["begin"], cohort["end"], cohort["samples"]
    rid = begin.get("request_id")
    demand(type(rid) is int and rid > 0, "benchmark request ID invalid")
    _exact(begin, "type", "bench_begin", "benchmark begin")
    _exact(end, "type", "bench_end", "benchmark end")
    _exact(end, "request_id", rid, "benchmark request correlation")
    expected_begin = dict(scene=case["scene"], preset=case["preset"], palette=case["palette"],
                          seed=case["seed"], source=SOURCE_COMMIT[:12], samples=96, warmup=30,
                          simulation="one-fixed-step-per-present", dt=0.016666667,
                          steps_per_present=1, **BENCH_CONTEXT)
    for field, value in expected_begin.items():
        _exact(begin, field, value, "benchmark begin context")
    demand(len(samples) == 96 and end.get("samples") == 96, "exactly 96 indexed measured samples required")
    _exact(end, "external_commands", 0, "no other command during timed window")
    _exact(end, "telemetry_drops", cohort["configured_status"]["status"]["telemetry_drops"],
           "timed telemetry loss")
    _exact(end, "frame_hash_scope", "post-window-software-raster", "target hash scope")
    for field in ("frame_hash", "state_hash"):
        demand(isinstance(end.get(field), str) and HEX16.fullmatch(end[field]), "invalid target endpoint " + field)
        _exact(end, field, oracle[field], "native endpoint oracle")
    _exact(end, "batch_updates", True, "benchmark batch mode")
    _exact(end, "bench_steps", 1, "benchmark step count")
    _exact(end, "steps_per_present", 1, "benchmark end steps per present")
    _exact(end, "app_step_end", 126, "fixed final App step")
    _exact(end, "samples", 96, "benchmark sample count")
    for index, row in enumerate(samples):
        _exact(row, "request_id", rid, "sample correlation")
        _exact(row, "i", index, "sample order")
        for field in SAMPLE_INTEGER_FIELDS:
            demand(type(row.get(field)) is int and row[field] >= 0, "invalid sample field: " + field)
        demand(row["steps"] == 1 and row["interval_us"] > 0 and row["heap_free"] > 0 and
               row["largest_block"] > 0, "sample work/time/memory observation invalid")
        for field, value in (("generated_pixels", 76800), ("transmitted_pixels", 76800),
                             ("submissions", 15), ("skipped_tiles", 0)):
            _exact(row, field, value, "full-frame window transport")
    _exact(cohort["post_status"]["status"], "request_id", rid, "post-end status request ID")
    _exact(cohort["post_status"]["status"], "step", 126, "post-end App step")
    for field in ("input_drops", "telemetry_drops"):
        _exact(cohort["post_status"]["status"], field, cohort["configured_status"]["status"][field],
               "loss counter during benchmark: " + field)
    validate_bundle(cohort["configured_status"], package, expected={**COMMON, **{k: case[k] for k in
                     ("scene", "preset", "palette", "seed")}})
    validate_bundle(cohort["post_status"], package, expected={**COMMON, **{k: case[k] for k in
                     ("scene", "preset", "palette", "seed")}}, request_id=rid)
    intervals = [row["interval_us"] for row in samples]
    ranked = sorted(intervals)
    return dict(samples=len(samples), warmup_frames=30, final_App_step=126,
                interval_p50_us=ranked[(len(ranked)-1)//2], interval_p95_us=ranked[(95*len(ranked)+99)//100-1],
                interval_p99_us=ranked[(99*len(ranked)+99)//100-1], interval_max_us=max(intervals),
                minimum_heap_free=min(row["heap_free"] for row in samples),
                minimum_largest_block=min(row["largest_block"] for row in samples),
                frame_hash=end["frame_hash"], state_hash=end["state_hash"])


def audit_raw_uart(path: Path) -> dict:
    """Rebuild command/event order and prove there was no TX during any timed span."""
    pending = bytearray()
    transactions = []
    statuses: dict[int, list[dict]] = defaultdict(list)
    completed = {}
    active = None
    last_ns = -1
    for line_number, line in enumerate(path.read_text(encoding="ascii").splitlines(), 1):
        record = json.loads(line, object_pairs_hook=_reject_duplicate_pairs)
        demand(isinstance(record, dict) and type(record.get("t_ns")) is int and record["t_ns"] >= last_ns,
               f"raw UART timestamp/record invalid at line {line_number}")
        last_ns = record["t_ns"]
        raw_hex = record.get("hex", "")
        demand(type(raw_hex) is str and re.fullmatch(r"(?:[0-9a-f]{2})*", raw_hex) is not None,
               "raw UART hex field is malformed")
        wire = bytes.fromhex(raw_hex)
        if record.get("direction") == "tx":
            demand(active is None, "host TX occurred during the 30+96 measured window")
            demand(not pending.strip(), "host TX overtook a partial device response")
            match = TX_LINE.fullmatch(wire)
            demand(match is not None, "raw host TX is not one newline-terminated correlated command")
            rid = int(match.group(1))
            command = match.group(2).decode("ascii")
            demand(all(row["request_id"] != rid for row in transactions), "duplicate raw TX request ID")
            if transactions:
                prior = transactions[-1]
                demand(len(statuses[prior["request_id"]]) == 4,
                       "next TX occurred before prior four-event response completed")
            transactions.append(dict(request_id=rid, command=command))
            continue
        demand(record.get("direction") == "rx", "unknown raw UART direction")
        pending.extend(wire)
        while b"\n" in pending:
            raw_line, _, tail = pending.partition(b"\n")
            pending[:] = tail
            if not raw_line.strip():
                continue
            event = json.loads(raw_line.decode("utf-8"), object_pairs_hook=_reject_duplicate_pairs)
            demand(isinstance(event, dict), "raw device RX is not a JSON object")
            demand(bool(transactions) and type(event.get("request_id")) is int and
                   event["request_id"] == transactions[-1]["request_id"],
                   "raw device event is not correlated to the immediately preceding command")
            kind = event.get("type")
            rid = event["request_id"]
            if kind == "bench_begin":
                demand(active is None and transactions[-1]["command"] == "bench 96" and rid not in completed,
                       "unexpected or duplicate benchmark begin")
                active = dict(request_id=rid, sample_count=0, ended=False)
            elif kind == "sample":
                demand(active is not None and active["request_id"] == rid and not active["ended"],
                       "sample occurred outside the active benchmark")
                _exact(event, "i", active["sample_count"], "raw sample order")
                active["sample_count"] += 1
            elif kind == "bench_end":
                demand(active is not None and active["request_id"] == rid and active["sample_count"] == 96,
                       "benchmark end lacks its 96 ordered samples")
                active["ended"] = True
                completed[rid] = active
                active = None
            else:
                demand(kind in STATUS_TYPES and active is None, "unexpected event during or between commands")
                if transactions[-1]["command"] == "bench 96":
                    demand(rid in completed, "post-bench status arrived before bench_end")
                statuses[rid].append(event)
                kinds = [row.get("type") for row in statuses[rid]]
                demand(len(kinds) <= 4 and len(kinds) == len(set(kinds)), "duplicate/oversized status quartet")
                if len(kinds) == 4:
                    demand(set(kinds) == STATUS_TYPES, "incomplete/noisy status quartet")
    demand(active is None and not pending.strip(), "raw log ended mid-benchmark or mid-line")
    demand(bool(transactions) and all(len(statuses[row["request_id"]]) == 4 for row in transactions),
           "raw log has a command without its full response")
    timed = [row for row in transactions if row["command"] == "bench 96"]
    demand(len(timed) == 3 and len(completed) == 3, "raw log does not contain exactly three complete fixed windows")
    return dict(transactions=transactions, timed_windows=len(timed), tx_during_window=0,
                correlated_status_quartets=len(statuses), samples=sum(row["sample_count"] for row in completed.values()))


def load_generic_link_class():
    demand(sha256(GENERIC_LINK_SOURCE) == GENERIC_LINK_SHA256,
           "reviewed generic serial transport source changed; re-review required")
    spec = importlib.util.spec_from_file_location("new_board_generic_uart_transport", GENERIC_LINK_SOURCE)
    demand(spec is not None and spec.loader is not None, "generic UART transport cannot be loaded")
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    exec(compile(GENERIC_LINK_SOURCE.read_bytes(), str(GENERIC_LINK_SOURCE), "exec"), module.__dict__)
    base = module.Link

    class NewBoardLink(base):
        timed_active = False

        def send(self, request_id: int, command: str) -> None:
            demand(not self.timed_active, "capture adapter forbids TX until timed window fully drains")
            wire = f"@{request_id} {command}\n".encode("ascii")
            self.log("tx", wire)
            written = self.port.write(wire)
            demand(written == len(wire), "short UART write; no retry")
            self.port.flush()

        def begin_timed(self, request_id: int) -> None:
            demand(not self.timed_active, "benchmark already active; no retry")
            self.send(request_id, "bench 96")
            self.timed_active = True

        def finish_timed(self) -> None:
            demand(self.timed_active, "no active benchmark to finish")
            self.timed_active = False

    return NewBoardLink


def _strict_status_query(link, request_id: int, command: str = "status") -> dict:
    start = len(link.records)
    link.send(request_id, command)

    def complete(records):
        rows = records[start:]
        demand(len(rows) <= 4, "status reply contains extra rows")
        demand(all(isinstance(row, dict) and row.get("type") in STATUS_TYPES and
                   type(row.get("request_id")) is int and row["request_id"] == request_id for row in rows),
               "status reply contains a noisy/uncorrelated row")
        if len(rows) == 4:
            demand({row["type"] for row in rows} == STATUS_TYPES, "status reply lacks exactly four unique types")
            return {row["type"]: row for row in rows}
        return None

    bundle = link.wait(complete, 15, "exactly correlated four-event status")
    demand(not link.buffer, "partial UART remained after status quartet")
    return bundle


def _timed_window(link, request_id: int) -> tuple[dict, list[dict], dict, dict]:
    start = len(link.records)
    link.begin_timed(request_id)

    def complete(records):
        rows = records[start:]
        demand(len(rows) <= 102, "timed reply exceeded begin + 96 samples + end + status quartet")
        demand(all(isinstance(row, dict) and row.get("type") in (TIMED_KINDS | STATUS_TYPES) and
                   type(row.get("request_id")) is int and row["request_id"] == request_id for row in rows),
               "unexpected, noisy or uncorrelated row in timed response")
        begins = [row for row in rows if row.get("type") == "bench_begin"]
        ends = [row for row in rows if row.get("type") == "bench_end"]
        if begins and ends and len(rows) == 102:
            demand(len(begins) == len(ends) == 1 and rows[0] is begins[0], "duplicate or misplaced timed boundary")
            end_index = rows.index(ends[0])
            demand(end_index == 97 and all(row.get("type") == "sample" for row in rows[1:end_index]),
                   "timed response does not contain 96 contiguous samples")
            status_rows = rows[end_index + 1:]
            demand(len(status_rows) == 4 and {row["type"] for row in status_rows} == STATUS_TYPES,
                   "post-end status quartet missing/duplicated")
            return begins[0], rows[1:end_index], ends[0], {row["type"]: row for row in status_rows}
        return None

    value = link.wait(complete, 240, "96-frame fixed-N1 benchmark and post-end status")
    demand(not link.buffer, "partial UART remained after timed window closure")
    link.finish_timed()
    return value


def _output_path(path: Path) -> Path:
    path = path.resolve()
    demand(path.is_relative_to(HERE), "capture output must remain beneath the new-board evidence folder")
    demand(not path.exists(), "capture output already exists; preserve it and choose a fresh directory")
    return path


def _capture_input_paths(package: dict, installation: dict, oracle_record: dict,
                         native_index: dict) -> tuple[Path, ...]:
    oracle_dir = Path(oracle_record["path"]).resolve().parent
    artifact_paths = [oracle_dir / row[field] for row in native_index.values()
                      for field in ("png", "rgb565le")]
    paths = {
        Path(__file__).resolve(),
        (HERE / "generate_oracles.py").resolve(),
        GENERIC_LINK_SOURCE.resolve(),
        NATIVE_EXE.resolve(),
        (Path(package["path"]) / "manifest.json").resolve(),
        (Path(package["path"]) / "firmware/firmware.bin").resolve(),
        Path(installation["path"]).resolve(),
        Path(oracle_record["path"]).resolve(),
        (oracle_dir / "native-commands.jsonl").resolve(),
        (ROOT / "tools/source_tree_fingerprint.py").resolve(),
        *(path.resolve() for path in artifact_paths),
    }
    demand(all(path.is_file() for path in paths), "prelaunch host freeze includes a missing file")
    return tuple(sorted(paths, key=lambda path: str(path).lower()))


def _snapshot_inputs(paths: tuple[Path, ...]) -> dict:
    entries = {}
    for path in paths:
        try:
            name = path.relative_to(ROOT).as_posix()
        except ValueError:
            name = str(path)
        stat = path.stat()
        entries[name] = dict(sha256=sha256(path), mtime_ns=stat.st_mtime_ns, bytes=stat.st_size)
    return entries


def _assert_frozen_inputs(paths: tuple[Path, ...], frozen: dict, stage: str) -> None:
    current = _snapshot_inputs(paths)
    demand(current == frozen, f"host capture inputs changed {stage}; refusing to proceed or publish")


def _atomic_json(path: Path, value: dict) -> None:
    temp = path.with_name("." + path.name + ".pending")
    with temp.open("w", encoding="utf-8", newline="\n") as stream:
        json.dump(value, stream, indent=2)
        stream.write("\n")
        stream.flush()
        os.fsync(stream.fileno())
    os.replace(temp, path)


def run_capture(package: dict, installation: dict, native: dict, native_index: dict,
                oracle_record: dict, output: Path, port: str, owner_confirmation: str) -> dict:
    demand(port == "COM28", "new-board capture is restricted to the verified COM28 intake")
    demand(owner_confirmation == OWNER_ACK, "sole-owner/no-TX acknowledgement is required")
    # Re-run every host admission immediately before creating the run folder or opening COM.
    fresh_package = load_package(Path(package["path"]))
    demand(fresh_package["manifest_sha256"] == package["manifest_sha256"] and
           fresh_package["image_sha256"] == package["image_sha256"],
           "package changed after initial CLI admission")
    fresh_installation = load_install_receipt(Path(installation["path"]), fresh_package)
    demand(fresh_installation == installation, "resident qualification receipt changed after CLI admission")
    fresh_native, fresh_index, fresh_oracle_record = load_native_manifest(Path(oracle_record["path"]), fresh_package)
    demand(fresh_oracle_record == oracle_record and fresh_native == native and fresh_index == native_index,
           "native endpoint evidence changed after CLI admission")
    output = _output_path(output)
    output.mkdir(parents=True, exist_ok=False)
    result = dict(schema=1, outcome="RUNNING", scope="New-board fixed-N1 serial benchmark; software hash only",
                  target=dict(mac=MAC, port=port, source_commit=SOURCE_COMMIT,
                              source_tree_sha256=SOURCE_TREE, image_sha256=APP_SHA256),
                  package={key: package[key] for key in ("path", "source_commit", "source_tree_sha256",
                                                         "image_sha256", "image_bytes", "manifest_sha256")},
                  installation=installation, native_oracles=oracle_record, cases=plan_cases(),
                  dtr=False, rts=False, samples_per_cohort=96, warmup_frames=30,
                  fixed_configuration=COMMON, output_path=str(output), started_utc=datetime.now(timezone.utc).isoformat(),
                  transactions=[], cohorts=[], recovery="One attempt only. No retry, reset, flash, or automatic restore.")
    results_path = output / "results.json"
    _atomic_json(results_path, result)
    link = None
    frozen_paths = _capture_input_paths(package, installation, oracle_record, native_index)
    frozen_inputs = _snapshot_inputs(frozen_paths)
    tree_before = current_firmware_fingerprint()
    demand(tree_before == (SOURCE_TREE, False), "firmware source fingerprint drifted before COM open")
    demand(frozen_inputs[str(Path(__file__).resolve().relative_to(ROOT).as_posix())]["sha256"] ==
           sha256(Path(__file__).resolve()), "capture source changed before COM open")
    result["prelaunch_host_freeze"] = frozen_inputs
    result["firmware_source_fingerprint_before"] = dict(tree=tree_before[0], dirty=tree_before[1])
    _atomic_json(results_path, result)
    request_id = 93000
    expected_state = {}
    previous = None
    try:
        # This is the only COM-opening call. The imported Link constructor sets DTR/RTS low before open.
        link_type = load_generic_link_class()
        _assert_frozen_inputs(frozen_paths, frozen_inputs, "after transport import and before COM open")
        link = link_type(port, output / "uart.jsonl")
        demand(link.port.dtr is False and link.port.rts is False, "DTR/RTS did not remain low")

        def query(command="status", changes=None):
            nonlocal request_id, previous
            tx = dict(request_id=request_id, command=command)
            result["transactions"].append(tx)
            _atomic_json(results_path, result)
            bundle = _strict_status_query(link, request_id, command)
            if changes:
                expected_state.update(changes)
            validate_bundle(bundle, package, expected=expected_state, request_id=request_id)
            if previous is not None:
                for field in ("telemetry_drops", "input_drops"):
                    demand(bundle["status"][field] == previous["status"][field],
                           "loss counter changed between idle commands: " + field)
            tx["bundle"] = bundle
            previous = bundle
            request_id += 1
            _atomic_json(results_path, result)
            return bundle

        result["initial_status"] = query()
        for command, changes in GLOBAL_COMMANDS:
            query(command, changes)

        for case in plan_cases():
            for command, changes in scene_configuration_commands(case):
                configured = query(command, changes)
            demand(configured["status"]["seed"] == case["seed"], "selected scene default seed differs from catalog")
            demand(configured["status"]["arena_used"] <= case["arena_bytes"], "scene exceeded reviewed arena bound")
            case["telemetry_drops_baseline"] = configured["status"]["telemetry_drops"]
            case["input_drops_baseline"] = configured["status"]["input_drops"]
            tx = dict(request_id=request_id, command="bench 96")
            result["transactions"].append(tx)
            _atomic_json(results_path, result)
            begin, samples, end, post = _timed_window(link, request_id)
            validate_bundle(configured, package, expected={**COMMON, **{key: case[key] for key in
                             ("scene", "preset", "palette", "seed")}})
            validate_bundle(post, package, expected={**COMMON, **{key: case[key] for key in
                             ("scene", "preset", "palette", "seed")}}, request_id=request_id)
            oracle = native_index[(case["scene"], case["preset"], case["palette"], case["seed"], 126)]
            details = dict(begin=begin, samples=samples, end=end, post_status=post,
                           configured_status=configured, case=case)
            summary = validate_timed(details, case, package, oracle)
            details["native_oracle"] = {field: oracle[field] for field in
                                        ("frame_hash", "state_hash", "rgb565le_sha256", "png_sha256")}
            details["summary"] = summary
            result["cohorts"].append(details)
            tx["outcome"] = "PASS_ENDPOINT_AND_CAPTURE"
            tx["frame_hash"] = end["frame_hash"]
            tx["state_hash"] = end["state_hash"]
            previous = post
            request_id += 1
            _atomic_json(results_path, result)
            print(f"[{len(result['cohorts'])}/{len(CASES)}] {case['scene']} p{case['preset']} "
                  f"N1 batch=1 p50={summary['interval_p50_us']} us", flush=True)
        result["final_status"] = previous
        result["outcome"] = "CAPTURED_AND_AUDITED_PENDING_FINAL_HASH"
    except BaseException as error:
        result.update(outcome="FAILED_NO_RETRY", error=f"{type(error).__name__}: {error}")
        raise
    finally:
        if link is not None:
            link.close()
        result["finished_utc"] = datetime.now(timezone.utc).isoformat()
        try:
            _assert_frozen_inputs(frozen_paths, frozen_inputs, "during capture")
            tree_after = current_firmware_fingerprint()
            demand(tree_after == tree_before, "firmware source fingerprint changed during capture")
            result["postrun_host_freeze"] = "PASS_UNCHANGED"
            result["firmware_source_fingerprint_after"] = dict(tree=tree_after[0], dirty=tree_after[1])
        except Exception as freeze_error:
            result["outcome"] = "FAILED_HOST_SOURCE_DRIFT"
            result["host_source_drift"] = f"{type(freeze_error).__name__}: {freeze_error}"
        uart_path = output / "uart.jsonl"
        if uart_path.is_file():
            result["raw_uart_sha256"] = sha256(uart_path)
            try:
                result["raw_uart_audit"] = audit_raw_uart(uart_path)
                expected_transactions = [{"request_id": row["request_id"], "command": row["command"]}
                                         for row in result["transactions"]]
                demand(result["raw_uart_audit"]["transactions"] == expected_transactions,
                       "raw UART transaction order differs from the saved capture plan")
            except Exception as error:
                result["outcome"] = "FAILED_RAW_UART_AUDIT"
                result["audit_error"] = f"{type(error).__name__}: {error}"
        result["host_adapter_sha256"] = sha256(Path(__file__).resolve())
        if result["outcome"] == "CAPTURED_AND_AUDITED_PENDING_FINAL_HASH":
            if result["raw_uart_audit"]["samples"] != len(CASES) * 96:
                result["outcome"] = "FAILED_RAW_UART_AUDIT"
                result["audit_error"] = "raw UART audit sample count differs from completed cohorts"
            else:
                result["outcome"] = "CAPTURED_AND_AUDITED"
        _atomic_json(results_path, result)
    demand(result.get("outcome") == "CAPTURED_AND_AUDITED", "capture did not close all physical and raw gates")
    return result


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=("plan", "capture"))
    parser.add_argument("--package", type=Path, default=PACKAGE_DIR)
    parser.add_argument("--install-receipt", type=Path, default=INSTALL_RECEIPT)
    parser.add_argument("--oracle-manifest", type=Path, default=HERE / "native-oracles-002/manifest.json")
    parser.add_argument("--output", type=Path)
    parser.add_argument("--port", choices=("COM28",), default="COM28")
    parser.add_argument("--owner-confirmation")
    args = parser.parse_args(argv)
    package = load_package(args.package)
    installation = load_install_receipt(args.install_receipt, package)
    native, native_index, oracle_record = load_native_manifest(args.oracle_manifest, package)
    demand(native.get("installation_receipt") == installation,
           "native endpoint oracle was prepared from a different resident qualification receipt")
    if args.command == "plan":
        print(json.dumps(plan_document(package, installation, oracle_record), indent=2))
        return 0
    if args.output is None:
        parser.error("capture requires --output pointing to a fresh directory under this evidence folder")
    if args.owner_confirmation != OWNER_ACK:
        parser.error("capture requires --owner-confirmation " + OWNER_ACK)
    run_capture(package, installation, native, native_index, oracle_record,
                args.output, args.port, args.owner_confirmation)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
