"""Offline-first fixed-N1 A/B capture for the exact Radiance app packages.

`plan` validates both app-only images and native RGB565/state oracles without
importing pyserial or creating a COM link. Hardware capture requires an exact
profile-specific retained install receipt plus the explicit COM28 owner token.
"""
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
import subprocess
import sys
import time
import zipfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
SOURCE_ROOT = Path(r"C:\cyd-diviner\_radiance-exact-hotpath-20261208-001")
SOURCE_ARCHIVE = HERE / "candidate-source/source-0b630a1f5b36.zip"
SOURCE_PATCH = HERE / "candidate-source/patch-244194ff-to-0b630a1f5b36.patch"
SOURCE_CAPSULE = HERE / "candidate-source/build-capsule.json"
NATIVE_DIR = HERE / "native-oracles-001"
NATIVE_MANIFEST = NATIVE_DIR / "manifest.json"
NATIVE_EXE = SOURCE_ROOT / "out/radiance-exact-hotpath-001/native-final-fingerprint/Release/visions.exe"
GENERIC_LINK_SOURCE = ROOT / "experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/capture_scene_matrix.py"
BASELINE_CAPTURE_SOURCE = ROOT / "experiments/voxel-worlds-003/evidence/new-board-baseline-20261208-001/capture.py"
BASELINE_BENCH_SCHEMA = ROOT / "experiments/voxel-worlds-003/evidence/new-board-baseline-20261208-001/source244-bench-schema-001.json"
A1_INSTALL_RECEIPT_FIXTURE = HERE / "installer-return-001/receipts/baseline-a1-001/receipt.json"
FAILED_SETUP_RESULTS_FIXTURE = HERE / "stellar-baseline-a1-001/results.json"
FAILED_SETUP_UART_FIXTURE = HERE / "stellar-baseline-a1-001/uart.jsonl"
GENERIC_LINK_SHA256 = "638a74c81ffbd32c6a725df80a2334e038b8b813f0f53af33b0775fa47d7d666"
BASELINE_CAPTURE_SHA256 = "c15a804151c35379150b2f5c73a1c719a321dec8c3233a7b59a1634cc0e223ff"
BASELINE_BENCH_SCHEMA_SHA256 = "f3b2a97cb134410c7ffe43b4153601863103ec8be71a93752f37049fe568915d"

MAC = "b4:a6:4a:7a:fd:a8"
SOURCE_COMMIT = "0b630a1f5b3614f489b61b36ed2f841cf809f811"
SOURCE_TREE = "9b46c1921c5095f39b24d4eac64d9616be8eb378627faf84434e07327aafc185"
NATIVE_EXE_SHA256 = "bea0bc79c52bad1f9b550e4b49cd4bbf321677c73a90cb6c4911692919142d2b"
SLOT_BYTES = 0x180000
APP0 = 0x10000
APP1 = 0x190000
VALID = 2
ARENA_CAPACITY = 101376
SAMPLES = 96
WARMUP_FRAMES = 30
APP_STEP_END = 126
OWNER_ACK = "SOLE_COM28_OWNER_B4A64A7AFDA8_NO_TX_DURING_BENCH"

STATUS_ORDER = ("status", "touch_status", "resource_status", "ota_status")
STATUS_TYPES = set(STATUS_ORDER)
TX_LINE = re.compile(rb"@([1-9][0-9]*) ([ -~]+)\n\Z")
HEX16 = re.compile(r"[0-9a-f]{16}\Z")
HEX64 = re.compile(r"[0-9a-f]{64}\Z")

HARDWARE = dict(mac=MAC, board="ESP32-2432S028R-ILI9341", chip="ESP32-D0WD-V3", cores=2,
                cpu_mhz=240, flash_hz=40000000, flash_bytes=4194304, psram_bytes=0,
                lcd_hz=40000000, width=320, height=240, rotation=5)
COMMON_STATUS = dict(model="default", x=0.5, y=0.5, horizon_override_row=-1,
                     hud=False, damage=False, paused=False, cap_fps=0, strip_rows=16,
                     parallel=True, compute=True, transport="window", prepare_before_wait=True,
                     batch_updates=True, bench_steps=1)
# `bench_begin` has no paused field; `paused` belongs only to ordinary status.
BENCH_CONTEXT = dict(model="default", x=0.5, y=0.5, horizon_override_row=-1,
                     hud=False, damage=False, cap_fps=0, strip_rows=16, parallel=True,
                     compute=True, transport="window", prepare_before_wait=True,
                     batch_updates=True, bench_steps=1)

PROFILES = {
    "baseline": dict(
        package_dir=HERE / "packages/baseline", environment="cyd-serial-ota-pr-scenes-028-036",
        image_sha256="0a872f7e9834570918f663c272db0e4345fa6d390e96758b81a15217faea6f06",
        image_bytes=986112, arena_bytes=99328, exact_defines=()),
    "combined": dict(
        package_dir=HERE / "packages/combined", environment="cyd-serial-ota-pr-scenes-radexact-combined",
        image_sha256="2203c13334caeb5328282ed577c32ba798d5d1550c914b6d849f0e00f121e27d",
        image_bytes=986816, arena_bytes=99584,
        exact_defines=("-DVISIONS_RADIANCE_EXACT_HOTPATH=1", "-DVISIONS_RADIANCE_EXACT_RECONSTRUCT_MAP=1")),
}

FAMILIES = (
    ("radiance-polar", 1380009040),
    ("radiance-nebula", 1380009038),
    ("radiance-expeditions", 1380009029),
)
CASES = tuple(dict(scene=scene, preset=preset, palette=2, seed=seed, steps=APP_STEP_END,
                   name=f"{scene} p{preset}")
              for scene, seed in FAMILIES for preset in range(3))
CASE_BY_KEY = {(case["scene"], case["preset"], case["palette"], case["seed"], case["steps"]): case
               for case in CASES}
STELLAR = CASE_BY_KEY[("radiance-nebula", 2, 2, 1380009038, APP_STEP_END)]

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
SAMPLE_INTEGER_FIELDS = (
    "steps", "interval_us", "heap_free", "largest_block", "sim_us", "raster_us", "compose_us",
    "submit_us", "wait_us", "present_us", "main_render_us", "worker_render_us", "join_us",
    "service_gap_us", "service_us", "compare_us", "transfer_ownership_us", "completion_observed_us",
    "prepare_us", "generated_pixels", "transmitted_pixels", "submissions", "skipped_tiles",
)


def demand(condition: bool, message: str) -> None:
    if not condition:
        raise ValueError(message)


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def sha256(path: Path) -> str:
    return sha256_bytes(path.read_bytes())


def fnv64(data: bytes) -> str:
    value = 14695981039346656037
    for byte in data:
        value = ((value ^ byte) * 1099511628211) & 0xFFFFFFFFFFFFFFFF
    return f"{value:016x}"


def _reject_duplicate_pairs(pairs: list[tuple[str, object]]) -> dict:
    value = {}
    for key, item in pairs:
        demand(key not in value, "duplicate JSON key: " + key)
        value[key] = item
    return value


def load_json(path: Path) -> dict:
    value = json.loads(path.read_text(encoding="utf-8"), object_pairs_hook=_reject_duplicate_pairs)
    demand(type(value) is dict, f"JSON object required: {path}")
    return value


def _exact(obj: dict, field: str, value, label: str = "context") -> None:
    demand(type(obj.get(field)) is type(value) and obj[field] == value,
           f"{label} mismatch: {field}={obj.get(field)!r}, expected {value!r}")


def _integer(obj: dict, field: str, *, minimum: int = 0, label: str = "metric") -> int:
    value = obj.get(field)
    demand(type(value) is int and value >= minimum, f"{label} must be an integer >= {minimum}: {field}")
    return value


def current_firmware_fingerprint() -> tuple[str, str, bool]:
    helper = SOURCE_ROOT / "tools/source_tree_fingerprint.py"
    spec = importlib.util.spec_from_file_location("radiance_exact_source_fingerprint", helper)
    demand(spec is not None and spec.loader is not None, "candidate source fingerprint helper is unavailable")
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    exec(compile(helper.read_bytes(), str(helper), "exec"), module.__dict__)
    commit = subprocess.check_output(["git", "-C", str(SOURCE_ROOT), "rev-parse", "HEAD"], text=True).strip().lower()
    return commit, module.source_tree_sha256(SOURCE_ROOT), module.source_tree_dirty(SOURCE_ROOT)


def validate_source_identity() -> None:
    demand(current_firmware_fingerprint() == (SOURCE_COMMIT, SOURCE_TREE, False),
           "candidate source checkout is not the pinned clean R0b630a1 tree")
    demand(SOURCE_ROOT.is_dir() and NATIVE_EXE.is_file() and sha256(NATIVE_EXE) == NATIVE_EXE_SHA256,
           "fingerprinted native executable differs")
    marker = f"VISIONS_BUILD:{SOURCE_COMMIT[:12]}:clean:{SOURCE_TREE}".encode("ascii")
    demand(marker in NATIVE_EXE.read_bytes(), "native evaluator lacks the exact clean source/tree marker")


def load_package(profile: str) -> dict:
    demand(profile in PROFILES, "profile must be baseline or combined")
    spec = PROFILES[profile]
    path = spec["package_dir"].resolve()
    manifest_path = path / "manifest.json"
    manifest = load_json(manifest_path)
    demand(manifest.get("schema") == 1 and manifest.get("package_type") == "resident-serial-ota-app-only",
           "resident app-only manifest required")
    demand(manifest.get("status") == "HOLD_BUILD_EVIDENCE_ONLY" and manifest.get("qualification_fault") is False,
           "package is not a normal unqualified build-evidence image")
    demand((manifest.get("source_commit"), manifest.get("source_tree_sha256"), manifest.get("source_dirty")) ==
           (SOURCE_COMMIT, SOURCE_TREE, False), "package source/tree/dirty identity differs")
    demand(manifest.get("target_mac") == MAC, "package is not bound to the new board MAC")
    hardware = manifest.get("hardware", {})
    demand((hardware.get("board"), hardware.get("chip"), hardware.get("flash_bytes"), hardware.get("requires_psram")) ==
           ("ESP32-2432S028R", "ESP32", 4194304, False), "package board contract differs")
    demand(manifest.get("ota_slot_bytes") == SLOT_BYTES and
           manifest.get("installation_images") == [{"offset": APP0, "file": "firmware/firmware.bin"}],
           "package is not a resident app-only image at the expected slot size")
    build = manifest.get("build", {})
    demand((build.get("environment"), build.get("optimization"), build.get("dependency_optimization")) ==
           (spec["environment"], "O3", "O2"), "profile build environment or optimization differs")
    demand(build.get("physical_qualification") is False, "package metadata claims physical qualification")
    flags = build.get("resolved_build_flags", [])
    common_flags = ("-DVISIONS_PR_SCENES_028_036=1", "-DVISIONS_STORMGLASS_LMN_EXPERIMENT=1",
                    "-DVISIONS_AMBER003_EXPERIMENT=1", "-DVISIONS_AMBER003_BOOT_SELF_TEST=1")
    demand(all(flag in flags for flag in common_flags), "package is missing the frozen feature catalog")
    for define in ("-DVISIONS_RADIANCE_EXACT_HOTPATH=1", "-DVISIONS_RADIANCE_EXACT_RECONSTRUCT_MAP=1"):
        demand((define in flags) == (define in spec["exact_defines"]), "Radiance compile-time profile define differs: " + define)
    demand(build.get("resolved_build_src_flags") == ["-O3"], "firmware source O3 build flag differs")
    demand(build.get("toolchain") == "xtensa-esp32 8.4.0+2021r2-patch5" and
           build.get("platform") == "espressif32 7.1.3", "target compiler/platform metadata differs")
    image_path = path / "firmware/firmware.bin"
    file_entry = manifest.get("files", {}).get("firmware/firmware.bin", {})
    demand(image_path.is_file() and image_path.stat().st_size == spec["image_bytes"] and
           sha256(image_path) == spec["image_sha256"] and
           file_entry.get("bytes") == spec["image_bytes"] and file_entry.get("sha256") == spec["image_sha256"],
           "profile application size/hash differs")
    marker = f"VISIONS_BUILD:{SOURCE_COMMIT[:12]}:clean:{SOURCE_TREE}".encode("ascii")
    image = image_path.read_bytes()
    demand(image[:1] == b"\xe9" and marker in image, "ESP image header or clean source/tree marker differs")
    validate_source_identity()
    return dict(profile=profile, path=str(path), source_commit=SOURCE_COMMIT, source_tree_sha256=SOURCE_TREE,
                source_dirty=False, image_sha256=spec["image_sha256"], image_bytes=spec["image_bytes"],
                manifest_sha256=sha256(manifest_path), manifest_path=str(manifest_path), manifest=manifest,
                environment=spec["environment"], arena_bytes=spec["arena_bytes"],
                exact_defines=list(spec["exact_defines"]), build_flags=flags)


def _validate_receipt_snapshot(snapshot: dict, package: dict, label: str) -> dict:
    demand(type(snapshot) is dict, f"{label} must be an object")
    status, ota = snapshot.get("status"), snapshot.get("ota_status")
    demand(type(status) is dict and type(ota) is dict, f"{label} needs status and ota_status snapshots")
    for field, value in HARDWARE.items():
        _exact(status, field, value, label + " hardware")
    for field, value in (("source", SOURCE_COMMIT[:12]), ("source_dirty", False),
                         ("build_identity", f"VISIONS_BUILD:{SOURCE_COMMIT[:12]}:clean:{SOURCE_TREE}"),
                         ("ready", True), ("failure", ""), ("touch_ready", True)):
        _exact(status, field, value, label + " application")
    for field, value in (("source_commit", SOURCE_COMMIT), ("source_tree_sha256", SOURCE_TREE),
                         ("image_state", VALID), ("state_result", 0), ("qualification_reject", False),
                         ("slot_bytes", SLOT_BYTES)):
        _exact(ota, field, value, label + " OTA")
    running, selected, inactive = (ota.get(k) for k in ("running_offset", "selected_offset", "inactive_offset"))
    demand(running in (APP0, APP1) and selected == running and inactive in (APP0, APP1) and inactive != running,
           f"{label} must show the selected running VALID OTA slot")
    _exact(status, "arena_capacity", ARENA_CAPACITY, label + " arena capacity")
    # The package SHA is tied through the installation receipt; it is not exposed by runtime telemetry.
    demand(package["image_sha256"] in (PROFILES["baseline"]["image_sha256"], PROFILES["combined"]["image_sha256"]),
           "profile image hash is not one of the admitted app-only packages")
    return {"running_offset": running, "selected_offset": selected, "inactive_offset": inactive,
            "image_state": VALID, "source_commit": SOURCE_COMMIT, "source_tree_sha256": SOURCE_TREE}


def load_install_receipt(path: Path | None, package: dict) -> dict:
    demand(path is not None, "capture requires --install-receipt for the selected profile")
    path = path.resolve()
    demand(path.is_file(), "retained install receipt does not exist")
    receipt = load_json(path)
    demand(receipt.get("outcome") == "PASS" and receipt.get("expected_mac") == MAC and
           receipt.get("port") == "COM28" and receipt.get("dtr") is False and receipt.get("rts") is False,
           "fresh normal-update install receipt for the new board is required")
    good = receipt.get("baseline_good_package", {})
    expected = (str(Path(package["path"]).resolve()), SOURCE_COMMIT, SOURCE_TREE, False,
                package["image_sha256"], package["image_bytes"])
    observed = (good.get("path"), good.get("source_commit"), good.get("source_tree_sha256"),
                good.get("source_dirty"), good.get("image_sha256"), good.get("image_bytes"))
    demand(observed == expected, "install receipt is stale or bound to the other app profile")
    if "manifest_sha256" in good:
        _exact(good, "manifest_sha256", package["manifest_sha256"], "install receipt package manifest")
    cases = receipt.get("cases", [])
    accepted = [case for case in cases if case.get("self_test_event", {}).get("pass") is True and case.get("snapshot_after")]
    demand(accepted, "retained first-frame self-test PASS is missing from the install receipt")
    last = receipt.get("last_valid_snapshot") or accepted[-1]["snapshot_after"]
    slot = _validate_receipt_snapshot(last, package, "retained install snapshot")
    finished = receipt.get("finished_utc")
    demand(type(finished) is str, "install receipt must retain its completion timestamp")
    try:
        finished_time = datetime.fromisoformat(finished.replace("Z", "+00:00"))
    except ValueError as error:
        raise ValueError("install receipt completion timestamp is malformed") from error
    demand(finished_time.tzinfo is not None, "install receipt completion timestamp needs a timezone")
    image_path = Path(package["path"]) / "firmware/firmware.bin"
    staged_image_time = datetime.fromtimestamp(image_path.stat().st_mtime, timezone.utc)
    demand(path.stat().st_mtime_ns >= image_path.stat().st_mtime_ns and
           finished_time.astimezone(timezone.utc) >= staged_image_time,
           "install receipt predates the staged profile app image")
    return dict(path=str(path), sha256=sha256(path), outcome="PASS", profile=package["profile"],
                image_sha256=package["image_sha256"], source_tree_sha256=SOURCE_TREE,
                finished_utc=finished, installation_snapshot=slot)


def expected_native_keys() -> set[tuple]:
    return {(case["scene"], case["preset"], case["palette"], case["seed"], APP_STEP_END) for case in CASES}


def _native_key(row: dict) -> tuple:
    demand(type(row) is dict, "native endpoint row must be an object")
    for field in ("scene",):
        demand(type(row.get(field)) is str and row[field], "native scene key is malformed")
    for field in ("preset", "palette", "seed", "steps"):
        demand(type(row.get(field)) is int and row[field] >= 0, "native key is not a nonnegative integer: " + field)
    return tuple(row[field] for field in ("scene", "preset", "palette", "seed", "steps"))


def load_native_manifest() -> tuple[dict, dict, dict]:
    path = NATIVE_MANIFEST.resolve()
    manifest = load_json(path)
    demand(manifest.get("schema") == 1 and manifest.get("outcome") == "PASS" and
           manifest.get("scope") == "NATIVE HOST RGB565/STATE ORACLES; not LCD/optical/FPS",
           "native oracle manifest scope/outcome differs")
    demand((manifest.get("source_commit"), manifest.get("source_tree_sha256"), manifest.get("source_dirty")) ==
           (SOURCE_COMMIT, SOURCE_TREE, False), "native oracle source/tree/dirty identity differs")
    demand(manifest.get("native_executable") == str(NATIVE_EXE) and
           manifest.get("native_executable_sha256") == NATIVE_EXE_SHA256 and sha256(NATIVE_EXE) == NATIVE_EXE_SHA256,
           "native oracle executable path/hash differs")
    demand(manifest.get("native_features") == "PR-scenes ON, HOTPATH ON, RECONSTRUCT_MAP ON; other optional catalog lanes OFF" and
           manifest.get("actual_feature_catalog_is_target_identical") is False,
           "native feature provenance or catalog caveat differs")
    demand((manifest.get("warmup_frames"), manifest.get("samples"), manifest.get("endpoint_app_steps")) ==
           (WARMUP_FRAMES, SAMPLES, APP_STEP_END), "native workload profile differs")
    commands_path = NATIVE_DIR / "native-commands.jsonl"
    command_rows = [json.loads(line, object_pairs_hook=_reject_duplicate_pairs)
                    for line in commands_path.read_text(encoding="utf-8").splitlines()]
    demand(len(command_rows) == 18, "native provenance must include compute 0/1 for each of nine endpoints")
    command_index = {}
    for row in command_rows:
        command = row.get("command")
        output = row.get("stdout")
        demand(type(command) is list and type(output) is dict, "native command record schema differs")
        compute = next((int(command[i + 1]) for i, value in enumerate(command[:-1]) if value == "--compute"), None)
        key = (output.get("scene"), output.get("preset"), output.get("palette"), output.get("seed"), output.get("steps"))
        demand(compute in (0, 1), "native command is missing its explicit compute mode")
        demand(key in expected_native_keys() and (key, compute) not in command_index, "unexpected/duplicate native command")
        command_index[(key, compute)] = output
    demand(len(command_index) == 18, "native compute command matrix is incomplete")
    for key in expected_native_keys():
        zero, one = command_index[(key, 0)], command_index[(key, 1)]
        demand((zero.get("frame_hash"), zero.get("state_hash")) == (one.get("frame_hash"), one.get("state_hash")),
               "native compute0/1 parity differs")
    records = manifest.get("records", [])
    demand(type(records) is list and len(records) == 9, "native oracle manifest must contain exactly nine endpoints")
    index = {}
    for row in records:
        key = _native_key(row)
        demand(key in expected_native_keys() and key not in index, "unexpected or duplicate native oracle endpoint")
        _exact(row, "arena_bytes", 99584, "native candidate arena")
        _exact(row, "compute_modes", [0, 1], "native compute modes")
        for field in ("frame_hash", "state_hash"):
            demand(type(row.get(field)) is str and HEX16.fullmatch(row[field]), "malformed native " + field)
        for field in ("rgb565le", "png"):
            demand(type(row.get(field)) is str and Path(row[field]).name == row[field], "native path escapes oracle folder")
        raw_path, png_path = NATIVE_DIR / row["rgb565le"], NATIVE_DIR / row["png"]
        demand(raw_path.resolve().parent == NATIVE_DIR.resolve() and png_path.resolve().parent == NATIVE_DIR.resolve(),
               "native preview/raw image path escapes oracle folder")
        pixels = raw_path.read_bytes()
        demand(len(pixels) == 320 * 240 * 2 and sha256(raw_path) == row.get("rgb565le_sha256") and
               fnv64(pixels) == row["frame_hash"], "native RGB565 endpoint file/hash differs")
        demand(sha256(png_path) == row.get("png_sha256"), "native preview PNG hash differs")
        demand((row["frame_hash"], row["state_hash"]) ==
               (command_index[(key, 1)]["frame_hash"], command_index[(key, 1)]["state_hash"]),
               "native endpoint manifest disagrees with retained command output")
        index[key] = row
    demand(set(index) == expected_native_keys(), "native oracle matrix does not cover all 9 Radiance cases")
    record = dict(path=str(path), sha256=sha256(path), commands_path=str(commands_path),
                  commands_sha256=sha256(commands_path), native_executable_sha256=NATIVE_EXE_SHA256,
                  endpoint_count=len(records), feature_catalog_exact=False)
    return manifest, index, record


def cases_for(mode: str, profile: str) -> list[dict]:
    demand(mode in ("stellar-once", "stellar-repeat", "matrix"), "mode must be stellar-once, stellar-repeat, or matrix")
    spec = PROFILES[profile]
    if mode == "stellar-once":
        entries = [(STELLAR, 1)]
    elif mode == "stellar-repeat":
        entries = [(STELLAR, n) for n in range(1, 4)]
    else:
        entries = [(case, 1) for case in CASES]
    return [dict(case, profile=profile, cohort_ordinal=i, repeat=repeat,
                 samples=SAMPLES, warmup_frames=WARMUP_FRAMES, arena_bytes=spec["arena_bytes"],
                 **COMMON_STATUS) for i, (case, repeat) in enumerate(entries)]


def plan_document(profile: str | None = None, mode: str | None = None) -> dict:
    demand(sha256(GENERIC_LINK_SOURCE) == GENERIC_LINK_SHA256,
           "pinned generic UART transport changed; review before preparing a capture")
    demand(sha256(BASELINE_CAPTURE_SOURCE) == BASELINE_CAPTURE_SHA256,
           "frozen baseline capture reference changed")
    demand(sha256(BASELINE_BENCH_SCHEMA) == BASELINE_BENCH_SCHEMA_SHA256,
           "frozen source-244 bench-schema fixture changed")
    profiles = [load_package(profile)] if profile else [load_package(name) for name in ("baseline", "combined")]
    native, _, native_record = load_native_manifest()
    profiles_plan = []
    for package in profiles:
        modes = (mode,) if mode else ("stellar-once", "stellar-repeat", "matrix")
        profiles_plan.append({"profile": package["profile"], "package": {key: package[key] for key in
                              ("path", "environment", "source_commit", "source_tree_sha256", "image_sha256",
                               "image_bytes", "manifest_sha256", "arena_bytes", "exact_defines")},
                             "modes": [{"mode": item, "cases": cases_for(item, package["profile"])} for item in modes]})
    return dict(
        schema=1, scope="OFFLINE PLAN; app/package/native checks only; no pyserial import or COM link",
        target={"port": "COM28", **HARDWARE}, source={"source_root": str(SOURCE_ROOT),
        "commit": SOURCE_COMMIT, "tree": SOURCE_TREE, "dirty": False,
        "focused_archive": {"path": str(SOURCE_ARCHIVE), "sha256": sha256(SOURCE_ARCHIVE)},
        "patch": {"path": str(SOURCE_PATCH), "sha256": sha256(SOURCE_PATCH)},
        "build_capsule_sha256": sha256(SOURCE_CAPSULE)},
        profiles=profiles_plan, native_oracles={**native_record, "native_features": native.get("native_features"),
        "actual_feature_catalog_is_target_identical": False},
        capture_inputs={
            "adapter": {"path": str(Path(__file__).resolve()), "sha256": sha256(Path(__file__).resolve())},
            "synthetic_tests": {"path": str(Path(__file__).resolve().parent / "test_capture.py"),
                                "sha256": sha256(Path(__file__).resolve().parent / "test_capture.py")},
            "generic_uart_link": {"path": str(GENERIC_LINK_SOURCE.resolve()), "sha256": sha256(GENERIC_LINK_SOURCE)},
            "baseline_capture_reference": {"path": str(BASELINE_CAPTURE_SOURCE.resolve()),
                                            "sha256": sha256(BASELINE_CAPTURE_SOURCE)},
            "source244_bench_schema": {"path": str(BASELINE_BENCH_SCHEMA.resolve()),
                                       "sha256": sha256(BASELINE_BENCH_SCHEMA)},
            "initial_live_slot_fixture": {"path": str(A1_INSTALL_RECEIPT_FIXTURE.resolve()),
                                           "sha256": sha256(A1_INSTALL_RECEIPT_FIXTURE)},
            "actual_failed_setup_results": {"path": str(FAILED_SETUP_RESULTS_FIXTURE.resolve()),
                                            "sha256": sha256(FAILED_SETUP_RESULTS_FIXTURE)},
            "actual_failed_setup_uart": {"path": str(FAILED_SETUP_UART_FIXTURE.resolve()),
                                         "sha256": sha256(FAILED_SETUP_UART_FIXTURE)},
            "oracle_generator": {"path": str((HERE / "generate_oracles.py").resolve()),
                                 "sha256": sha256(HERE / "generate_oracles.py")},
        },
        install_receipt_requirement="plan does not require an install receipt; capture requires a fresh retained PASS receipt matching the selected profile's exact app SHA/source/tree and a live VALID selected slot",
        abba_sequence=["baseline", "combined", "combined", "baseline"],
        first_gate=["baseline stellar-once", "combined stellar-once"],
        bounded_followups=["stellar-repeat (3 Stellar Estuary windows per installed profile)",
                           "matrix (9 family/preset windows per installed profile)"],
        owner_confirmation=OWNER_ACK, dtr=False, rts=False,
        global_commands=[command for command, _ in GLOBAL_COMMANDS],
        bench_context=BENCH_CONTEXT,
        bench_begin_excludes=["paused: status-only field; no unsupported model command is sent"],
        timed_contract={"warmup_frames": WARMUP_FRAMES, "samples": SAMPLES, "app_step_end": APP_STEP_END,
                        "per_frame_steps": 1, "native_320x240": True, "full_window_transport": True,
                        "compute": True, "parallel": True, "strip_rows": 16, "HUD": False, "cap_fps": 0},
        limits=["one profile-bound retained install receipt required before COM open",
                "read-only first status gates MAC/source/tree/VALID slot; no flash/reset/BOOT/ROM-loader command",
                "no UART TX during a 30+96 fixed-N1 timed window", "one attempt; no retry or automatic restore",
                "native RGB565/state hashes verify software output, not panel pixels or optical quality",
                "device intervals are firmware timing, not optical FPS", "native catalog has unrelated optional lanes off"])


def validate_bundle(bundle: dict, package: dict, expected: dict | None = None,
                    request_id: int | None = None, strict_profile: bool = True) -> dict:
    demand(type(bundle) is dict and set(bundle) == STATUS_TYPES, "complete four-event status bundle required")
    rows = [bundle[kind] for kind in STATUS_ORDER]
    demand([row.get("type") for row in rows] == list(STATUS_ORDER), "status quartet event order differs")
    status, touch, resource, ota = rows
    rid = status.get("request_id") if request_id is None else request_id
    demand(type(rid) is int and rid > 0, "positive status request ID required")
    for row in rows:
        _exact(row, "request_id", rid, "status correlation")
    for field, value in HARDWARE.items():
        _exact(status, field, value, "hardware")
    for field, value in (("schema", 1), ("source", SOURCE_COMMIT[:12]), ("source_dirty", False),
                         ("build_identity", f"VISIONS_BUILD:{SOURCE_COMMIT[:12]}:clean:{SOURCE_TREE}"),
                         ("ready", True), ("failure", ""), ("touch_ready", True)):
        _exact(status, field, value, "live application identity")
    _exact(ota, "source_commit", SOURCE_COMMIT, "OTA source commit")
    _exact(ota, "source_tree_sha256", SOURCE_TREE, "OTA source tree")
    for field, value in (("image_state", VALID), ("state_result", 0), ("qualification_reject", False),
                         ("slot_bytes", SLOT_BYTES)):
        _exact(ota, field, value, "OTA validity")
    running, selected, inactive = (ota.get(key) for key in ("running_offset", "selected_offset", "inactive_offset"))
    demand(running in (APP0, APP1) and selected == running and inactive in (APP0, APP1) and inactive != running,
           "running image is not the selected VALID OTA slot")
    _exact(status, "arena_capacity", ARENA_CAPACITY, "status arena capacity")
    _integer(status, "arena_used", label="status arena use")
    cpu_ticks = status.get("cpu_ticks")
    demand(type(cpu_ticks) is list and len(cpu_ticks) == 4 and
           all(type(value) is int and value >= 0 for value in cpu_ticks), "CPU telemetry vector malformed")
    for field in ("step", "seed", "preset", "palette", "heap_free", "heap_min", "largest_block",
                  "input_drops", "telemetry_drops", "dropped_steps", "clamped_simulation_us",
                  "loop_stack_hwm_bytes", "worker_stack_hwm_bytes"):
        _integer(status, field, label="status field")
    demand(status["heap_free"] > 0 and status["largest_block"] > 0, "live internal memory observation is invalid")
    _exact(touch, "type", "touch_status")
    _exact(touch, "input_drops", status["input_drops"], "touch/status input-drop parity")
    _exact(resource, "type", "resource_status")
    _exact(resource, "scene", status.get("scene"), "resource/status scene correlation")
    _exact(resource, "uart_driver_tx_bytes", 0, "UART TX queue telemetry")
    strip_heap = resource.get("strip_heap_bytes")
    demand(type(strip_heap) is list and strip_heap == [10240, 10240], "two 16-row strip allocations differ")
    _exact(touch, "scope", "software-interactive-lifetime; physical-contact-latency-NOT-RUN", "touch scope")
    _exact(resource, "compute_supported", True, "scene parallel capability")
    _exact(status, "strip_bytes", 20480, "status strip buffer bytes")
    if expected:
        for field, value in expected.items():
            _exact(status, field, value, "expected scene/configuration")
    if strict_profile and expected is not None and expected.get("scene") in {family for family, _ in FAMILIES}:
        _exact(status, "arena_used", package["arena_bytes"], "profile scene arena use")
    return bundle


def validate_live_install_slot(bundle: dict, installation: dict, package: dict) -> None:
    """Tie the live read-only status to the retained profile-specific install receipt."""
    status = bundle.get("status")
    ota = bundle.get("ota_status")
    snapshot = installation.get("installation_snapshot")
    demand(type(status) is dict and type(ota) is dict and type(snapshot) is dict,
           "live install comparison requires status, ota_status and retained install snapshot")
    expected_offset = snapshot.get("running_offset")
    _exact(ota, "running_offset", expected_offset, "live running slot vs retained install receipt")
    _exact(ota, "selected_offset", expected_offset, "live selected slot vs retained install receipt")
    # Boot and prior auditions may show another family (normally Amber003).
    # The profile-specific arena is checked after selecting Radiance, below.


def validate_timed(cohort: dict, case: dict, package: dict, oracle: dict) -> dict:
    begin, end, samples = cohort["begin"], cohort["end"], cohort["samples"]
    rid = begin.get("request_id")
    demand(type(rid) is int and rid > 0, "benchmark request ID invalid")
    expected_begin = dict(type="bench_begin", request_id=rid, scene=case["scene"], preset=case["preset"],
                          palette=case["palette"], seed=case["seed"], source=SOURCE_COMMIT[:12],
                          samples=SAMPLES, warmup=WARMUP_FRAMES, simulation="one-fixed-step-per-present",
                          dt=0.016666667, steps_per_present=1, **BENCH_CONTEXT)
    for field, value in expected_begin.items():
        _exact(begin, field, value, "benchmark begin context")
    _exact(end, "type", "bench_end", "benchmark end")
    _exact(end, "request_id", rid, "benchmark end request ID")
    demand(len(samples) == SAMPLES and end.get("samples") == SAMPLES, "exactly 96 indexed samples required")
    _exact(end, "external_commands", 0, "timed-window external commands")
    _exact(end, "telemetry_drops", cohort["configured_status"]["status"]["telemetry_drops"],
           "timed telemetry-drop count")
    _exact(end, "frame_hash_scope", "post-window-software-raster", "software endpoint hash scope")
    for field in ("frame_hash", "state_hash"):
        demand(type(end.get(field)) is str and HEX16.fullmatch(end[field]), "malformed target endpoint " + field)
        _exact(end, field, oracle[field], "native endpoint oracle")
    for field, value in (("batch_updates", True), ("bench_steps", 1), ("steps_per_present", 1),
                         ("app_step_end", APP_STEP_END)):
        _exact(end, field, value, "fixed N1 benchmark end")
    _exact(end, "samples", SAMPLES, "benchmark sample count")
    cpu_begin, cpu_end = end.get("cpu_begin"), end.get("cpu_end")
    demand(type(cpu_begin) is list and type(cpu_end) is list and len(cpu_begin) == len(cpu_end) == 4 and
           all(type(v) is int and v >= 0 for v in cpu_begin + cpu_end), "CPU tick vectors malformed")
    for index, row in enumerate(samples):
        _exact(row, "request_id", rid, "sample correlation")
        _exact(row, "type", "sample")
        _exact(row, "i", index, "sample order")
        for field in SAMPLE_INTEGER_FIELDS:
            _integer(row, field, label="sample metric")
        demand(row["steps"] == 1 and row["interval_us"] > 0 and row["heap_free"] > 0 and
               row["largest_block"] > 0, "sample work/time/heap observation invalid")
        for field, value in (("generated_pixels", 76800), ("transmitted_pixels", 76800),
                             ("submissions", 15), ("skipped_tiles", 0)):
            _exact(row, field, value, "full native 320x240 window transport")
    post = cohort["post_status"]
    _exact(post["status"], "request_id", rid, "post-bench request ID")
    _exact(post["status"], "step", APP_STEP_END, "post-bench fixed App step")
    for field in ("input_drops", "telemetry_drops"):
        _exact(post["status"], field, cohort["configured_status"]["status"][field],
               "loss counter during benchmark: " + field)
    expected_status = {**COMMON_STATUS, **{key: case[key] for key in ("scene", "preset", "palette", "seed")}}
    validate_bundle(cohort["configured_status"], package, expected=expected_status)
    validate_bundle(post, package, expected=expected_status, request_id=rid)
    intervals = sorted(row["interval_us"] for row in samples)
    return dict(samples=SAMPLES, warmup_frames=WARMUP_FRAMES, final_App_step=APP_STEP_END,
                interval_p50_us=intervals[(SAMPLES - 1) // 2],
                interval_p95_us=intervals[(95 * SAMPLES + 99) // 100 - 1],
                interval_p99_us=intervals[(99 * SAMPLES + 99) // 100 - 1],
                interval_max_us=intervals[-1],
                sim_p50_us=sorted(row["sim_us"] for row in samples)[(SAMPLES - 1) // 2],
                raster_p50_us=sorted(row["raster_us"] for row in samples)[(SAMPLES - 1) // 2],
                present_p50_us=sorted(row["present_us"] for row in samples)[(SAMPLES - 1) // 2],
                prepare_p50_us=sorted(row["prepare_us"] for row in samples)[(SAMPLES - 1) // 2],
                minimum_heap_free=min(row["heap_free"] for row in samples),
                minimum_largest_block=min(row["largest_block"] for row in samples),
                frame_hash=end["frame_hash"], state_hash=end["state_hash"])


def audit_raw_uart(path: Path, expected_transactions: list[dict], no_tx_windows: list[dict]) -> dict:
    """Reconstruct the exact command stream and reject all TX inside a bench window."""
    pending = bytearray()
    transactions: list[dict] = []
    statuses: dict[int, list[dict]] = defaultdict(list)
    completed: dict[int, dict] = {}
    active = None
    last_ns = -1
    total_samples = 0
    tx_times: dict[int, int] = {}
    event_times: dict[int, dict[str, list[int]]] = defaultdict(lambda: defaultdict(list))
    for line_number, line in enumerate(path.read_text(encoding="ascii").splitlines(), 1):
        record = json.loads(line, object_pairs_hook=_reject_duplicate_pairs)
        demand(type(record) is dict and type(record.get("t_ns")) is int and record["t_ns"] >= last_ns,
               f"raw UART timestamp/record invalid at line {line_number}")
        last_ns = record["t_ns"]
        wire_hex = record.get("hex", "")
        demand(type(wire_hex) is str and re.fullmatch(r"(?:[0-9a-f]{2})*", wire_hex) is not None,
               "raw UART hex field malformed")
        wire = bytes.fromhex(wire_hex)
        direction = record.get("direction")
        demand(direction in ("tx", "rx"), "raw UART record does not match pinned direction schema")
        if direction == "tx":
            demand(active is None, "host TX occurred during an active 30+96 benchmark")
            demand(not pending.strip(), "host TX overtook a partial device response")
            match = TX_LINE.fullmatch(wire)
            demand(match is not None, "raw host TX is not one newline-terminated correlated command")
            rid, command = int(match.group(1)), match.group(2).decode("ascii")
            demand(all(row["request_id"] != rid for row in transactions), "duplicate raw TX request ID")
            if transactions:
                prior = transactions[-1]
                demand(len(statuses[prior["request_id"]]) == len(STATUS_ORDER),
                       "next TX occurred before the prior status quartet completed")
            transactions.append(dict(request_id=rid, command=command))
            tx_times[rid] = record["t_ns"]
            continue
        pending.extend(wire)
        while b"\n" in pending:
            raw_line, _, tail = pending.partition(b"\n")
            pending[:] = tail
            if not raw_line.strip():
                continue
            event = json.loads(raw_line.decode("utf-8"), object_pairs_hook=_reject_duplicate_pairs)
            demand(type(event) is dict and bool(transactions), "raw RX event has no preceding command")
            rid = event.get("request_id")
            demand(type(rid) is int and rid == transactions[-1]["request_id"],
                   "raw RX event is not correlated to the immediately preceding command")
            kind = event.get("type")
            event_times[rid][kind].append(record["t_ns"])
            if kind == "bench_begin":
                demand(active is None and transactions[-1]["command"] == "bench 96" and rid not in completed,
                       "unexpected benchmark begin")
                active = dict(request_id=rid, sample_count=0)
            elif kind == "sample":
                demand(active is not None and active["request_id"] == rid,
                       "sample occurred outside its active benchmark")
                _exact(event, "i", active["sample_count"], "raw sample order")
                active["sample_count"] += 1
                total_samples += 1
            elif kind == "bench_end":
                demand(active is not None and active["request_id"] == rid and active["sample_count"] == SAMPLES,
                       "benchmark end lacks exactly 96 ordered samples")
                completed[rid] = active
                active = None
            else:
                demand(kind in STATUS_TYPES and active is None, "unknown event between commands or in timed window")
                if transactions[-1]["command"] == "bench 96":
                    demand(rid in completed, "post-bench status preceded bench_end")
                statuses[rid].append(event)
                kinds = [row.get("type") for row in statuses[rid]]
                demand(len(kinds) <= len(STATUS_ORDER) and len(kinds) == len(set(kinds)),
                       "duplicate or oversized status quartet")
                if len(kinds) == len(STATUS_ORDER):
                    demand(tuple(kinds) == STATUS_ORDER, "raw status quartet event order differs")
    demand(active is None and not pending.strip(), "raw log ended mid-benchmark or mid-line")
    demand(transactions == expected_transactions, "raw TX order/content differs from the saved capture plan")
    demand(bool(transactions) and all(len(statuses[row["request_id"]]) == len(STATUS_ORDER) for row in transactions),
           "raw log has a command without its complete four-event response")
    timed = [row for row in transactions if row["command"] == "bench 96"]
    demand(len(timed) == len(no_tx_windows) and len(completed) == len(no_tx_windows),
           "raw log timed-window count differs from the selected mode")
    demand(total_samples == len(no_tx_windows) * SAMPLES, "raw UART sample total differs")
    windows_by_id = {row.get("request_id"): row for row in no_tx_windows}
    demand(len(windows_by_id) == len(no_tx_windows), "duplicate persisted no-TX window request ID")
    demand([row["request_id"] for row in timed] == [row.get("request_id") for row in no_tx_windows],
           "persisted no-TX windows are out of timed-transaction order")
    for row in timed:
        rid = row["request_id"]
        bounds = windows_by_id.get(rid)
        demand(type(bounds) is dict, "timed window omitted its persistent no-TX bounds")
        start, end = bounds.get("start_ns"), bounds.get("end_ns")
        demand(type(start) is int and type(end) is int and 0 <= start < end and
               bounds.get("tx_blocked") is True and bounds.get("elapsed_ns") == end - start,
               "persistent no-TX bounds are malformed")
        demand(bounds.get("state") == "CLOSED" and
               type(bounds.get("start_event_index")) is int and
               type(bounds.get("end_event_index")) is int and
               bounds["end_event_index"] - bounds["start_event_index"] == 2 + SAMPLES + len(STATUS_ORDER),
               "persisted timed-window event bounds are malformed")
        demand(tx_times[rid] < start, "bench command TX falls inside persisted no-TX interval")
        demand(not any(start <= stamp < end for other_rid, stamp in tx_times.items()),
               "raw UART TX occurred inside persisted no-TX interval")
        for kind in ("bench_begin", "sample", "bench_end", *STATUS_ORDER):
            stamps = event_times[rid].get(kind, [])
            demand(bool(stamps) and all(start <= stamp <= end for stamp in stamps),
                   "raw RX event falls outside its persisted no-TX interval: " + kind)
        first_rx, last_rx = min(event_times[rid]["bench_begin"]), max(event_times[rid]["ota_status"])
        bounds["first_rx_ns"] = first_rx
        bounds["last_rx_ns"] = last_rx
        _exact(bounds, "first_rx_ns", first_rx, "persisted timed-window RX start")
        _exact(bounds, "last_rx_ns", last_rx, "persisted timed-window RX end")
    return dict(transactions=transactions, timed_windows=len(timed), tx_during_window=0,
                correlated_status_quartets=len(statuses), samples=total_samples)


def load_generic_link_class():
    demand(sha256(GENERIC_LINK_SOURCE) == GENERIC_LINK_SHA256,
           "pinned generic UART transport changed; review before COM use")
    spec = importlib.util.spec_from_file_location("radiance_exact_generic_uart", GENERIC_LINK_SOURCE)
    demand(spec is not None and spec.loader is not None, "generic UART transport cannot be loaded")
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    exec(compile(GENERIC_LINK_SOURCE.read_bytes(), str(GENERIC_LINK_SOURCE), "exec"), module.__dict__)
    base = module.Link

    class FixedN1Link(base):
        timed_active = False

        def send(self, request_id: int, command: str) -> None:
            demand(not self.timed_active, "host TX is blocked until a timed bench fully drains")
            wire = f"@{request_id} {command}\n".encode("ascii")
            self.log("tx", wire)
            written = self.port.write(wire)
            demand(written == len(wire), "short UART write; no retry")
            self.port.flush()

        def begin_timed(self, request_id: int) -> None:
            demand(not self.timed_active, "a timed bench is already active")
            self.send(request_id, f"bench {SAMPLES}")
            self.timed_active = True
            self.timed_started_ns = time.monotonic_ns() - self.start_ns
            self.timed_start_event_index = len(self.records)

        def finish_timed(self) -> None:
            demand(self.timed_active, "no active timed bench")
            self.timed_active = False
            self.timed_finished_ns = time.monotonic_ns() - self.start_ns
            self.timed_end_event_index = len(self.records)

    return FixedN1Link


def strict_status_query(link, request_id: int, command: str = "status") -> dict:
    start = len(link.records)
    link.send(request_id, command)

    def complete(records):
        rows = records[start:]
        demand(len(rows) <= len(STATUS_ORDER), "status reply has extra rows")
        demand(all(type(row) is dict and row.get("type") in STATUS_TYPES and
                   type(row.get("request_id")) is int and row["request_id"] == request_id for row in rows),
               "status reply contains noisy/uncorrelated rows")
        if len(rows) == len(STATUS_ORDER):
            demand(tuple(row["type"] for row in rows) == STATUS_ORDER, "status quartet order/duplicates differ")
            return {row["type"]: row for row in rows}
        return None

    bundle = link.wait(complete, 15, "exactly correlated four-event status")
    demand(not link.buffer, "partial UART remains after status quartet")
    return bundle


def timed_window(link, request_id: int, window: dict, persist_active) -> tuple[dict, list[dict], dict, dict, dict]:
    start = len(link.records)
    link.begin_timed(request_id)
    window_start_ns = link.timed_started_ns
    window_start_event_index = link.timed_start_event_index
    window.update(state="ACTIVE", tx_blocked=True, start_ns=window_start_ns,
                  start_event_index=window_start_event_index)
    # Persist the opening boundary while TX is already blocked. If the host
    # fails while draining the response, results.json still says which span
    # began and makes the capture an explicit incomplete failure.
    persist_active()

    def complete(records):
        rows = records[start:]
        demand(len(rows) <= 2 + SAMPLES + len(STATUS_ORDER), "timed reply exceeded bounded event count")
        allowed = {"bench_begin", "sample", "bench_end"} | STATUS_TYPES
        demand(all(type(row) is dict and row.get("type") in allowed and
                   type(row.get("request_id")) is int and row["request_id"] == request_id for row in rows),
               "unexpected or uncorrelated event in timed response")
        begins = [row for row in rows if row.get("type") == "bench_begin"]
        ends = [row for row in rows if row.get("type") == "bench_end"]
        if begins and ends and len(rows) == 2 + SAMPLES + len(STATUS_ORDER):
            demand(len(begins) == len(ends) == 1 and rows[0] is begins[0], "timed begin/end boundary count/order differs")
            end_index = rows.index(ends[0])
            demand(end_index == SAMPLES + 1 and all(row.get("type") == "sample" for row in rows[1:end_index]),
                   "timed response lacks 96 contiguous samples")
            status_rows = rows[end_index + 1:]
            demand(tuple(row.get("type") for row in status_rows) == STATUS_ORDER,
                   "post-end status quartet missing or out of order")
            return begins[0], rows[1:end_index], ends[0], {row["type"]: row for row in status_rows}
        return None

    value = link.wait(complete, 240, "bounded 30-warmup+96-sample fixed-N1 benchmark")
    demand(not link.buffer, "partial UART remains after timed-window closure")
    link.finish_timed()
    window.update(end_ns=link.timed_finished_ns, elapsed_ns=link.timed_finished_ns-window_start_ns,
                  end_event_index=link.timed_end_event_index, state="CLOSED",
                  end_boundary="after bench_end and complete post-end status quartet")
    persist_active()
    return (*value, window)


def output_path(path: Path) -> Path:
    path = path.resolve()
    demand(path.is_relative_to(HERE), "capture output must remain beneath radiance-exact evidence")
    demand(not path.exists(), "capture output already exists; preserve it and select a fresh directory")
    return path


def capture_input_paths(package: dict, installation: dict, oracle_index: dict) -> tuple[Path, ...]:
    demand(sha256(GENERIC_LINK_SOURCE) == GENERIC_LINK_SHA256 and
           sha256(BASELINE_CAPTURE_SOURCE) == BASELINE_CAPTURE_SHA256 and
           sha256(BASELINE_BENCH_SCHEMA) == BASELINE_BENCH_SCHEMA_SHA256,
           "frozen control transport/reference/schema changed")
    artifacts = [NATIVE_DIR / row[field] for row in oracle_index.values() for field in ("png", "rgb565le")]
    package_dir = Path(package["path"])
    paths = {
        Path(__file__).resolve(), Path(__file__).resolve().parent / "test_capture.py",
        Path(__file__).resolve().parent / "README.md", GENERIC_LINK_SOURCE.resolve(),
        BASELINE_CAPTURE_SOURCE.resolve(), BASELINE_BENCH_SCHEMA.resolve(),
        A1_INSTALL_RECEIPT_FIXTURE.resolve(), FAILED_SETUP_RESULTS_FIXTURE.resolve(),
        FAILED_SETUP_UART_FIXTURE.resolve(),
        (HERE / "generate_oracles.py").resolve(), NATIVE_MANIFEST.resolve(),
        (NATIVE_DIR / "native-commands.jsonl").resolve(),
        NATIVE_EXE.resolve(), SOURCE_ARCHIVE.resolve(), SOURCE_PATCH.resolve(), SOURCE_CAPSULE.resolve(),
        (package_dir / "manifest.json").resolve(), (package_dir / "firmware/firmware.bin").resolve(),
        Path(installation["path"]).resolve(), (SOURCE_ROOT / "tools/source_tree_fingerprint.py").resolve(),
        (SOURCE_ROOT / "src/platform/esp32/main.cpp").resolve(),
        (SOURCE_ROOT / "src/platform/esp32/serial_ota.cpp").resolve(),
        (SOURCE_ROOT / "src/population/radiance_voxel.cpp").resolve(),
        (SOURCE_ROOT / "src/population/population.cpp").resolve(),
        (SOURCE_ROOT / "platformio.ini").resolve(),
        *[path.resolve() for path in artifacts],
    }
    paths.update(path.resolve() for path in HERE.glob("offline-plan-*.json") if path.is_file())
    demand(all(path.is_file() for path in paths), "prelaunch freeze contains a missing input")
    return tuple(sorted(paths, key=lambda path: str(path).lower()))


def snapshot_inputs(paths: tuple[Path, ...]) -> dict:
    result = {}
    for path in paths:
        try:
            name = path.relative_to(ROOT).as_posix()
        except ValueError:
            name = str(path)
        stat = path.stat()
        result[name] = dict(sha256=sha256(path), mtime_ns=stat.st_mtime_ns, bytes=stat.st_size)
    return result


def assert_frozen_inputs(paths: tuple[Path, ...], frozen: dict, stage: str) -> None:
    demand(snapshot_inputs(paths) == frozen, "host input hash/mtime freeze changed " + stage)
    validate_source_identity()


def atomic_json(path: Path, value: dict) -> None:
    temp = path.with_name("." + path.name + ".pending")
    with temp.open("w", encoding="utf-8", newline="\n") as stream:
        json.dump(value, stream, indent=2)
        stream.write("\n")
        stream.flush()
        os.fsync(stream.fileno())
    os.replace(temp, path)


def _mode_plan(profile: str, mode: str) -> dict:
    cases = cases_for(mode, profile)
    transaction_count = len(GLOBAL_COMMANDS) + 1 + len(cases) * 4
    return dict(profile=profile, mode=mode, case_count=len(cases), timed_windows=len(cases),
                timed_samples=len(cases) * SAMPLES, transaction_count=transaction_count, cases=cases)


def run_capture(profile: str, mode: str, install_receipt: Path, output: Path,
                port: str, owner_confirmation: str) -> dict:
    demand(port == "COM28", "this rig is restricted to the verified new-board COM28")
    demand(owner_confirmation == OWNER_ACK, "sole-owner/no-TX acknowledgement is required")
    package = load_package(profile)
    installation = load_install_receipt(install_receipt, package)
    native, native_index, oracle_record = load_native_manifest()
    selected_cases = cases_for(mode, profile)
    output = output_path(output)
    # Revalidate every admitted package/receipt/oracle before creating a run directory.
    fresh_package = load_package(profile)
    demand((fresh_package["manifest_sha256"], fresh_package["image_sha256"]) ==
           (package["manifest_sha256"], package["image_sha256"]), "profile package changed after admission")
    fresh_installation = load_install_receipt(Path(installation["path"]), fresh_package)
    demand(fresh_installation == installation, "install receipt changed after admission")
    fresh_native, fresh_index, fresh_oracle = load_native_manifest()
    demand(fresh_native == native and fresh_index == native_index and fresh_oracle == oracle_record,
           "native endpoint evidence changed after admission")
    frozen_paths = capture_input_paths(package, installation, native_index)
    frozen = snapshot_inputs(frozen_paths)
    identity_before = current_firmware_fingerprint()
    demand(identity_before == (SOURCE_COMMIT, SOURCE_TREE, False), "candidate firmware source changed before COM open")

    output.mkdir(parents=True, exist_ok=False)
    result = dict(schema=1, outcome="RUNNING", scope="New-board fixed-N1 Radiance software timing and RGB565/state parity",
                  target=dict(mac=MAC, port=port, source_commit=SOURCE_COMMIT, source_tree_sha256=SOURCE_TREE,
                              image_sha256=package["image_sha256"], running_offset=installation["installation_snapshot"]["running_offset"],
                              image_state=VALID),
                  profile={key: package[key] for key in ("profile", "environment", "image_sha256", "image_bytes",
                                                          "manifest_sha256", "arena_bytes", "exact_defines", "build_flags")},
                  installation=installation, native_oracles=oracle_record, mode=mode, cases=selected_cases,
                  samples_per_window=SAMPLES, warmup_frames=WARMUP_FRAMES, app_step_end=APP_STEP_END,
                  fixed_configuration=COMMON_STATUS, dtr=False, rts=False, transactions=[], cohorts=[],
                  no_tx_windows=[],
                  output_path=str(output), started_utc=datetime.now(timezone.utc).isoformat(),
                  limits=["firmware timing and software hashes only; no LCD/optical claim",
                          "host TX is forbidden from bench request until the end/status quartet drains",
                          "no flash, reset, BOOT, ROM-loader, retry, or automatic restore"])
    results_path = output / "results.json"
    result["prelaunch_host_freeze"] = frozen
    result["candidate_source_fingerprint_before"] = dict(commit=identity_before[0], tree=identity_before[1], dirty=identity_before[2])
    result["strict_reference_capture_sha256"] = BASELINE_CAPTURE_SHA256
    atomic_json(results_path, result)

    link = None
    request_id = 95000
    expected_state: dict = {}
    previous = None
    try:
        link_type = load_generic_link_class()
        assert_frozen_inputs(frozen_paths, frozen, "after transport import and before COM open")
        link = link_type(port, output / "uart.jsonl")
        demand(link.port.dtr is False and link.port.rts is False, "DTR/RTS did not remain low")
        result["actual_serial_settings"] = dict(port=port, baud=115200, dtr=False, rts=False,
                                                 timestamp_clock="time.monotonic_ns()-Link.start_ns",
                                                 monotonic_origin_ns=link.start_ns)
        atomic_json(results_path, result)

        def query(command: str = "status", changes: dict | None = None,
                  strict_profile: bool = True) -> dict:
            nonlocal request_id, previous
            tx = dict(request_id=request_id, command=command)
            result["transactions"].append(tx)
            atomic_json(results_path, result)
            bundle = strict_status_query(link, request_id, command)
            if changes:
                expected_state.update(changes)
            validate_bundle(bundle, package, expected=expected_state,
                            request_id=request_id, strict_profile=strict_profile)
            if previous is not None:
                for field in ("telemetry_drops", "input_drops"):
                    _exact(bundle["status"], field, previous["status"][field], "loss counter between idle commands")
            tx["bundle"] = bundle
            previous = bundle
            request_id += 1
            atomic_json(results_path, result)
            return bundle

        result["initial_status"] = query(strict_profile=False)
        demand(result["initial_status"]["status"]["mac"] == MAC, "first read-only status MAC differs")
        validate_live_install_slot(result["initial_status"], installation, package)
        for command, changes in GLOBAL_COMMANDS:
            query(command, changes)
        # Model belongs to the selected scene, not the global setup commands.
        # Scene selection below establishes and checks its default model.
        global_status = {key: value for key, value in COMMON_STATUS.items() if key != "model"}
        demand(expected_state == global_status, "global capture profile does not match the reviewed fixed N1 context")
        result["fixed_runtime_profile"] = dict(expected_state)

        for cohort_index, case in enumerate(selected_cases, 1):
            for key in ("scene", "preset", "palette", "seed"):
                expected_state.pop(key, None)
            selected = query("scene " + case["scene"],
                             {"scene": case["scene"], "preset": 0, "seed": case["seed"], "model": "default"})
            demand(selected["status"]["seed"] == case["seed"], "scene default seed differs from native oracle")
            preset_status = query("preset " + str(case["preset"]), {"preset": case["preset"]})
            demand(preset_status["status"]["seed"] == case["seed"], "preset selection changed the default seed")
            configured = query("palette " + str(case["palette"]), {"palette": case["palette"]})
            expected_case = {**COMMON_STATUS, **{key: case[key] for key in ("scene", "preset", "palette", "seed")}}
            validate_bundle(configured, package, expected=expected_case, request_id=request_id - 1)
            demand(configured["status"]["arena_used"] == case["arena_bytes"], "profile Radiance arena accounting differs")
            case["telemetry_drops_baseline"] = configured["status"]["telemetry_drops"]
            case["input_drops_baseline"] = configured["status"]["input_drops"]
            oracle_key = (case["scene"], case["preset"], case["palette"], case["seed"], APP_STEP_END)
            oracle = native_index[oracle_key]
            tx = dict(request_id=request_id, command=f"bench {SAMPLES}")
            result["transactions"].append(tx)
            no_tx_window = dict(request_id=request_id, case={key: case[key] for key in
                                 ("scene", "preset", "palette", "seed", "repeat", "cohort_ordinal")},
                                state="PLANNED", tx_blocked=False, start_ns=None, end_ns=None,
                                start_boundary="after bench command flush",
                                end_boundary="after bench_end and complete post-end status quartet")
            result["no_tx_windows"].append(no_tx_window)
            atomic_json(results_path, result)
            begin, samples, end, post, _ = timed_window(
                link, request_id, no_tx_window, lambda: atomic_json(results_path, result))
            details = dict(begin=begin, samples=samples, end=end, post_status=post,
                           configured_status=configured, case=case,
                           no_tx_window_request_id=request_id)
            result["cohorts"].append(details)
            atomic_json(results_path, result)
            summary = validate_timed(details, case, package, oracle)
            details["native_oracle"] = {field: oracle[field] for field in
                                        ("frame_hash", "state_hash", "rgb565le_sha256", "png_sha256")}
            details["summary"] = summary
            tx.update(outcome="PASS_ENDPOINT_AND_CAPTURE", frame_hash=end["frame_hash"], state_hash=end["state_hash"])
            previous = post
            request_id += 1
            atomic_json(results_path, result)
            print(f"[{cohort_index}/{len(selected_cases)}] {profile}/{mode} {case['scene']} p{case['preset']} "
                  f"repeat={case['repeat']} interval p50={summary['interval_p50_us']} us", flush=True)
        result["final_status"] = previous
        result["outcome"] = "CAPTURED_AND_AUDITED_PENDING_RAW_UART"
    except BaseException as error:
        result.update(outcome="FAILED_NO_RETRY", error=f"{type(error).__name__}: {error}")
        raise
    finally:
        if link is not None:
            link.close()
        result["finished_utc"] = datetime.now(timezone.utc).isoformat()
        try:
            assert_frozen_inputs(frozen_paths, frozen, "during capture")
            result["postrun_host_freeze"] = "PASS_UNCHANGED"
            identity_after = current_firmware_fingerprint()
            demand(identity_after == identity_before, "candidate firmware source fingerprint changed during capture")
            result["candidate_source_fingerprint_after"] = dict(commit=identity_after[0], tree=identity_after[1], dirty=identity_after[2])
        except Exception as freeze_error:
            result["outcome"] = "FAILED_HOST_INPUT_DRIFT"
            result["host_input_drift"] = f"{type(freeze_error).__name__}: {freeze_error}"
        uart = output / "uart.jsonl"
        if uart.is_file():
            result["raw_uart_sha256"] = sha256(uart)
            try:
                result["raw_uart_audit"] = audit_raw_uart(uart,
                    [{"request_id": row["request_id"], "command": row["command"]} for row in result["transactions"]],
                    result["no_tx_windows"])
            except Exception as audit_error:
                result["outcome"] = "FAILED_RAW_UART_AUDIT"
                result["audit_error"] = f"{type(audit_error).__name__}: {audit_error}"
        result["capture_adapter_sha256"] = sha256(Path(__file__).resolve())
        if result["outcome"] == "CAPTURED_AND_AUDITED_PENDING_RAW_UART":
            if result.get("raw_uart_audit", {}).get("samples") != len(selected_cases) * SAMPLES:
                result["outcome"] = "FAILED_RAW_UART_AUDIT"
                result["audit_error"] = "raw UART sample count differs from captured mode"
            else:
                result["outcome"] = "CAPTURED_AND_AUDITED"
        atomic_json(results_path, result)
    demand(result.get("outcome") == "CAPTURED_AND_AUDITED", "capture did not close all source, endpoint and UART gates")
    return result


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    subparsers = parser.add_subparsers(dest="command", required=True)
    plan = subparsers.add_parser("plan", help="offline package/oracle plan; install receipt optional")
    plan.add_argument("--profile", choices=tuple(PROFILES))
    plan.add_argument("--mode", choices=("stellar-once", "stellar-repeat", "matrix"))
    plan.add_argument("--save", type=Path, help="save the offline plan to a fresh file beneath this evidence folder")
    capture = subparsers.add_parser("capture", help="explicit bounded new-board capture; never flashes firmware")
    capture.add_argument("--physical", action="store_true")
    capture.add_argument("--profile", required=True, choices=tuple(PROFILES))
    capture.add_argument("--mode", required=True, choices=("stellar-once", "stellar-repeat", "matrix"))
    capture.add_argument("--install-receipt", type=Path, required=True)
    capture.add_argument("--output", type=Path, required=True)
    capture.add_argument("--port", choices=("COM28",), default="COM28")
    capture.add_argument("--owner-confirmation")
    args = parser.parse_args(argv)
    if args.command == "plan":
        document = plan_document(args.profile, args.mode)
        raw = json.dumps(document, indent=2) + "\n"
        if args.save:
            destination = args.save.resolve()
            demand(destination.is_relative_to(HERE) and not destination.exists(),
                   "plan output must be a fresh file beneath the Radiance evidence directory")
            destination.write_text(raw, encoding="utf-8", newline="\n")
        print(raw, end="")
        return 0
    demand(args.physical and args.owner_confirmation == OWNER_ACK,
           "capture requires --physical and the exact sole-owner/no-TX acknowledgement")
    run_capture(args.profile, args.mode, args.install_receipt, args.output, args.port, args.owner_confirmation)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
