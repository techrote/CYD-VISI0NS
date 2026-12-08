"""Independent read-only replay and reporting for closed new-board capture-002."""
from __future__ import annotations

from collections import Counter, defaultdict
import csv
import hashlib
import importlib.util
import json
import math
from pathlib import Path
import re
import statistics
import struct
import sys

from PIL import Image, ImageDraw, ImageFont


HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[4]
EVIDENCE = ROOT / "experiments/voxel-worlds-003/evidence/new-board-baseline-20261208-001"
CAPTURE = EVIDENCE / "capture-002"
ORACLES = EVIDENCE / "native-oracles-002"
RESULTS = CAPTURE / "results.json"
UART = CAPTURE / "uart.jsonl"
NATIVE_MANIFEST = ORACLES / "manifest.json"
PACKAGE_MANIFEST = ROOT / "experiments/voxel-worlds-003/evidence/fresh-cyd-intake-2026-12-08-001/bootstrap-source244-001/ota-app-only/manifest.json"
INSTALL_RECEIPT = ROOT / "experiments/voxel-worlds-003/evidence/fresh-cyd-intake-2026-12-08-001/resident-qualification-001/receipt.json"
OLD_FAILED_RESULTS = EVIDENCE / "capture-001/results.json"
OLD_FAILED_UART = EVIDENCE / "capture-001/uart.jsonl"
SOURCE_TREE = "ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b"
SOURCE_COMMIT = "244194ff7912dbb7edfe845def887e81677a584f"
APP_SHA256 = "a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da"
MAC = "b4:a6:4a:7a:fd:a8"
OLD_NEGATIVE_RESULTS_SHA256 = "6dc85e58c468bfd25ff46922224528dc5abf7c55d2f16df0a1f4a7a12d720bb4"
OLD_NEGATIVE_UART_SHA256 = "5836de3161ee6586529c4d6e57a22fda8d89f88d7e501178098d4ef99ca3deee"
TX_LINE = re.compile(rb"@([1-9][0-9]*) ([ -~]+)\n\Z")
STATUS_TYPES = ("status", "touch_status", "resource_status", "ota_status")
THRESHOLDS = (12, 20, 24, 28, 30)
TIMINGS = (
    "interval_us", "sim_us", "raster_us", "compose_us", "submit_us", "wait_us", "present_us",
    "main_render_us", "worker_render_us", "join_us", "service_gap_us", "service_us", "compare_us",
    "transfer_ownership_us", "completion_observed_us", "prepare_us",
)
MEMORY_METRICS = ("heap_free", "largest_block")
REQUIRED_CASES = (
    ("atlas-biomes", 0, 3, 1096043586),
    ("kinetic-life", 2, 2, 1263095372),
    ("radiance-nebula", 2, 2, 1380009038),
)


def reject_duplicates(pairs: list[tuple[str, object]]) -> dict:
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError("duplicate JSON key: " + key)
        result[key] = value
    return result


def load_json(path: Path) -> dict:
    value = json.loads(path.read_text(encoding="utf-8"), object_pairs_hook=reject_duplicates)
    if type(value) is not dict:
        raise ValueError("expected JSON object: " + str(path))
    return value


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def require(condition: bool, message: str) -> None:
    if not condition:
        raise ValueError(message)


def json_type(value: object) -> str:
    if value is None:
        return "null"
    if type(value) is bool:
        return "boolean"
    if type(value) is int:
        return "integer"
    if type(value) is float:
        return "number"
    if type(value) is str:
        return "string"
    if type(value) is list:
        return "array"
    if type(value) is dict:
        return "object"
    raise TypeError(type(value))


def percentile_nearest_rank(values: list[int], percentile: int) -> int:
    ordered = sorted(values)
    return ordered[math.ceil(percentile * len(ordered) / 100) - 1]


def distribution(values: list[int]) -> dict:
    return {
        "n": len(values),
        "mean": round(statistics.fmean(values), 3),
        "p50": percentile_nearest_rank(values, 50),
        "p95": percentile_nearest_rank(values, 95),
        "p99": percentile_nearest_rank(values, 99),
        "max": max(values),
        "min": min(values),
    }


def read_uart() -> dict:
    """Decode raw RX records and replay host TX and the timed-window state machine."""
    pending = bytearray()
    events = []
    transactions = []
    status_events: dict[int, list[dict]] = defaultdict(list)
    timed = {}
    active_rid = None
    tx_during_window = []
    last_ns = -1

    for line_number, line in enumerate(UART.read_text(encoding="ascii").splitlines(), 1):
        record = json.loads(line, object_pairs_hook=reject_duplicates)
        require(type(record) is dict, f"raw line {line_number}: record is not an object")
        timestamp = record.get("t_ns")
        require(type(timestamp) is int and timestamp >= last_ns,
                f"raw line {line_number}: timestamp invalid or went backwards")
        last_ns = timestamp
        direction, encoded = record.get("direction"), record.get("hex")
        require(direction in ("rx", "tx"), f"raw line {line_number}: direction invalid")
        require(type(encoded) is str and re.fullmatch(r"(?:[0-9a-f]{2})*", encoded) is not None,
                f"raw line {line_number}: malformed hex")
        wire = bytes.fromhex(encoded)
        if direction == "tx":
            if active_rid is not None:
                tx_during_window.append({"line": line_number, "request_id": active_rid})
            match = TX_LINE.fullmatch(wire)
            require(match is not None, f"raw line {line_number}: malformed host TX line")
            rid = int(match.group(1))
            command = match.group(2).decode("ascii")
            transactions.append({"request_id": rid, "command": command})
            continue

        pending.extend(wire)
        while True:
            newline = pending.find(b"\n")
            if newline < 0:
                break
            payload = bytes(pending[:newline])
            del pending[:newline + 1]
            if not payload:
                continue
            event = json.loads(payload.decode("utf-8"), object_pairs_hook=reject_duplicates)
            require(type(event) is dict, "UART RX event must be a JSON object")
            kind, rid = event.get("type"), event.get("request_id")
            require(type(kind) is str, "UART RX event has no string type")
            if kind in STATUS_TYPES:
                require(type(rid) is int and rid > 0, "status event has invalid request ID")
                status_events[rid].append(event)
            if kind == "bench_begin":
                require(active_rid is None, "nested benchmark begin in raw stream")
                require(type(rid) is int and rid > 0, "bench_begin request ID is invalid")
                active_rid = rid
                timed[rid] = {"begin": event, "samples": [], "end": None}
            elif kind == "sample":
                require(active_rid is not None and rid == active_rid,
                        "sample arrived outside or under wrong benchmark request")
                timed[active_rid]["samples"].append(event)
            elif kind == "bench_end":
                require(active_rid is not None and rid == active_rid,
                        "bench_end arrived outside or under wrong benchmark request")
                require(timed[active_rid]["end"] is None, "duplicate bench_end")
                timed[active_rid]["end"] = event
                active_rid = None
            events.append(event)

    require(not pending, "UART stream ends with an incomplete RX JSON record")
    require(active_rid is None, "UART stream ends inside a timed benchmark")
    require(not tx_during_window, "raw UART contains host TX during timed window")
    return {
        "events": events,
        "transactions": transactions,
        "status_events": dict(status_events),
        "timed": timed,
        "tx_during_window": tx_during_window,
    }


def status_bundle_from_raw(raw: dict, rid: int) -> dict:
    rows = raw["status_events"].get(rid, [])
    by_type = {}
    for event in rows:
        kind = event["type"]
        require(kind not in by_type, f"duplicate {kind} status event for request {rid}")
        by_type[kind] = event
    require(set(by_type) == set(STATUS_TYPES), f"request {rid}: incomplete status quartet")
    for event in by_type.values():
        require(event.get("request_id") == rid, f"request {rid}: status quartet correlation mismatch")
    return by_type


def verify_identity(bundle: dict, request_id: int) -> None:
    status, touch = bundle["status"], bundle["touch_status"]
    resource, ota = bundle["resource_status"], bundle["ota_status"]
    require(status.get("request_id") == request_id and status.get("mac") == MAC,
            f"request {request_id}: wrong live MAC/correlation")
    require(status.get("source") == SOURCE_COMMIT[:12] and status.get("source_dirty") is False and
            status.get("build_identity") == f"VISIONS_BUILD:{SOURCE_COMMIT[:12]}:clean:{SOURCE_TREE}",
            f"request {request_id}: live source/tree marker mismatch")
    expected_hardware = {
        "board": "ESP32-2432S028R-ILI9341", "chip": "ESP32-D0WD-V3", "cores": 2,
        "cpu_mhz": 240, "flash_hz": 40000000, "flash_bytes": 4194304,
        "psram_bytes": 0, "lcd_hz": 40000000, "width": 320, "height": 240, "rotation": 5,
    }
    for key, value in expected_hardware.items():
        require(status.get(key) == value, f"request {request_id}: hardware field {key} mismatch")
    require(status.get("ready") is True and status.get("failure") == "" and status.get("touch_ready") is True,
            f"request {request_id}: app/touch readiness failed")
    require(touch.get("input_drops") == status.get("input_drops"),
            f"request {request_id}: touch loss counter does not correlate")
    require(resource.get("scene") == status.get("scene") and resource.get("uart_driver_tx_bytes") == 0,
            f"request {request_id}: resource scene/TX buffer mismatch")
    require(ota.get("source_commit") == SOURCE_COMMIT and ota.get("source_tree_sha256") == SOURCE_TREE and
            ota.get("image_state") == 2 and ota.get("state_result") == 0 and
            ota.get("qualification_reject") is False and ota.get("running_offset") == 0x190000 and
            ota.get("selected_offset") == 0x190000 and ota.get("inactive_offset") == 0x10000 and
            ota.get("slot_bytes") == 1572864,
            f"request {request_id}: source244 VALID slot identity mismatch")


def verify_input_freeze(result: dict) -> list[dict]:
    frozen = result.get("prelaunch_host_freeze")
    require(type(frozen) is dict and bool(frozen), "missing recorded prelaunch host freeze object")
    require(result.get("postrun_host_freeze") == "PASS_UNCHANGED", "adapter did not report postrun freeze PASS")
    checks = []
    for relative, recorded in sorted(frozen.items()):
        require(type(recorded) is dict and set(recorded) == {"sha256", "mtime_ns", "bytes"},
                "unexpected recorded freeze fields for " + relative)
        require(type(recorded["bytes"]) is int and type(recorded["mtime_ns"]) is int and
                type(recorded["sha256"]) is str,
                "recorded freeze field types invalid for " + relative)
        path = ROOT / Path(relative)
        require(path.is_file(), "frozen input no longer exists: " + relative)
        actual = {"sha256": sha256(path), "mtime_ns": path.stat().st_mtime_ns, "bytes": path.stat().st_size}
        require(actual == recorded, "frozen input differs from prelaunch snapshot: " + relative)
        checks.append({"path": relative, "bytes": actual["bytes"], "sha256": actual["sha256"],
                       "mtime_ns": actual["mtime_ns"], "unchanged": True})
    require(bool(checks), "capture's recorded input freeze contained no entries")
    return checks


def verify_rgb565_png(record: dict) -> None:
    png_path = ORACLES / record["png"]
    raw_path = ORACLES / record["rgb565le"]
    require(sha256(png_path) == record["png_sha256"], "native oracle PNG hash mismatch: " + record["png"])
    require(sha256(raw_path) == record["rgb565le_sha256"], "native RGB565 oracle hash mismatch: " + record["rgb565le"])
    rgb565 = raw_path.read_bytes()
    require(len(rgb565) == 320 * 240 * 2, "native RGB565 endpoint byte size mismatch")
    pixels = []
    for (value,) in struct.iter_unpack("<H", rgb565):
        r5, g6, b5 = (value >> 11) & 31, (value >> 5) & 63, value & 31
        pixels.append((r5 * 255 // 31, g6 * 255 // 63, b5 * 255 // 31))
    with Image.open(png_path) as image:
        require(image.size == (320, 240), "native oracle endpoint dimensions mismatch")
        require(image.convert("RGB").tobytes() == bytes(channel for pixel in pixels for channel in pixel),
                "PNG preview differs from its RGB565 endpoint")


def verify_all() -> dict:
    result = load_json(RESULTS)
    native = load_json(NATIVE_MANIFEST)
    package = load_json(PACKAGE_MANIFEST)
    receipt = load_json(INSTALL_RECEIPT)

    require(result.get("outcome") == "CAPTURED_AND_AUDITED", "capture result is not successful/audited")
    require(result.get("target") == {"mac": MAC, "port": "COM28", "source_commit": SOURCE_COMMIT,
                                    "source_tree_sha256": SOURCE_TREE, "image_sha256": APP_SHA256},
            "result target identity differs from the qualified new board/app")
    require(result.get("dtr") is False and result.get("rts") is False, "capture DTR/RTS were not both low")
    require(result.get("samples_per_cohort") == 96 and result.get("warmup_frames") == 30,
            "capture sample/warmup count differs")
    require(package.get("files", {}).get("firmware/firmware.bin", {}).get("sha256") == APP_SHA256 and
            sha256(PACKAGE_MANIFEST.parent / "firmware/firmware.bin") == APP_SHA256 and
            sha256(PACKAGE_MANIFEST) == result["package"]["manifest_sha256"] and
            result["package"].get("source_commit") == SOURCE_COMMIT and
            result["package"].get("source_tree_sha256") == SOURCE_TREE and
            result["package"].get("image_sha256") == APP_SHA256 and
            result["package"].get("image_bytes") == 986112,
            "new-board app package hash does not match result")
    require(receipt.get("outcome") == "PASS" and receipt.get("expected_mac") == MAC and
            result["installation"].get("outcome") == "PASS" and
            result["installation"].get("expected_mac") == MAC and
            result["installation"].get("image_sha256") == APP_SHA256 and
            sha256(INSTALL_RECEIPT) == result["installation"]["sha256"],
            "retained normal resident qualification receipt differs")
    require(sha256(NATIVE_MANIFEST) == result["native_oracles"]["sha256"], "native manifest hash mismatch")
    require(native.get("scope") == "NATIVE HOST SOFTWARE ORACLES; no physical FPS/LCD/optical result" and
            native.get("profile") == "fixed-N1" and native.get("samples") == 96 and
            native.get("warmup_frames") == 30 and native.get("endpoint_app_steps") == 126 and
            native.get("target_mac") == MAC and native.get("package_source_commit") == SOURCE_COMMIT and
            native.get("package_source_tree_sha256") == SOURCE_TREE and
            native.get("package_image_sha256") == APP_SHA256,
            "native manifest lineage or scope mismatch")
    native_exe = Path(native["native_executable"])
    native_commands = ORACLES / "native-commands.jsonl"
    require(native_exe.resolve() == (ROOT / "out/pr-scenes-batch-native001/Release/visions.exe").resolve() and
            sha256(native_exe) == native.get("native_executable_sha256") and
            sha256(native_commands) == native.get("native_commands_sha256"),
            "native executable or native command log differs from manifest lineage")

    freeze_checks = verify_input_freeze(result)
    host_fingerprint = result.get("firmware_source_fingerprint_before")
    require(host_fingerprint == result.get("firmware_source_fingerprint_after") ==
            {"tree": SOURCE_TREE, "dirty": False}, "recorded firmware tree before/after differs")
    fingerprint_helper = ROOT / "tools/source_tree_fingerprint.py"
    spec = importlib.util.spec_from_file_location("analysis_source_fingerprint", fingerprint_helper)
    require(spec is not None and spec.loader is not None, "pinned source fingerprint helper is unavailable")
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    exec(compile(fingerprint_helper.read_bytes(), str(fingerprint_helper), "exec"), module.__dict__)
    current_tree, current_dirty = module.source_tree_sha256(ROOT), module.source_tree_dirty(ROOT)
    require(current_tree == SOURCE_TREE and current_dirty is False,
            "current firmware source fingerprint differs from frozen source244")

    raw = read_uart()
    require(sha256(UART) == result.get("raw_uart_sha256"), "raw UART file hash differs from result")
    audit = result.get("raw_uart_audit", {})
    require(raw["transactions"] == audit.get("transactions"), "raw TX transaction replay differs from result")
    require(len(raw["transactions"]) == 26 and len(raw["timed"]) == 3 and
            len(raw["tx_during_window"]) == 0, "raw transaction/window counts do not match the bounded plan")
    require(audit.get("timed_windows") == 3 and audit.get("samples") == 288 and
            audit.get("tx_during_window") == 0 and audit.get("correlated_status_quartets") == 26,
            "adapter's own raw audit counters differ from independent counts")
    transaction_ids = [item["request_id"] for item in raw["transactions"]]
    require(len(set(transaction_ids)) == len(transaction_ids) and
            set(raw["status_events"]) == set(transaction_ids),
            "host transaction IDs do not have exactly correlated raw status quartets")
    require(len(result.get("cohorts", [])) == 3, "result does not contain three cohorts")

    for rid, quartet in raw["status_events"].items():
        require(len(quartet) == 4 and Counter(event["type"] for event in quartet) == Counter(STATUS_TYPES),
                f"request {rid}: status quartet type counts differ")
        bundle = status_bundle_from_raw(raw, rid)
        verify_identity(bundle, rid)

    initial = status_bundle_from_raw(raw, 93000)
    require(initial == result.get("initial_status"), "initial live status quartet differs from retained result")
    final_rid = max(raw["status_events"])
    final = status_bundle_from_raw(raw, final_rid)
    require(final == result.get("final_status"), "final live status quartet differs from retained result")

    manifest_index = {}
    for record in native.get("records", []):
        key = (record.get("scene"), record.get("preset"), record.get("palette"),
               record.get("seed"), record.get("steps"))
        require(key not in manifest_index, "duplicate native endpoint key")
        manifest_index[key] = record
        verify_rgb565_png(record)

    metrics = []
    replayed_cohorts = []
    for ordinal, (cohort, expected_case) in enumerate(zip(result["cohorts"], REQUIRED_CASES)):
        case = cohort["case"]
        scene, preset, palette, seed = expected_case
        require((case.get("scene"), case.get("preset"), case.get("palette"), case.get("seed")) == expected_case,
                f"cohort {ordinal}: case is outside the three-case plan")
        require(case.get("ordinal") == ordinal and case.get("samples") == 96 and
                case.get("warmup_frames") == 30 and case.get("bench_steps") == 1 and
                case.get("batch_updates") is True,
                f"cohort {ordinal}: workload differs from fixed-N1 plan")
        begin = cohort["begin"]
        rid = begin.get("request_id")
        require(type(rid) is int and rid in raw["timed"], f"cohort {ordinal}: raw timed request is missing")
        wire = raw["timed"][rid]
        require(wire["begin"] == begin and wire["end"] == cohort["end"] and
                wire["samples"] == cohort["samples"],
                f"cohort {ordinal}: raw wire begin/sample/end differs from retained cohort")
        require(begin.get("source") == SOURCE_COMMIT[:12] and begin.get("scene") == scene and
                begin.get("samples") == 96 and begin.get("warmup") == 30 and
                begin.get("simulation") == "one-fixed-step-per-present" and
                begin.get("steps_per_present") == 1 and begin.get("dt") == 0.016666667,
                f"cohort {ordinal}: timed begin context invalid")
        require(len(wire["samples"]) == 96 and [s.get("i") for s in wire["samples"]] == list(range(96)) and
                all(s.get("request_id") == rid for s in wire["samples"]),
                f"cohort {ordinal}: sample order/correlation invalid")
        end = cohort["end"]
        require(end.get("samples") == 96 and end.get("external_commands") == 0 and
                end.get("telemetry_drops") == 0 and end.get("frame_hash_scope") == "post-window-software-raster" and
                end.get("app_step_end") == 126,
                f"cohort {ordinal}: end status/hash scope invalid")
        require(cohort["configured_status"] == status_bundle_from_raw(raw, cohort["configured_status"]["status"]["request_id"]),
                f"cohort {ordinal}: configured status bundle does not match wire")
        require(cohort["post_status"] == status_bundle_from_raw(raw, cohort["post_status"]["status"]["request_id"]),
                f"cohort {ordinal}: post status bundle does not match wire")
        require(cohort["configured_status"]["status"].get("scene") == scene and
                cohort["configured_status"]["status"].get("model") == "default" and
                cohort["configured_status"]["status"].get("paused") is False and
                cohort["post_status"]["status"].get("step") == 126,
                f"cohort {ordinal}: configured/post status state differs")

        native_key = (scene, preset, palette, seed, 126)
        require(native_key in manifest_index, f"cohort {ordinal}: native endpoint pair is absent")
        native_record = manifest_index[native_key]
        require(end.get("frame_hash") == native_record.get("frame_hash") and
                end.get("state_hash") == native_record.get("state_hash") and
                cohort.get("native_oracle", {}).get("frame_hash") == native_record.get("frame_hash") and
                cohort.get("native_oracle", {}).get("state_hash") == native_record.get("state_hash"),
                f"cohort {ordinal}: native endpoint pair does not match target software endpoint")

        sample_rows = cohort["samples"]
        sample_metrics = {field: [row[field] for row in sample_rows] for field in TIMINGS + MEMORY_METRICS}
        for field, values in sample_metrics.items():
            require(len(values) == 96 and all(type(value) is int and value >= 0 for value in values),
                    f"cohort {ordinal}: malformed sample metric {field}")
        interval = sample_metrics["interval_us"]
        interval_remainder = [row["interval_us"] - row["sim_us"] - row["present_us"] for row in sample_rows]
        require(all(value >= 0 for value in interval_remainder),
                f"cohort {ordinal}: sim plus pipeline duration exceeds the measured interval")
        require(all(s["steps"] == 1 and s["generated_pixels"] == 76800 and
                    s["transmitted_pixels"] == 76800 and s["submissions"] == 15 and
                    s["skipped_tiles"] == 0 for s in sample_rows),
                f"cohort {ordinal}: fixed full-frame work differs")
        summaries = {field: distribution(values) for field, values in sample_metrics.items()}
        recorded_summary = cohort["summary"]
        require(recorded_summary.get("interval_p50_us") == summaries["interval_us"]["p50"] and
                recorded_summary.get("interval_p95_us") == summaries["interval_us"]["p95"] and
                recorded_summary.get("interval_p99_us") == summaries["interval_us"]["p99"] and
                recorded_summary.get("interval_max_us") == summaries["interval_us"]["max"] and
                recorded_summary.get("minimum_heap_free") == summaries["heap_free"]["min"] and
                recorded_summary.get("minimum_largest_block") == summaries["largest_block"]["min"],
                f"cohort {ordinal}: retained summary differs from independent sample recompute")
        thresholds = {}
        for fps in THRESHOLDS:
            budget_us = math.floor(1_000_000 / fps)
            count = sum(value <= budget_us for value in interval)
            thresholds[str(fps)] = {"budget_us": budget_us, "met": count, "total": len(interval),
                                    "percent": round(100 * count / len(interval), 3)}

        status = cohort["configured_status"]["status"]
        post = cohort["post_status"]["status"]
        resource = cohort["configured_status"]["resource_status"]
        metrics.append({
            "scene": scene, "name": case["name"], "preset": preset, "palette": palette, "seed": seed,
            "request_id": rid, "frame_hash": end["frame_hash"], "state_hash": end["state_hash"],
            "samples": 96, "warmup_frames": 30, "final_app_step": 126,
            "software_rate_fps_from_mean_interval": round(1_000_000 / summaries["interval_us"]["mean"], 4),
            "timings": {field: summaries[field] for field in TIMINGS},
            "interval_remainder_after_sim_and_present_us": distribution(interval_remainder),
            "thresholds": thresholds,
            "memory_samples": {field: summaries[field] for field in MEMORY_METRICS},
            "status_memory": {
                "heap_free_configured_bytes": status["heap_free"], "heap_min_configured_bytes": status["heap_min"],
                "heap_min_post_bytes": post["heap_min"], "largest_block_configured_bytes": status["largest_block"],
                "loop_stack_hwm_configured_bytes": status["loop_stack_hwm_bytes"],
                "loop_stack_hwm_post_bytes": post["loop_stack_hwm_bytes"],
                "worker_stack_hwm_configured_bytes": status["worker_stack_hwm_bytes"],
                "worker_stack_hwm_post_bytes": post["worker_stack_hwm_bytes"],
                "arena_used_bytes": status["arena_used"], "arena_capacity_bytes": status["arena_capacity"],
                "scene_object_heap_bytes": resource["scene_object_heap_bytes"],
                "app_object_heap_bytes": resource["app_object_heap_bytes"],
                "arena_heap_bytes": resource["arena_heap_bytes"],
                "strip_heap_bytes": resource["strip_heap_bytes"],
                "benchmark_static_bytes": resource["benchmark_static_bytes"],
            },
        })
        replayed_cohorts.append({"scene": scene, "request_id": rid, "samples": len(wire["samples"]),
                                 "raw_begin_sample_end_equals_results": True,
                                 "native_frame_and_state_hash_pair_exact": True})

    require(set(raw["timed"]) == {c["request_id"] for c in replayed_cohorts},
            "raw benchmark request set differs from result cohorts")
    require(len(manifest_index) == 3, "native manifest has unexpected endpoint count")

    pooled = [sample["interval_us"] for cohort in result["cohorts"] for sample in cohort["samples"]]
    aggregate = {"samples": len(pooled), "scope": "pooled equally sampled three selected scenes; not a single-scene FPS claim",
                 "interval_us": distribution(pooled), "thresholds": {}}
    for fps in THRESHOLDS:
        budget_us = math.floor(1_000_000 / fps)
        count = sum(value <= budget_us for value in pooled)
        aggregate["thresholds"][str(fps)] = {"budget_us": budget_us, "met": count, "total": len(pooled),
                                             "percent": round(100 * count / len(pooled), 3)}

    old_negative_hashes = {"results_sha256": sha256(OLD_FAILED_RESULTS), "uart_sha256": sha256(OLD_FAILED_UART)}
    require(old_negative_hashes == {"results_sha256": OLD_NEGATIVE_RESULTS_SHA256,
                                   "uart_sha256": OLD_NEGATIVE_UART_SHA256},
            "capture-001 pre-cohort negative evidence changed")

    return {
        "schema": 1,
        "scope": "Independent read-only replay of new-board capture-002; software timing and native software endpoint checks only.",
        "identity": {"mac": MAC, "source_commit": SOURCE_COMMIT, "source_tree_sha256": SOURCE_TREE,
                     "app_sha256": APP_SHA256, "port": "COM28", "dtr": False, "rts": False,
                     "hardware": result["initial_status"]["status"]},
        "integrity": {
            "result_sha256": sha256(RESULTS), "raw_uart_sha256": sha256(UART),
            "native_manifest_sha256": sha256(NATIVE_MANIFEST),
            "package_manifest_sha256": sha256(PACKAGE_MANIFEST),
            "install_receipt_sha256": sha256(INSTALL_RECEIPT),
            "native_executable_sha256": native["native_executable_sha256"],
            "recorded_input_freeze_entries": len(freeze_checks),
            "input_freeze_verified_currently": True,
            "input_freeze_checks": freeze_checks,
            "recorded_postrun_freeze": result["postrun_host_freeze"],
            "firmware_fingerprint_before_after": host_fingerprint,
            "current_firmware_fingerprint": {"tree": current_tree, "dirty": current_dirty},
            "raw_uart_transactions": len(raw["transactions"]),
            "correlated_status_quartets": len(raw["status_events"]),
            "raw_tx_during_timed_windows": len(raw["tx_during_window"]),
            "raw_samples": sum(len(group["samples"]) for group in raw["timed"].values()),
            "old_capture001_negative_preserved": old_negative_hashes,
            "native_png_rgb565_pairs_verified": len(native["records"]),
        },
        "analysis_method": {
            "percentile": "Nearest rank: sorted[ceil(p*N/100)-1]; P50 is lower central sample for even N.",
            "threshold": "A sample meets a target only when interval_us <= floor(1,000,000/target_fps). Counts use actual measured N.",
            "fps": "Equivalent software cadence is 1,000,000 divided by arithmetic mean interval_us; not physical LCD scanout.",
            "timings": "Pipeline phase metrics are separately reported; raster/main/worker/join and submit/wait/ownership/completion overlap or nest and must not be summed.",
            "interval_remainder": "interval_us minus sim_us minus present_us is an arithmetic remainder outside those separately measured windows; it is not a direct measurement of one phase.",
            "stack": "Reported *_stack_hwm_bytes values are the firmware's high-water telemetry fields, not inferred stack allocation/use.",
            "comparison": "No cross-board gain is claimed; historical source-7 N1 and source-244 N4 contexts differ from this source-244 new-board N1 capture.",
        },
        "raw_replay": replayed_cohorts,
        "scenes": metrics,
        "pooled_selected_scenes": aggregate,
    }


def font(size: int, bold: bool = False) -> ImageFont.ImageFont:
    candidates = [
        Path("C:/Windows/Fonts/segoeuib.ttf" if bold else "C:/Windows/Fonts/segoeui.ttf"),
        Path("C:/Windows/Fonts/arialbd.ttf" if bold else "C:/Windows/Fonts/arial.ttf"),
    ]
    for path in candidates:
        if path.is_file():
            return ImageFont.truetype(str(path), size)
    return ImageFont.load_default()


def make_contact_sheet(analysis: dict) -> Path:
    width, height = 1580, 760
    canvas = Image.new("RGB", (width, height), "#101821")
    draw = ImageDraw.Draw(canvas)
    draw.rectangle((0, 0, width, 78), fill="#7d2730")
    draw.text((32, 20), "HOST SOFTWARE RASTER ENDPOINTS — NOT LCD OR OPTICAL CAPTURES",
              fill="white", font=font(29, True))
    gap, panel_width = 24, 496
    start_x, panel_y = 22, 104
    for i, item in enumerate(analysis["scenes"]):
        x = start_x + i * (panel_width + gap)
        draw.rounded_rectangle((x, panel_y, x + panel_width, 694), radius=12,
                               fill="#1d2a37", outline="#40566b", width=2)
        native_record = next(r for r in load_json(NATIVE_MANIFEST)["records"]
                             if r["scene"] == item["scene"])
        with Image.open(ORACLES / native_record["png"]) as image:
            preview = image.convert("RGB").resize((480, 360), Image.Resampling.NEAREST)
        canvas.paste(preview, (x + 8, panel_y + 8))
        interval = item["timings"]["interval_us"]
        title_y = panel_y + 380
        draw.text((x + 14, title_y), item["name"], fill="#f3f7fb", font=font(25, True))
        draw.text((x + 14, title_y + 38),
                  f"{item['scene']}  P{item['preset']} / palette {item['palette']}",
                  fill="#c6d7e8", font=font(17))
        draw.text((x + 14, title_y + 69),
                  f"p50 {interval['p50']:,} µs   p95 {interval['p95']:,} µs   max {interval['max']:,} µs",
                  fill="#b9d7bc", font=font(16, True))
        draw.text((x + 14, title_y + 97), f"frame {item['frame_hash']}  state {item['state_hash']}",
                  fill="#c6d7e8", font=font(14))
    draw.text((30, 715),
              "Native exe software raster at App step 126; hashes match captured bench_end. No panel readback, scanout, or optical timing.",
              fill="#f1c9a6", font=font(18, True))
    output = HERE / "native-endpoint-contact-sheet.png"
    canvas.save(output, format="PNG", optimize=True)
    return output


def md_table(headers: list[str], rows: list[list[object]]) -> str:
    text = ["| " + " | ".join(headers) + " |", "| " + " | ".join("---" for _ in headers) + " |"]
    text.extend("| " + " | ".join(str(value) for value in row) + " |" for row in rows)
    return "\n".join(text)


def write_reports(analysis: dict, contact_sheet: Path) -> None:
    scene_rows = []
    threshold_rows = []
    resource_rows = []
    phase_sections = []
    for item in analysis["scenes"]:
        stat = item["timings"]["interval_us"]
        scene_rows.append([item["name"], f"{stat['mean']:,.1f}", f"{stat['p50']:,}", f"{stat['p95']:,}",
                           f"{stat['p99']:,}", f"{stat['max']:,}",
                           f"{item['software_rate_fps_from_mean_interval']:.2f}"])
        threshold_rows.append([item["name"]] + [
            f"{item['thresholds'][str(fps)]['met']}/{item['thresholds'][str(fps)]['total']}"
            for fps in THRESHOLDS])
        mem, sample_heap = item["status_memory"], item["memory_samples"]
        resource_rows.append([
            item["name"], f"{sample_heap['heap_free']['min']:,}", f"{sample_heap['heap_free']['mean']:,.1f}",
            f"{sample_heap['largest_block']['min']:,}", f"{mem['heap_min_configured_bytes']:,} → {mem['heap_min_post_bytes']:,}",
            f"{mem['loop_stack_hwm_configured_bytes']:,}/{mem['loop_stack_hwm_post_bytes']:,}",
            f"{mem['worker_stack_hwm_configured_bytes']:,}/{mem['worker_stack_hwm_post_bytes']:,}",
            f"{mem['arena_used_bytes']:,}/{mem['arena_capacity_bytes']:,}",
            f"{mem['scene_object_heap_bytes']:,}+{mem['app_object_heap_bytes']:,}+{mem['arena_heap_bytes']:,}",
            f"{mem['strip_heap_bytes']}", f"{mem['benchmark_static_bytes']:,}",
        ])
        rows = []
        for field in TIMINGS[1:]:
            dist = item["timings"][field]
            rows.append([field.removesuffix("_us"), f"{dist['mean']:,.1f}", f"{dist['p50']:,}",
                         f"{dist['p95']:,}", f"{dist['p99']:,}", f"{dist['max']:,}"])
        remainder = item["interval_remainder_after_sim_and_present_us"]
        rows.append(["interval remainder after sim + present", f"{remainder['mean']:,.1f}",
                     f"{remainder['p50']:,}", f"{remainder['p95']:,}",
                     f"{remainder['p99']:,}", f"{remainder['max']:,}"])
        phase_sections.append(f"### {item['name']} / `{item['scene']}`\n\n" +
                              md_table(["Phase metric", "mean µs", "p50", "p95", "p99", "max"], rows))

    pooled = analysis["pooled_selected_scenes"]
    pooled_stat = pooled["interval_us"]
    lines = [
        "# New-board source-244 fixed-N1 baseline — independent replay",
        "",
        "**Finding:** source-reported software cadence was equivalent to "
        + "; ".join(f"{s['software_rate_fps_from_mean_interval']:.2f} fps in {s['name']}"
                     for s in analysis["scenes"])
        + ". The result depends strongly on scene. This is the pre-optimization baseline; it is not a physical LCD frame-rate or scanout measurement.",
        "",
        f"Target `{MAC}`; source `{SOURCE_COMMIT[:12]}`; app SHA `{APP_SHA256}`. Run result: `CAPTURED_AND_AUDITED`, "
        f"3 cohorts, 96 samples each, 30 warmup frames each, fixed N1/batch1. DTR/RTS low. "
        f"Independent checks verified {analysis['integrity']['recorded_input_freeze_entries']} frozen input files, "
        f"{analysis['integrity']['correlated_status_quartets']} correlated status quartets, "
        f"288 timed samples, zero host TX during timed windows, and 3 exact native frame/state hash pairs.",
        "",
        "## Software interval results",
        "",
        md_table(["Scene", "mean µs", "p50 µs", "p95 µs", "p99 µs", "max µs", "equiv. fps"], scene_rows),
        "",
        "Percentiles use nearest-rank `sorted[ceil(p·N)-1]`; at even N the P50 is the lower central sample. "
        "Equivalent FPS is `1,000,000 / arithmetic-mean interval`; it is a software cadence measure.",
        "",
        "### Samples meeting target frame budgets",
        "",
        md_table(["Scene"] + [f"{fps} fps ≤ {math.floor(1_000_000/fps):,} µs" for fps in THRESHOLDS], threshold_rows),
        "",
        "A sample counts only when its source-reported `interval_us` is at or below the floor of the target budget. "
        "The denominator is the exact 96 samples per scene (288 pooled); the table reports raw `met/total` counts.",
        "",
        "Pooled across the three selected scenes: mean interval "
        f"{pooled_stat['mean']:,.1f} µs; nearest-rank p50/p95/p99/max "
        f"{pooled_stat['p50']:,}/{pooled_stat['p95']:,}/{pooled_stat['p99']:,}/{pooled_stat['max']:,} µs. "
        "Pooled threshold counts: " + ", ".join(
            f"{fps} fps {pooled['thresholds'][str(fps)]['met']}/{pooled['thresholds'][str(fps)]['total']}"
            for fps in THRESHOLDS) + ". This pooled view is not a single-scene FPS claim.",
        "",
        "## Phase timings",
        "",
        "The total inter-present `interval_us` is the primary cadence observation. Phase columns below are independent metrics, not additive budgets: rendering overlaps outstanding DMA; main/worker/join are nested render measurements; ownership/completion/wait are overlapping pipeline observations. `present_us` is the pipeline call duration. Summing these values would double-count work. The final row is the arithmetic remainder `interval_us − sim_us − present_us`; it includes time outside the two separately timed regions and is not a directly instrumented phase.",
        "",
        *phase_sections,
        "",
        "## Memory and stack telemetry",
        "",
        md_table(["Scene", "sample free heap min B", "sample free heap mean B", "largest block min B",
                  "heap min configured→post B", "loop stack HWM configured/post B",
                  "worker stack HWM configured/post B", "arena used/capacity B",
                  "scene+app+arena allocated B", "strip blocks B", "benchmark static B"], resource_rows),
        "",
        "Per-sample free heap/largest-block values come from benchmark samples. `heap_min` is the firmware's lifetime minimum-free-heap field; the status pair shows its before/after values. Stack columns preserve the firmware's reported `*_stack_hwm_bytes` fields without inferring allocation or headroom. Resource allocations are live allocator block sizes; driver/RTOS overhead is additional per firmware scope.",
        "",
        "## Native software endpoint contact sheet",
        "",
        f"![Three native software endpoint previews; not LCD captures]({contact_sheet.name})",
        "",
        "Each panel is the retained host-native RGB565 software raster at App step 126. Its frame and state hashes match that scene's physical capture `bench_end`. This is a software endpoint oracle: it does not show LCD GRAM, panel scanout, camera pixels, optical cadence, or live new-board panel output.",
        "",
        "## Independent replay and provenance",
        "",
        f"- `results.json` SHA-256: `{analysis['integrity']['result_sha256']}`",
        f"- `uart.jsonl` SHA-256: `{analysis['integrity']['raw_uart_sha256']}`",
        f"- Native manifest SHA-256: `{analysis['integrity']['native_manifest_sha256']}`",
        f"- New-board app SHA-256: `{APP_SHA256}`; native exe SHA-256: `{analysis['integrity']['native_executable_sha256']}`",
        f"- Host freeze: all {analysis['integrity']['recorded_input_freeze_entries']} actual recorded entries were individually checked for exact `sha256`, `mtime_ns`, and `bytes`; the capture records `PASS_UNCHANGED` after close. Current firmware fingerprint also matches `{SOURCE_TREE}` and is clean.",
        f"- Earlier `capture-001` remains the zero-cohort negative: results SHA `{OLD_NEGATIVE_RESULTS_SHA256}`, UART SHA `{OLD_NEGATIVE_UART_SHA256}`.",
        "- No cross-board gain is claimed. Historical old-board source-7 N1 and source-244 N4 baselines have different board/source/workload contexts and cannot be subtracted from or ranked against this new-board source-244 N1 run.",
        "",
        "The machine-readable replay is [replay-analysis.json](replay-analysis.json). The reproducible independent parser is [replay_analysis.py](replay_analysis.py).",
        "",
    ]
    (HERE / "report.md").write_text("\n".join(lines), encoding="utf-8", newline="\n")
    (HERE / "replay-analysis.json").write_text(json.dumps(analysis, indent=2, sort_keys=True) + "\n",
                                                encoding="utf-8", newline="\n")
    with (HERE / "scene-summary.csv").open("w", encoding="utf-8", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(["scene", "mean_interval_us", "p50_us", "p95_us", "p99_us", "max_us",
                         "equivalent_software_fps", "12fps_met", "20fps_met", "24fps_met", "28fps_met", "30fps_met"])
        for item in analysis["scenes"]:
            stat = item["timings"]["interval_us"]
            writer.writerow([item["scene"], stat["mean"], stat["p50"], stat["p95"], stat["p99"], stat["max"],
                             item["software_rate_fps_from_mean_interval"]] +
                            [f"{item['thresholds'][str(fps)]['met']}/{item['thresholds'][str(fps)]['total']}"
                             for fps in THRESHOLDS])


def main() -> None:
    HERE.mkdir(parents=True, exist_ok=True)
    analysis = verify_all()
    contact_sheet = make_contact_sheet(analysis)
    write_reports(analysis, contact_sheet)
    print("independent replay PASS")
    print("scenes:")
    for scene in analysis["scenes"]:
        intervals = scene["timings"]["interval_us"]
        print(f"  {scene['scene']}: mean={intervals['mean']:.3f} us, p50={intervals['p50']} us, "
              f"p95={intervals['p95']} us, p99={intervals['p99']} us, max={intervals['max']} us, "
              f"equivalent={scene['software_rate_fps_from_mean_interval']:.4f} fps")
    print(f"freeze entries verified: {analysis['integrity']['recorded_input_freeze_entries']}")
    print(f"raw windows/samples/no-TX: {analysis['integrity']['correlated_status_quartets']} quartets / "
          f"{analysis['integrity']['raw_samples']} samples / "
          f"{analysis['integrity']['raw_tx_during_timed_windows']} TX")
    print(f"contact sheet: {contact_sheet}")
    print(f"report: {HERE / 'report.md'}")


if __name__ == "__main__":
    main()
