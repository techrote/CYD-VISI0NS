"""Offline plans and strict candidate contracts for PR-scene batch comparisons.

Importing this module never constructs or opens a serial connection. Physical
capture is a separate explicit command in capture.py.
"""
from __future__ import annotations

import importlib.util
import csv
import json
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
BASELINE_DIR = HERE.parent / "pr-scenes-028-036-physical001"
BASELINE_RIG_PATH = BASELINE_DIR / "pr_rig.py"


def _load(name: str, path: Path):
    spec = importlib.util.spec_from_file_location(name, path)
    if spec is None or spec.loader is None:
        raise ImportError(f"cannot load read-only lineage helper: {path}")
    module = importlib.util.module_from_spec(spec)
    sys.modules[name] = module
    spec.loader.exec_module(module)
    return module


# Read-only strict contracts from the completed baseline rig. The package/MAC/
# full-marker/VALID/install/raw-quartet/native checks are not reimplemented here.
baseline = _load("pr_scenes_batch_comparison_baseline_rig", BASELINE_RIG_PATH)
core = baseline.core
native_helpers = baseline.native_helpers
demand = baseline.demand
atomic_json = baseline.atomic_json
digest = baseline.digest
STATUS_TYPES = baseline.STATUS_TYPES
PHASES = baseline.PHASES
HEX64 = baseline.HEX64
_baseline_status_rows = baseline.status_rows
_baseline_native_manifest = baseline.native_manifest
oracle_key = baseline.oracle_key
check_native = baseline.check_native
summary = baseline.summary
CATALOG_PATH = BASELINE_DIR / "catalog.json"
CATALOG = json.loads(CATALOG_PATH.read_text(encoding="utf-8"))
REPRESENTATIVE_PATH = HERE / "representatives.json"
REPRESENTATIVE_DATA = json.loads(REPRESENTATIVE_PATH.read_text(encoding="utf-8"))
REPRESENTATIVES = tuple(REPRESENTATIVE_DATA["representatives"])

ENV = "cyd-serial-ota-pr-scenes-028-036"
MAC = baseline.MAC
PORT = "COM28"
BASELINE_SOURCE_COMMIT = "7d9446cfb691287efe4ccadb7727d6bf0a9dd15c"
BASELINE_SOURCE_TREE = "718d1e7a1fec516cebc168ef272fd7afa08b12cbce1a44dea93b691e6a5e7410"
BASELINE_IMAGE_SHA256 = "0e0c5e7d3d7263d8d329994496f3971fbfe13d6c3ccb7a8b5b1c5d111390fde4"
CANDIDATE_SOURCE_COMMIT = "244194ff7912dbb7edfe845def887e81677a584f"
CANDIDATE_SOURCE_TREE = "ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b"
APPROVED_CANDIDATE_SOURCE = dict(
    source_commit=CANDIDATE_SOURCE_COMMIT,
    source_tree_sha256=CANDIDATE_SOURCE_TREE,
    source_dirty=False,
)
CATALOG_SHA256 = "f18ddc1e3a92b04696c4ef0a4ed0d09761d1beb51666a7d4f1adb39e3973c225"
FIXED_ANALYSIS_SHA256 = "21e21512e2a33e81f9710916631c44d25f6fc1d07a1e7430a2ccfc0035b08bed"
FIXED_GROUPS_SHA256 = "64ce86c679b628c230fb05da7a2493c30d18f0719f76b65136344701242851ce"
PROFILES = ("smoke", "ordinary-enabled", "fixed-attribution", "optional-ordinary-attribution")
FIXED_PROFILES = frozenset(("smoke", "fixed-attribution"))
TRACE_PROFILES = frozenset(("ordinary-enabled", "optional-ordinary-attribution"))
COMMON_STATUS = dict(
    transport="window",
    parallel=True,
    compute=True,
    strip_rows=16,
    x=0.5,
    y=0.5,
    horizon_override_row=-1,
    prepare_before_wait=True,
    hud=False,
    damage=False,
    paused=False,
    model="default",
)
HARDWARE_CONTRACT = dict(
    mac=MAC,
    board="ESP32-2432S028R-ILI9341",
    chip="ESP32-D0WD-V3",
    cpu_mhz=240,
    lcd_hz=40000000,
    flash_hz=40000000,
    flash_bytes=4194304,
    psram_bytes=0,
    width=320,
    height=240,
    rotation=5,
)
BUILD_CONTRACT = dict(
    environment=ENV,
    optimization="O3",
    dependency_optimization="O2",
    required_flags=[
        "-DVISIONS_PR_SCENES_028_036=1",
        "-DVISIONS_STORMGLASS_LMN_EXPERIMENT=1",
        "-DVISIONS_AMBER003_EXPERIMENT=1",
        "-DVISIONS_AMBER003_BOOT_SELF_TEST=1",
    ],
)
OPTIONAL_BATCH_PATCH_INPUTS = (
    dict(
        scope="PR28/30/31 exact batch projection",
        path="experiments/voxel-worlds-003/research/pr-scenes-028-036/agent-a/optional-batch-001/tip36-exact-batch.patch",
        sha256="0e47efd98304dd9c07efa2abc99f82719ce2a722862adbef40e03e41d68dad80",
    ),
    dict(
        scope="PR32/33/34/35/36 dynamic batch projection",
        path="experiments/voxel-worlds-003/research/pr-scenes-028-036/dynamic-batch-001/dynamic-batch.patch",
        sha256="7c94c7718ef93963b7f021f80b6ce881db7c83ff00a397db956767ac7ad866e2",
    ),
)
STATUS_INTEGER_FIELDS = (
    "schema", "request_id", "cores", "cpu_mhz", "flash_hz", "flash_bytes", "psram_bytes", "lcd_hz",
    "width", "height", "rotation", "preset", "palette", "seed", "step", "horizon_override_row",
    "arena_capacity", "arena_used", "strip_bytes", "heap_free", "heap_min", "largest_block",
    "loop_stack_hwm_bytes", "worker_stack_hwm_bytes", "strip_rows", "cap_fps", "bench_steps",
    "dropped_steps", "clamped_simulation_us", "input_drops", "telemetry_drops", "transition_us",
)
STATUS_BOOLEAN_FIELDS = (
    "source_dirty", "ready", "paused", "hud", "parallel", "compute", "damage", "prepare_before_wait",
    "batch_updates", "touch_ready", "cpu_sampler",
)
STATUS_STRING_FIELDS = ("type", "source", "build_identity", "failure", "board", "chip", "mac", "scene", "model", "transport")
TOUCH_INTEGER_FIELDS = (
    "request_id", "poll_gap_us_max", "acquisition_us_max", "event_dispatch_ms_max", "queue_high_water", "input_drops",
)
RESOURCE_INTEGER_FIELDS = (
    "request_id", "scene_object_heap_bytes", "app_object_heap_bytes", "arena_heap_bytes", "benchmark_static_bytes",
    "uart_driver_tx_bytes",
)
RESOURCE_STRIP_HEAP_FIELD = "strip_heap_bytes"
OTA_INTEGER_FIELDS = ("request_id", "running_offset", "selected_offset", "inactive_offset", "slot_bytes", "image_state", "state_result")
NATIVE_SHA256 = re.compile(r"[0-9a-f]{64}")
NATIVE_COMMIT = re.compile(r"[0-9a-f]{40}")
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
    ("batch 0", {"batch_updates": False}),
    ("benchsteps 1", {"bench_steps": 1}),
)


def validate_catalog_and_representatives() -> None:
    rows = CATALOG.get("presets")
    demand(isinstance(rows, list) and len(rows) == 72, "reviewed 72-preset catalog required")
    demand(len({(row["scene"], row["preset"]) for row in rows}) == 72, "catalog scene/preset keys must be unique")
    demand(len(REPRESENTATIVES) == 8, "exactly eight fixed-baseline representatives required")
    demand([row["donor_pr"] for row in REPRESENTATIVES] == [28, 30, 31, 32, 33, 34, 35, 36], "one ordered representative per reviewed PR required")
    catalog_by_key = {(row["scene"], row["preset"]): row for row in rows}
    for row in REPRESENTATIVES:
        catalog = catalog_by_key.get((row["scene"], row["preset"]))
        demand(catalog is not None, "representative is absent from the reviewed catalog")
        for key in ("donor_pr", "palette", "seed", "name"):
            demand(catalog.get(key) == row.get(key), "representative/catalog mismatch: " + key)
        demand(row["samples"] == 96 and row["final_App_steps"] == 126, "representative baseline row is not closed fixed-N1 evidence")
    demand(REPRESENTATIVE_DATA["baseline_source_commit"] == BASELINE_SOURCE_COMMIT, "representative source commit mismatch")
    demand(REPRESENTATIVE_DATA["baseline_source_tree_sha256"] == BASELINE_SOURCE_TREE, "representative source tree mismatch")
    demand(REPRESENTATIVE_DATA["baseline_image_sha256"] == BASELINE_IMAGE_SHA256, "representative image mismatch")
    demand(REPRESENTATIVE_DATA.get("baseline_profile") == "fixed" and
           REPRESENTATIVE_DATA.get("baseline_batch_updates") is False and
           REPRESENTATIVE_DATA.get("baseline_bench_steps") == 1,
           "representative selection must come from fixed N1 batch-off baseline")
    demand(digest(CATALOG_PATH) == CATALOG_SHA256, "reviewed catalog changed")
    for patch_input in OPTIONAL_BATCH_PATCH_INPUTS:
        demand(digest(ROOT / patch_input["path"]) == patch_input["sha256"], "reviewed optional batch patch input changed")
    demand(digest(REPRESENTATIVE_DATA_PATH("baseline_analysis")) == FIXED_ANALYSIS_SHA256 ==
           REPRESENTATIVE_DATA["baseline_analysis_sha256"], "closed fixed analysis changed")
    groups_path = REPRESENTATIVE_DATA_PATH("baseline_groups")
    demand(digest(groups_path) == FIXED_GROUPS_SHA256 == REPRESENTATIVE_DATA["baseline_groups_sha256"], "closed fixed group rows changed")
    analysis = json.loads(REPRESENTATIVE_DATA_PATH("baseline_analysis").read_text(encoding="utf-8"))
    demand(analysis.get("outcome") == "TIMING_AND_NATIVE_EVIDENCE_VALID" and analysis.get("profile") == "fixed",
           "representative source analysis is not a closed fixed result")
    demand(analysis.get("cohorts") == 72 and analysis.get("samples") == 6912,
           "representative source is not the complete closed 72-preset fixed baseline")
    demand(analysis.get("package", {}).get("source_commit") == BASELINE_SOURCE_COMMIT and
           analysis.get("package", {}).get("source_tree_sha256") == BASELINE_SOURCE_TREE and
           analysis.get("package", {}).get("image_sha256") == BASELINE_IMAGE_SHA256,
           "representative source package identity differs from pinned baseline")
    grouped: dict[int, list[dict]] = {}
    with groups_path.open("r", newline="", encoding="utf-8") as stream:
        for row in csv.DictReader(stream):
            grouped.setdefault(int(row["donor_pr"]), []).append(row)
    for representative in REPRESENTATIVES:
        candidates = grouped.get(representative["donor_pr"], [])
        demand(bool(candidates), "no baseline rows for representative donor PR")
        demand(all(row["batch_updates"] == "False" and row["bench_steps"] == "1" for row in candidates),
               "representative source group is not fixed N1 batch-off")
        winner = max(candidates, key=lambda row: int(row["interval_p50_us"]))
        for key in ("scene", "preset", "palette", "seed", "name", "interval_p50_us", "interval_p95_us",
                    "interval_p99_us", "interval_max_us", "samples", "final_App_steps"):
            value = int(winner[key]) if key in ("preset", "palette", "seed", "interval_p50_us", "interval_p95_us",
                                                 "interval_p99_us", "interval_max_us", "samples", "final_App_steps") else winner[key]
            demand(value == representative[key], "representative no longer matches baseline slowest-p50 selection: " + key)


def REPRESENTATIVE_DATA_PATH(key: str) -> Path:
    return (HERE / REPRESENTATIVE_DATA[key]).resolve()


def protocol(profile: str) -> str:
    demand(profile in PROFILES, "unknown batch comparison profile")
    return "fixed" if profile in FIXED_PROFILES else "trace"


def status_rows(rows: list[dict], rid: int) -> None:
    """Require integer, positive, exactly correlated IDs before inherited checks."""
    demand(type(rid) is int and rid > 0, "status request ID must be a positive integer")
    demand(isinstance(rows, list) and len(rows) == 4, "incomplete status quartet")
    for row in rows:
        demand(isinstance(row, dict), "status quartet contains a non-object event")
        demand(type(row.get("request_id")) is int and row["request_id"] == rid,
               "status request ID is not an exact correlated integer")
    _baseline_status_rows(rows, rid)


def _exact_integer_fields(obj: dict, fields: tuple[str, ...], label: str, *, negative_fields: tuple[str, ...] = ()) -> None:
    for field in fields:
        value = obj.get(field)
        demand(type(value) is int, f"{label}.{field} must be an exact integer")
        demand(value >= ( -1 if field in negative_fields else 0), f"{label}.{field} is outside its nonnegative range")


def _exact_boolean_fields(obj: dict, fields: tuple[str, ...], label: str) -> None:
    for field in fields:
        demand(type(obj.get(field)) is bool, f"{label}.{field} must be an exact boolean")


def _exact_string_fields(obj: dict, fields: tuple[str, ...], label: str) -> None:
    for field in fields:
        demand(type(obj.get(field)) is str, f"{label}.{field} must be a string")


def native_build_marker(package: dict, source_dirty: bool) -> str:
    demand(type(source_dirty) is bool, "native executable source_dirty must be an exact boolean")
    demand(type(package.get("source_commit")) is str and type(package.get("source_tree_sha256")) is str,
           "native executable package fingerprint is malformed")
    cleanliness = "dirty" if source_dirty else "clean"
    return f"VISIONS_BUILD:{package['source_commit'][:12]}:{cleanliness}:{package['source_tree_sha256']}"


def validate_native_identity(meta: dict, package: dict) -> tuple[bool, str]:
    """Accept host-tree cleanliness either way, but bind its flag to the exact FW commit/tree marker."""
    demand(isinstance(meta, dict), "native evaluator metadata must be an object")
    demand(type(meta.get("source_dirty")) is bool, "native evaluator source_dirty must be an exact boolean")
    demand(type(meta.get("source")) is str and meta["source"] == package["source_commit"][:12],
           "native evaluator commit prefix differs from the clean candidate package")
    marker = native_build_marker(package, meta["source_dirty"])
    demand(type(meta.get("build_identity")) is str and meta["build_identity"] == marker,
           "native evaluator full commit/tree marker differs from the candidate package")
    if "source_tree_sha256" in meta:
        demand(type(meta["source_tree_sha256"]) is str and meta["source_tree_sha256"] == package["source_tree_sha256"],
               "native evaluator source tree differs from the candidate package")
    return meta["source_dirty"], marker


def _validate_status_numeric_types(bundle: dict) -> None:
    demand(isinstance(bundle, dict), "identity bundle must be an object")
    kinds = ("status", "touch_status", "resource_status", "ota_status")
    demand(all(isinstance(bundle.get(kind), dict) for kind in kinds), "identity bundle is missing a status category")
    rows = [bundle[kind] for kind in kinds]
    rid = bundle["status"].get("request_id")
    status_rows(rows, rid)

    status = bundle["status"]
    _exact_integer_fields(status, STATUS_INTEGER_FIELDS, "status", negative_fields=("horizon_override_row",))
    demand(status["request_id"] > 0, "status.request_id must be positive")
    _exact_boolean_fields(status, STATUS_BOOLEAN_FIELDS, "status")
    _exact_string_fields(status, STATUS_STRING_FIELDS, "status")
    for field in ("x", "y"):
        demand(type(status.get(field)) is float, f"status.{field} must be an exact float")
    ticks = status.get("cpu_ticks")
    demand(isinstance(ticks, list) and len(ticks) == 4 and all(type(value) is int and value >= 0 for value in ticks),
           "status.cpu_ticks must contain four nonnegative integers")

    touch = bundle["touch_status"]
    _exact_string_fields(touch, ("type", "scope"), "touch_status")
    demand(touch["type"] == "touch_status", "touch_status.type mismatch")
    _exact_integer_fields(touch, TOUCH_INTEGER_FIELDS, "touch_status")

    resource = bundle["resource_status"]
    _exact_string_fields(resource, ("type", "scene", "scope"), "resource_status")
    demand(resource["type"] == "resource_status", "resource_status.type mismatch")
    _exact_integer_fields(resource, RESOURCE_INTEGER_FIELDS, "resource_status")
    strip_heap = resource.get(RESOURCE_STRIP_HEAP_FIELD)
    demand(isinstance(strip_heap, list) and len(strip_heap) == 2 and
           all(type(value) is int and value >= 0 for value in strip_heap),
           f"resource_status.{RESOURCE_STRIP_HEAP_FIELD} must contain two nonnegative integers")
    _exact_boolean_fields(resource, ("compute_supported",), "resource_status")

    ota = bundle["ota_status"]
    _exact_string_fields(ota, ("type", "source_commit", "source_tree_sha256"), "ota_status")
    demand(ota["type"] == "ota_status", "ota_status.type mismatch")
    _exact_integer_fields(ota, OTA_INTEGER_FIELDS, "ota_status")
    _exact_boolean_fields(ota, ("qualification_reject",), "ota_status")


def native_manifest(path: Path | str, package: dict) -> tuple[dict, dict, dict]:
    """Validate native key/context types before the inherited helper builds its tuple index."""
    demand(isinstance(package, dict), "native package identity must be an object")
    demand(type(package.get("source_commit")) is str and NATIVE_COMMIT.fullmatch(package["source_commit"]),
           "native package source commit is invalid")
    for field in ("source_tree_sha256", "image_sha256"):
        demand(type(package.get(field)) is str and NATIVE_SHA256.fullmatch(package[field]),
               "native package has invalid " + field)
    demand(type(package.get("source_dirty")) is bool, "native package dirty flag must be an exact boolean")
    manifest_path = Path(path).resolve()
    before_sha256 = digest(manifest_path)
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"), object_pairs_hook=_reject_duplicate_pairs)
    demand(isinstance(manifest, dict), "native manifest must be an object")
    demand(manifest.get("scope") == "NATIVE HOST SOFTWARE ORACLES; no physical FPS/LCD/optical result",
           "native manifest scope differs")
    demand(type(manifest.get("profile")) is str and manifest["profile"] in ("fixed", "trace"),
           "native manifest profile is invalid")
    demand(type(manifest.get("plan_profile")) is str and manifest["plan_profile"] in PROFILES,
           "native manifest comparison profile is invalid")
    demand(protocol(manifest["plan_profile"]) == manifest["profile"], "native manifest protocol/profile mismatch")
    demand(type(manifest.get("plan_repeats")) is int and 1 <= manifest["plan_repeats"] <= 3,
           "native manifest repeat count is invalid")
    for field in ("package_source_tree_sha256", "package_image_sha256", "native_executable_sha256",
                  "generator_sha256", "native_commands_sha256", "source_lineage_sha256"):
        value = manifest.get(field)
        demand(type(value) is str and NATIVE_SHA256.fullmatch(value), "native manifest has invalid " + field)
    demand(type(manifest.get("package_source_commit")) is str and NATIVE_COMMIT.fullmatch(manifest["package_source_commit"]),
           "native manifest source commit is invalid")
    demand(type(manifest.get("firmware_inputs_dirty")) is bool, "native firmware dirty flag must be an exact boolean")
    demand(type(manifest.get("native_source_dirty")) is bool,
           "native executable source dirty flag must be an exact boolean")
    demand(type(manifest.get("native_build_identity")) is str and
           manifest["native_build_identity"] == native_build_marker(package, manifest["native_source_dirty"]),
           "native executable marker differs from its recorded dirty flag and candidate source/tree")
    demand(manifest["source_lineage_sha256"] == digest(HERE / "SOURCE-LINEAGE.json"),
           "native manifest lineage receipt differs")
    demand(json.dumps(manifest.get("optional_batch_patch_inputs"), sort_keys=True, separators=(",", ":")) ==
           json.dumps(OPTIONAL_BATCH_PATCH_INPUTS, sort_keys=True, separators=(",", ":")),
           "native manifest optional patch input set differs")
    helper_hashes = manifest.get("helper_sha256")
    demand(isinstance(helper_hashes, dict) and helper_hashes, "native manifest helper hash set is missing")
    demand(all(type(name) is str and type(value) is str and NATIVE_SHA256.fullmatch(value)
               for name, value in helper_hashes.items()), "native manifest helper hash set is malformed")
    demand(type(manifest.get("native_executable")) is str and bool(manifest["native_executable"]),
           "native executable path is missing")

    records = manifest.get("records")
    demand(isinstance(records, list) and bool(records), "native manifest record set is empty")
    catalog = {(row["scene"], row["preset"]): row for row in CATALOG["presets"]}
    typed_keys = []
    asset_root = manifest_path.parent
    for row in records:
        demand(isinstance(row, dict), "native record must be an object")
        scene = row.get("scene")
        demand(type(scene) is str and scene, "native scene key must be a nonempty string")
        for field in ("preset", "palette", "seed", "steps", "arena_bytes"):
            demand(type(row.get(field)) is int, "native record " + field + " must be an exact integer")
            demand(row[field] >= 0, "native record " + field + " must be nonnegative")
        demand(0 <= row["preset"] <= 2 and 0 <= row["palette"] <= 7 and row["seed"] <= 0xFFFFFFFF,
               "native record scene key is outside reviewed ranges")
        demand(0 <= row["steps"] <= 504, "native record endpoint is outside reviewed run bounds")
        catalog_row = catalog.get((scene, row["preset"]))
        demand(catalog_row is not None and row["palette"] == catalog_row["palette"] and row["seed"] == catalog_row["seed"],
               "native record scene key differs from reviewed catalog")
        typed_keys.append(oracle_key(scene, row["preset"], row["palette"], row["seed"], row["steps"]))
        demand(0 < row["arena_bytes"] <= catalog_row["arena_bytes"], "native record arena exceeds reviewed bound")
        for field in ("frame_hash", "state_hash"):
            value = row.get(field)
            demand(type(value) is str and HEX64.fullmatch(value), "native record has invalid " + field)
        params = row.get("params")
        demand(isinstance(params, list) and len(params) == 2 and all(type(value) is float for value in params) and
               params == [0.5, 0.5], "native record parameters differ from the reviewed context")
        demand(type(row.get("horizon_row")) is int and row["horizon_row"] == -1,
               "native record horizon row differs from the reviewed context")
        demand(type(row.get("hud")) is bool and row["hud"] is False, "native record HUD context differs")
        compute_modes = row.get("compute_modes_match")
        demand(isinstance(compute_modes, list) and len(compute_modes) == 2 and
               all(type(value) is int for value in compute_modes) and compute_modes == [0, 1],
               "native record compute parity context differs")
        for field in ("png", "rgb565le"):
            relative = row.get(field)
            demand(type(relative) is str and relative and not Path(relative).is_absolute(),
                   "native record " + field + " path must be relative")
            artifact = (asset_root / relative).resolve()
            demand(artifact.is_relative_to(asset_root) and artifact.is_file(),
                   "native record " + field + " artifact escapes or is missing")
        for field in ("png_sha256", "rgb565le_sha256"):
            value = row.get(field)
            demand(type(value) is str and NATIVE_SHA256.fullmatch(value), "native record has invalid " + field)
    if manifest["profile"] == "fixed":
        demand(set(typed_keys) == required_native_keys(manifest["plan_profile"], manifest["plan_repeats"]),
               "fixed native manifest key coverage differs from the exact planned endpoints")

    result = _baseline_native_manifest(manifest_path, package)
    demand(digest(manifest_path) == before_sha256, "native manifest changed during validation")
    return result


def _reject_duplicate_pairs(pairs):
    result = {}
    for key, value in pairs:
        demand(key not in result, "duplicate JSON key in evidence: " + key)
        result[key] = value
    return result


def raw_uart(path: Path | str, profile: str) -> dict:
    """Reuse the frozen strict parser and additionally reject duplicate JSON keys."""
    protocol_name = protocol(profile) if profile in PROFILES else profile
    raw_sha256 = digest(Path(path))
    result = baseline.raw_uart(path, protocol_name)
    pending = bytearray()
    for line_number, line in enumerate(Path(path).read_text(encoding="ascii").splitlines(), 1):
        outer = json.loads(line, object_pairs_hook=_reject_duplicate_pairs)
        if outer.get("direction") != "rx":
            continue
        pending.extend(bytes.fromhex(outer["hex"]))
        while b"\n" in pending:
            event_line, _, tail = pending.partition(b"\n")
            pending[:] = tail
            if event_line.strip():
                event = json.loads(event_line, object_pairs_hook=_reject_duplicate_pairs)
                demand(isinstance(event, dict), "non-object raw RX")
                if "request_id" in event:
                    demand(type(event["request_id"]) is int and event["request_id"] > 0,
                           "raw RX request ID must be a positive integer")
    demand(not pending.strip(), "raw UART ends in a partial JSON event")
    for rid, bundle in result["statuses"].items():
        status_rows(list(bundle.values()), rid)
    for rid, cohort in result["cohorts"].items():
        demand(type(rid) is int and rid > 0, "raw timed request ID must be a positive integer")
        for event in (cohort["begin"], *cohort["samples"], cohort["end"]):
            demand(type(event.get("request_id")) is int and event["request_id"] == rid,
                   "raw timed request ID must be an exact correlated integer")
    demand(digest(Path(path)) == raw_sha256, "raw UART changed during validation")
    return result


def link_class():
    """Use the frozen no-retry link contract with duplicate-key JSON rejection."""
    parent = baseline.link_class()

    class StrictJSONLink(parent):
        def pump(self):
            wire = self.port.read(512)
            if wire:
                self.log("rx", wire)
                self.buffer.extend(wire)
            while b"\n" in self.buffer:
                line, _, tail = self.buffer.partition(b"\n")
                self.buffer[:] = tail
                if not line.strip():
                    continue
                event = json.loads(line, object_pairs_hook=_reject_duplicate_pairs)
                demand(isinstance(event, dict), "non-object UART event")
                self.records.append(event)

        def status_bundle(self, rid: int, command: str = "status") -> dict:
            demand(type(rid) is int and rid > 0, "status request ID must be a positive integer")
            start = len(self.records)
            self.send(rid, command)

            def done(records):
                rows = records[start:]
                demand(len(rows) <= 4 and all(row.get("type") in STATUS_TYPES for row in rows),
                       "noisy status response")
                if len(rows) == 4:
                    status_rows(rows, rid)
                    return {row["type"]: row for row in rows}

            result = self.wait(done, 30, "complete correlated status")
            demand(not self.buffer, "partial UART after status")
            return result

    return StrictJSONLink


def baseline_candidate(package: dict) -> bool:
    return package.get("source_commit") == BASELINE_SOURCE_COMMIT or package.get("source_tree_sha256") == BASELINE_SOURCE_TREE


def load_package(path: Path | str, *, physical_candidate: bool = False) -> dict:
    package = baseline.load_package(path)
    manifest = json.loads((Path(package["path"]) / "manifest.json").read_text(encoding="utf-8"))
    build = manifest.get("build", {})
    demand(build.get("environment") == ENV, "standard PR-scene build environment required")
    for flag in BUILD_CONTRACT["required_flags"]:
        demand(flag in build.get("resolved_build_flags", []), "missing PR-scene build flag " + flag)
    demand(not any(flag in build.get("resolved_build_flags", []) for flag in (
        "-DVISIONS_ASYNC_ADMISSION_EXPERIMENT=1", "-DVISIONS_ASYNC_DISPLAY_EXPERIMENT=1"
    )), "private async environments are excluded")
    demand(build.get("optimization") == "O3" and build.get("dependency_optimization") == "O2", "app O3/dependency O2 required")
    demand(package["source_dirty"] is False, "clean candidate package required")
    if physical_candidate:
        demand(not baseline_candidate(package), "baseline 7d9446 source/tree cannot be admitted as the physical candidate")
        demand(package["source_commit"] == APPROVED_CANDIDATE_SOURCE["source_commit"] and
               package["source_tree_sha256"] == APPROVED_CANDIDATE_SOURCE["source_tree_sha256"],
               "physical package is not the root-approved exact batch candidate source/tree")
        current_tree, current_dirty = native_helpers.load_fingerprint()
        demand(current_tree == CANDIDATE_SOURCE_TREE and current_dirty is False,
               "physical admission requires the exact clean approved candidate worktree")
    return package


def candidate_install(path: Path | str, package: dict) -> dict:
    return core.verify_install(path, package)


def entries_for(profile: str) -> tuple[dict, ...]:
    protocol(profile)
    catalog_by_key = {(row["scene"], row["preset"]): row for row in CATALOG["presets"]}
    if profile == "smoke":
        row = REPRESENTATIVES[-1]
        return ({**catalog_by_key[(row["scene"], row["preset"])], **row},)
    if profile in ("fixed-attribution", "optional-ordinary-attribution"):
        return tuple({**catalog_by_key[(row["scene"], row["preset"])], **row} for row in REPRESENTATIVES)
    return tuple(CATALOG["presets"])


def plan(profile: str, repeats: int = 1) -> list[dict]:
    mode = protocol(profile)
    demand(type(repeats) is int and 1 <= repeats <= 3, "repeat count must be 1..3")
    entries = entries_for(profile)
    cases: list[dict] = []
    for repeat in range(repeats):
        for entry in entries:
            if profile == "smoke":
                modes = (False, True)
            elif profile in ("fixed-attribution", "optional-ordinary-attribution"):
                modes = (False, True, True, False)
            else:
                modes = (True,)
            for slot, batch_enabled in enumerate(modes):
                cap_fps = 30 if mode == "trace" else 0
                bench_steps = 4 if mode == "fixed" else 1
                case = dict(
                    entry,
                    transport="window",
                    parallel=1,
                    compute=1,
                    pipeline=16,
                    param_x=0.5,
                    param_y=0.5,
                    horizon_row=-1,
                    prepare_before_wait=True,
                    batch_updates=batch_enabled,
                    bench_steps=bench_steps,
                    cap_fps=cap_fps,
                    repeat=repeat,
                    abba_slot=slot,
                    ordinal=len(cases),
                )
                cases.append(case)
    demand(len(cases) == {"smoke": 2, "ordinary-enabled": 72, "fixed-attribution": 32,
                         "optional-ordinary-attribution": 32}[profile] * repeats,
           "profile plan cardinality mismatch")
    return cases


def required_native_keys(profile: str, repeats: int = 1) -> set[tuple]:
    mode = protocol(profile)
    if mode != "fixed":
        raise ValueError("ordinary trace references are generated from a closed capture")
    return {
        oracle_key(case["scene"], case["preset"], case["palette"], case["seed"], 126 * case["bench_steps"])
        for case in plan(profile, repeats)
    }


def identity(bundle: dict, package: dict, mode: bool | None = None, steps: int | None = None,
             expected: dict | None = None) -> None:
    # Delegate the package, board/MAC, full-marker and VALID-image contract.
    _validate_status_numeric_types(bundle)
    baseline.identity(bundle, package, mode, steps, expected=expected)
    status = bundle["status"]
    demand(type(status.get("arena_capacity")) is int and status["arena_capacity"] >= 101376, "arena capacity below qualified floor")
    demand(type(status.get("strip_bytes")) is int and status["strip_bytes"] == 20480,
           "16-row double-strip byte count mismatch")
    demand(type(bundle["resource_status"].get("benchmark_static_bytes")) is int and
           bundle["resource_status"]["benchmark_static_bytes"] == 11776,
           "benchmark static allocation differs")


def configured(bundle: dict, package: dict, case: dict) -> None:
    expected = dict(
        scene=case["scene"], preset=case["preset"], palette=case["palette"], seed=case["seed"],
        **COMMON_STATUS, cap_fps=case["cap_fps"], batch_updates=case["batch_updates"], bench_steps=case["bench_steps"],
    )
    identity(bundle, package, case["batch_updates"], case["bench_steps"], expected=expected)
    status = bundle["status"]
    demand(type(status.get("arena_used")) is int and 0 < status["arena_used"] <= case["arena_bytes"], "scene arena exceeds reviewed catalog bound")


def _exact_field(obj: dict, field: str, expected) -> None:
    demand(type(obj.get(field)) is type(expected) and obj[field] == expected, "context mismatch: " + field)


def cohort(case_bundle: dict, package: dict, profile: str) -> int:
    mode = protocol(profile)
    case, begin, end, samples = (case_bundle[key] for key in ("case", "begin", "end", "samples"))
    configured(case_bundle["configured_status"], package, case)
    expected_begin = dict(
        scene=case["scene"], preset=case["preset"], palette=case["palette"], seed=case["seed"],
        model="default", source=package["source_commit"][:12], samples=96, warmup=30,
        x=0.5, y=0.5, horizon_override_row=-1, hud=False, damage=False, cap_fps=case["cap_fps"],
        strip_rows=16, parallel=True, compute=True, transport="window", prepare_before_wait=True,
        batch_updates=case["batch_updates"], bench_steps=case["bench_steps"],
    )
    _exact_field(begin, "type", "bench_begin" if mode == "fixed" else "trace_begin")
    _exact_field(end, "type", "bench_end" if mode == "fixed" else "trace_end")
    rid = begin.get("request_id")
    demand(type(rid) is int and rid > 0, "timed request id mismatch")
    _exact_field(end, "request_id", rid)
    for key, value in expected_begin.items():
        _exact_field(begin, key, value)
    demand(len(samples) == 96, "exactly 96 samples required")
    _exact_field(end, "samples", 96)
    _exact_field(end, "external_commands", 0)
    demand(type(end.get("telemetry_drops")) is int and end["telemetry_drops"] == case["telemetry_drops_baseline"],
           "telemetry was dropped or mis-typed during timed window")
    demand(end.get("frame_hash_scope") == "post-window-software-raster", "unsupported target frame hash scope")
    for field in ("frame_hash", "state_hash"):
        demand(isinstance(end.get(field), str) and HEX64.fullmatch(end[field]), "missing or invalid " + field)
    demand(end.get("batch_updates") is case["batch_updates"], "end batch mode differs")
    _exact_field(end, "bench_steps", case["bench_steps"])

    for index, sample in enumerate(samples):
        _exact_field(sample, "request_id", rid)
        _exact_field(sample, "i", index)
        for field in PHASES + ("interval_us", "heap_free", "largest_block", "steps"):
            demand(type(sample.get(field)) is int and sample[field] >= 0, "invalid or missing sample field " + field)
        demand(sample["interval_us"] > 0 and sample["heap_free"] > 0 and sample["largest_block"] > 0, "nonpositive interval or memory metric")
        for field, value in (("generated_pixels", 76800), ("transmitted_pixels", 76800), ("submissions", 15), ("skipped_tiles", 0)):
            _exact_field(sample, field, value)
        if mode == "fixed":
            demand(sample["steps"] == 4, "fixed N4 sample supplied the wrong number of steps")
        else:
            demand(0 <= sample["steps"] <= 4, "ordinary trace step count is outside implementation bounds")

    post = case_bundle["post_status"]
    configured(case_bundle["configured_status"], package, case)
    configured(post, package, case)
    _exact_field(post["status"], "request_id", rid)
    _exact_field(post["status"], "step", end.get("app_step_end"))
    demand(type(post["status"].get("worker_stack_hwm_bytes")) is int and post["status"]["worker_stack_hwm_bytes"] > 0,
           "worker stack high-water mark missing after timed work")
    for field in ("telemetry_drops", "input_drops"):
        demand(post["status"][field] == case_bundle["configured_status"]["status"][field], "loss counter changed during timed window: " + field)

    if mode == "fixed":
        _exact_field(begin, "simulation", "fixed-steps-per-present")
        demand(begin.get("steps_per_present") == 4 and end.get("steps_per_present") == 4, "fixed N4 simulation contract mismatch")
        _exact_field(end, "app_step_end", 504)
        demand(sum(row["steps"] for row in samples) == 384, "fixed N4 measured step total mismatch")
        return 504

    demand(begin.get("simulation") == end.get("simulation") == "interactive-accumulator", "ordinary profile must use the actual interactive accumulator")
    demand("steps_per_present" not in begin and "steps_per_present" not in end, "ordinary trace must not claim fixed steps per present")
    for field in ("app_step_begin", "dropped_steps_begin", "clamped_simulation_us_begin", "accumulator_us_begin"):
        demand(type(begin.get(field)) is int and begin[field] >= 0, "missing or invalid trace begin counter " + field)
    for field in (
        "app_step_collect_begin", "app_step_end", "dropped_steps_collect_begin", "dropped_steps_end",
        "clamped_simulation_us_collect_begin", "clamped_simulation_us_end", "accumulator_us_collect_begin", "accumulator_us_end",
    ):
        demand(type(end.get(field)) is int and end[field] >= 0, "missing or invalid trace end counter " + field)
    demand(begin["app_step_begin"] == 0 and begin["accumulator_us_begin"] == 0, "trace did not reset scene and accumulator")
    demand(0 <= end["app_step_collect_begin"] <= 120 and end["app_step_end"] <= 504, "trace App step bounds exceeded")
    demand(end["app_step_end"] - end["app_step_collect_begin"] == sum(row["steps"] for row in samples), "trace measured step accounting mismatch")
    for base_name in ("dropped_steps", "clamped_simulation_us"):
        start = begin[base_name + "_begin"]
        collect = end[base_name + "_collect_begin"]
        finish = end[base_name + "_end"]
        demand(start <= collect <= finish, "trace lifetime counter regressed: " + base_name)
        demand(start >= case_bundle["configured_status"]["status"][base_name], "trace begin predates configured snapshot: " + base_name)
        demand(post["status"][base_name] == finish, "post-end trace counter differs: " + base_name)
    demand(end["accumulator_us_collect_begin"] < 16667 and end["accumulator_us_end"] < 16667, "trace accumulator remainder outside one-frame interval")
    return end["app_step_end"]


def validate_profile_oracles(profile: str, repeats: int, native: dict, index: dict) -> None:
    mode = protocol(profile)
    demand(native.get("plan_profile") == profile, "native manifest was generated for a different comparison profile")
    demand(native.get("plan_repeats") == repeats, "native manifest was generated for a different repeat count")
    demand(native.get("source_lineage_sha256") == digest(HERE / "SOURCE-LINEAGE.json"), "native manifest lineage receipt differs")
    demand(json.dumps(native.get("optional_batch_patch_inputs"), sort_keys=True, separators=(",", ":")) ==
           json.dumps(OPTIONAL_BATCH_PATCH_INPUTS, sort_keys=True, separators=(",", ":")),
           "native manifest optional patch input set differs")
    if mode == "trace":
        demand(native.get("profile") == "trace", "ordinary profiles require dynamic trace references")
        return
    demand(native.get("profile") == "fixed", "fixed profile requires a fixed native manifest")
    required = required_native_keys(profile, repeats)
    demand(set(index) == required, "fixed exact-image native reference set differs from the planned endpoints")


validate_catalog_and_representatives()
