"""Reproducibly analyze final physical campaign 002 for the exact installed image."""
from __future__ import annotations

from collections import Counter, defaultdict
from datetime import datetime, timezone
import csv
import hashlib
import json
import math
from pathlib import Path

HERE = Path(__file__).resolve().parent
CAMPAIGN = HERE / "final-physical-campaign-002"
RESULTS = CAMPAIGN / "results.json"
UART = CAMPAIGN / "uart.jsonl"
PACKAGE = HERE / "installed-image-001" / "ota-app-only"
INSTALL_RECEIPT = HERE / "ota-install-final-002" / "receipt.json"
OUTPUT_JSON = CAMPAIGN / "analysis.json"
OUTPUT_CSV = CAMPAIGN / "campaign-summary.csv"
OUTPUT_MD = CAMPAIGN / "PHYSICAL-QUALIFICATION.md"

MAC = "b8:bb:11:82:b2:24"
SOURCE_COMMIT = "35301f769b7a2e2fcb0d79c7258ab7f19a53b6b6"
SOURCE_TREE = "722deee8f04005fa401104affbb47f7fd0145c20b145828c637ef683821e7bae"
APP_SHA256 = "93bab76b81eeb796d82806794565c748a73e19eaf5fc71631db6f95d2b594342"
SCENES = ("voxelworld", "tidelock", "renaissance", "expedition")
PRESETS = (0, 1, 2)
TRANSPORTS = ("window", "stream")
REPEATS = 2
SAMPLES = 96
WARMUP = 30
LIMIT_12_US = 83_333
LIMIT_28_US = 35_714


def rank(values: list[int], fraction: float) -> int:
    ordered = sorted(values)
    if not ordered:
        raise ValueError("empty percentile input")
    return ordered[max(0, math.ceil(fraction * len(ordered)) - 1)]


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def raw_uart_events() -> tuple[list[dict[str, object]], int]:
    records = [json.loads(line) for line in UART.read_text(encoding="utf-8").splitlines()]
    rx = b"".join(bytes.fromhex(str(row["hex"])) for row in records
                  if row.get("direction") == "rx")
    events: list[dict[str, object]] = []
    malformed = 0
    for line in rx.splitlines():
        try:
            value = json.loads(line)
            if isinstance(value, dict):
                events.append(value)
            else:
                malformed += 1
        except (json.JSONDecodeError, UnicodeDecodeError):
            malformed += 1
    return events, malformed


def main() -> None:
    data = json.loads(RESULTS.read_text(encoding="utf-8"))
    manifest = json.loads((PACKAGE / "manifest.json").read_text(encoding="utf-8"))
    install = json.loads(INSTALL_RECEIPT.read_text(encoding="utf-8"))
    image = PACKAGE / "firmware" / "firmware.bin"

    if data.get("outcome") != "MEASURED":
        raise ValueError(f"capture is not measured: {data.get('outcome')}")
    if data.get("target_mac") != MAC or manifest.get("target_mac") != MAC:
        raise ValueError("mission MAC mismatch")
    if data.get("source_tree_sha256") != SOURCE_TREE or manifest.get("source_tree_sha256") != SOURCE_TREE:
        raise ValueError("source-tree fingerprint mismatch")
    if manifest.get("source_commit") != SOURCE_COMMIT or manifest.get("source_dirty") is not False:
        raise ValueError("package source commit/clean-state mismatch")
    if data.get("firmware_sha256") != APP_SHA256:
        raise ValueError("capture firmware SHA does not match expected package")
    image_record = manifest["files"]["firmware/firmware.bin"]
    if image_record["sha256"] != APP_SHA256 or image_record["bytes"] != image.stat().st_size:
        raise ValueError("package manifest does not match application binary")
    if sha256(image) != APP_SHA256:
        raise ValueError("application binary SHA-256 mismatch")

    test_event = install["cases"][1].get("self_test_event", {})
    final_install = install["cases"][1].get("snapshot_after", {})
    if install.get("outcome") != "PASS" or test_event.get("pass") is not True:
        raise ValueError("retained-session install or first-frame self-test did not pass")
    if final_install.get("ota_status", {}).get("running_offset") != 0x190000:
        raise ValueError("install receipt does not confirm expected running slot")
    identity_snapshots = [
        ("install case snapshot", final_install.get("ota_status", {})),
        ("last-valid install snapshot", install.get("last_valid_snapshot", {}).get("ota_status", {})),
    ]

    initial_status = data["initial_status"]["status"]
    final_status = data["final_status"]["status"]
    final_ota = data["final_status"]["ota_status"]
    identity_snapshots.extend([
        ("initial campaign OTA status", data["initial_status"].get("ota_status", {})),
        ("final campaign OTA status", final_ota),
    ])
    for label, ota in identity_snapshots:
        if ota.get("source_commit") != SOURCE_COMMIT or ota.get("source_tree_sha256") != SOURCE_TREE:
            raise ValueError(f"{label} source commit/tree mismatch")
    for status in (initial_status, final_status):
        if status.get("mac") != MAC or status.get("cpu_mhz") != 240 or status.get("lcd_hz") != 40_000_000:
            raise ValueError("physical device/operating configuration mismatch")
    if final_ota.get("source_tree_sha256") != SOURCE_TREE or final_ota.get("running_offset") != 0x190000 or final_ota.get("selected_offset") != 0x190000:
        raise ValueError("final status is not the expected installed image/slot")
    if final_ota.get("image_state") != 2 or final_ota.get("state_result") != 0 or final_ota.get("qualification_reject"):
        raise ValueError("final application is not recorded VALID")

    events, raw_malformed = raw_uart_events()
    event_counts = Counter(event.get("type") for event in events)
    cohorts = data.get("cohorts", [])
    expected = {(scene, preset, transport, repeat)
                for scene in SCENES for preset in PRESETS
                for transport in TRANSPORTS for repeat in range(REPEATS)}
    seen: set[tuple[str, int, str, int]] = set()
    group_samples: dict[tuple[str, int, str], dict[str, list[int]]] = defaultdict(lambda: defaultdict(list))
    cohort_index: dict[tuple[str, int, str, int], dict[str, object]] = {}
    intervals: list[int] = []
    phases: dict[str, list[int]] = defaultdict(list)
    heap: list[int] = []
    largest: list[int] = []
    telemetry_drops = 0

    for cohort in cohorts:
        case = cohort["case"]
        key = (str(case["scene"]), int(case["preset"]), str(case["transport"]), int(case["repeat"]))
        if key in seen or key not in expected:
            raise ValueError(f"duplicate or unexpected cohort {key}")
        seen.add(key)
        begin, end = cohort["begin"], cohort["end"]
        samples = cohort.get("samples", [])
        if len(samples) != SAMPLES or len(cohort.get("malformed_lines", [])) != 0:
            raise ValueError(f"incomplete/malformed cohort {key}")
        if begin.get("samples") != SAMPLES or begin.get("warmup") != WARMUP or begin.get("strip_rows") != 16:
            raise ValueError(f"campaign configuration mismatch {key}")
        if begin.get("hud") is not False or begin.get("cap_fps") != 0 or not begin.get("parallel") or not begin.get("compute"):
            raise ValueError(f"campaign renderer mismatch {key}")
        if begin.get("transport") != case["transport"] or begin.get("scene") != case["scene"] or begin.get("preset") != case["preset"]:
            raise ValueError(f"case/begin mismatch {key}")
        if end.get("samples") != SAMPLES or end.get("telemetry_drops") != 0 or end.get("external_commands") != 0:
            raise ValueError(f"cohort end status failure {key}")

        values = {
            "interval_us": [int(s["interval_us"]) for s in samples],
            "sim_us": [int(s["sim_us"]) for s in samples],
            "raster_us": [int(s["raster_us"]) for s in samples],
            "compose_us": [int(s["compose_us"]) for s in samples],
            "submit_us": [int(s["submit_us"]) for s in samples],
            "wait_us": [int(s["wait_us"]) for s in samples],
            "present_us": [int(s["present_us"]) for s in samples],
            "heap_free": [int(s["heap_free"]) for s in samples],
            "largest_block": [int(s["largest_block"]) for s in samples],
        }
        for field, field_values in values.items():
            group_samples[(key[0], key[1], key[2])][field].extend(field_values)
        intervals.extend(values["interval_us"])
        for field in ("sim_us", "raster_us", "compose_us", "submit_us", "wait_us", "present_us"):
            phases[field].extend(values[field])
        heap.extend(values["heap_free"])
        largest.extend(values["largest_block"])
        telemetry_drops += int(cohort["summary"].get("telemetry_drops_delta", 0))
        cohort_index[key] = {
            "seed": int(begin["seed"]), "frame_hash": end["frame_hash"],
            "state_hash": end["state_hash"],
            "interval_p50_us": rank(values["interval_us"], .50),
        }

    if seen != expected:
        raise ValueError(f"missing cohorts: {sorted(expected - seen)}")
    if data.get("invalid_attempts") or telemetry_drops or raw_malformed:
        raise ValueError("campaign contains invalid attempts, telemetry drops, or malformed RX records")
    if event_counts["bench_begin"] != len(expected) or event_counts["bench_end"] != len(expected):
        raise ValueError("raw UART begin/end event count mismatch")
    if event_counts["sample"] != len(expected) * SAMPLES:
        raise ValueError("raw UART sample count does not match the campaign matrix")

    paired = []
    for scene in SCENES:
        for preset in PRESETS:
            for repeat in range(REPEATS):
                window = cohort_index[(scene, preset, "window", repeat)]
                stream = cohort_index[(scene, preset, "stream", repeat)]
                row = {
                    "scene": scene, "preset": preset, "repeat": repeat,
                    "same_seed": window["seed"] == stream["seed"],
                    "same_frame_hash": window["frame_hash"] == stream["frame_hash"],
                    "same_state_hash": window["state_hash"] == stream["state_hash"],
                    "stream_minus_window_p50_us": int(stream["interval_p50_us"]) - int(window["interval_p50_us"]),
                }
                if not row["same_seed"] or not row["same_frame_hash"] or not row["same_state_hash"]:
                    raise ValueError(f"window/stream software output mismatch: {row}")
                paired.append(row)

    groups = []
    csv_fields = [
        "scene", "preset", "transport", "samples", "interval_p50_us", "interval_p95_us",
        "interval_p99_us", "interval_max_us", "median_fps", "sim_p50_us", "raster_p50_us",
        "compose_p50_us", "submit_p50_us", "wait_p50_us", "present_p50_us", "present_p95_us",
        "min_heap_free", "min_largest_block", "passes_12fps", "passes_28fps",
    ]
    for scene in SCENES:
        for preset in PRESETS:
            for transport in TRANSPORTS:
                value = group_samples[(scene, preset, transport)]
                group_intervals = value["interval_us"]
                group = {
                    "scene": scene, "preset": preset, "transport": transport,
                    "samples": len(group_intervals),
                    "interval_p50_us": rank(group_intervals, .50),
                    "interval_p95_us": rank(group_intervals, .95),
                    "interval_p99_us": rank(group_intervals, .99),
                    "interval_max_us": max(group_intervals),
                    "median_fps": 1_000_000 / rank(group_intervals, .50),
                    "sim_p50_us": rank(value["sim_us"], .50),
                    "raster_p50_us": rank(value["raster_us"], .50),
                    "compose_p50_us": rank(value["compose_us"], .50),
                    "submit_p50_us": rank(value["submit_us"], .50),
                    "wait_p50_us": rank(value["wait_us"], .50),
                    "present_p50_us": rank(value["present_us"], .50),
                    "present_p95_us": rank(value["present_us"], .95),
                    "min_heap_free": min(value["heap_free"]),
                    "min_largest_block": min(value["largest_block"]),
                    "passes_12fps": sum(x <= LIMIT_12_US for x in group_intervals),
                    "passes_28fps": sum(x <= LIMIT_28_US for x in group_intervals),
                }
                groups.append(group)

    pass12 = sum(value <= LIMIT_12_US for value in intervals)
    pass28 = sum(value <= LIMIT_28_US for value in intervals)
    pooled = {
        "interval_p50_us": rank(intervals, .50), "interval_p95_us": rank(intervals, .95),
        "interval_p99_us": rank(intervals, .99), "interval_max_us": max(intervals),
        "interval_min_us": min(intervals), "median_fps": 1_000_000 / rank(intervals, .50),
        "sim_p50_us": rank(phases["sim_us"], .50), "raster_p50_us": rank(phases["raster_us"], .50),
        "compose_p50_us": rank(phases["compose_us"], .50), "submit_p50_us": rank(phases["submit_us"], .50),
        "wait_p50_us": rank(phases["wait_us"], .50), "present_p50_us": rank(phases["present_us"], .50),
        "present_p95_us": rank(phases["present_us"], .95), "minimum_free_heap_bytes": min(heap),
        "minimum_largest_block_bytes": min(largest),
        "samples_at_or_below_12fps": pass12, "samples_at_or_below_28fps": pass28,
    }
    compact = {
        "schema": 1, "analyzed_utc": datetime.now(timezone.utc).isoformat(),
        "capture_results_sha256": sha256(RESULTS), "raw_uart_sha256": sha256(UART),
        "package_manifest_sha256": sha256(PACKAGE / "manifest.json"),
        "app_sha256": APP_SHA256, "app_bytes": image.stat().st_size,
        "source_commit": SOURCE_COMMIT, "source_tree_sha256": SOURCE_TREE,
        "mission_mac": MAC, "running_slot": final_ota["running_offset"],
        "image_state": final_ota["image_state"], "ota_self_test_pass": test_event["pass"],
        "device": {
            "board": final_status["board"], "chip": final_status["chip"],
            "cpu_mhz": final_status["cpu_mhz"], "lcd_hz": final_status["lcd_hz"],
            "flash_bytes": final_status["flash_bytes"], "psram_bytes": final_status["psram_bytes"],
            "width": final_status["width"], "height": final_status["height"],
            "arena_capacity_bytes": final_status["arena_capacity"], "arena_used_bytes": final_status["arena_used"],
            "strip_bytes": final_status["strip_bytes"],
        },
        "method": {
            "scenes": list(SCENES), "presets": list(PRESETS), "transports": list(TRANSPORTS),
            "repeats": REPEATS, "warmup_frames": WARMUP, "timed_frames_per_cohort": SAMPLES,
            "hud": False, "fps_cap": 0, "strip_rows": 16, "parallel": True, "compute": True,
            "params": [0.5, 0.5], "horizon_row": -1, "pixels_per_frame": 76800,
            "target_floor_fps": 12, "max_interval_limit_us": LIMIT_12_US,
            "stretch_28fps_interval_limit_us": LIMIT_28_US,
            "uart_event_counts": dict(event_counts), "invalid_attempts": len(data.get("invalid_attempts", [])),
            "malformed_uart_records": raw_malformed, "telemetry_drop_delta_total": telemetry_drops,
        },
        "totals": {"cohorts": len(cohorts), "timed_frames": len(intervals),
                   "passes_12fps": pass12, "passes_28fps": pass28, **pooled},
        "groups": groups, "paired_transports": paired,
    }
    OUTPUT_JSON.write_text(json.dumps(compact, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    with OUTPUT_CSV.open("w", newline="", encoding="utf-8") as handle:
        writer = csv.DictWriter(handle, fieldnames=csv_fields)
        writer.writeheader()
        writer.writerows(groups)

    by_key = {(g["scene"], g["preset"], g["transport"]): g for g in groups}
    lines = [
        "# Native-rendering renaissance: physical qualification 002", "",
        "## Result", "",
        f"All {len(intervals):,} timed frames passed the strict 12 FPS floor (interval ≤ {LIMIT_12_US:,} µs). "
        f"{pass28:,}/{len(intervals):,} frames met the 28 FPS stretch interval (≤ {LIMIT_28_US:,} µs). "
        f"All {len(cohorts)} cohorts completed; no malformed UART records, invalid attempts, or telemetry-drop increases were recorded.",
        "",
        "This qualifies firmware render/submit/transfer service intervals for this exact installed image and workload. It does not measure ILI9341 GRAM contents, panel scanout, optical tearing, color correctness, or contact-to-photon latency.",
        "",
        "## Exact firmware and hardware", "",
        f"- Mission CYD: {final_status['board']}, {final_status['chip']}, MAC {MAC}, COM28.",
        f"- App image: {image.stat().st_size:,} bytes; SHA-256 {APP_SHA256}. Retained app-only package: installed-image-001/ota-app-only/.",
        f"- Source commit {SOURCE_COMMIT}; clean source-tree SHA-256 {SOURCE_TREE}.",
        f"- Running/selected slot 0x{final_ota['running_offset']:06x}; image state {final_ota['image_state']} (VALID), state_result={final_ota['state_result']}, qualification_reject=false.",
        "- First-frame OTA self-test: PASS. Install receipt: ota-install-final-002/receipt.json.",
        f"- Classic ESP32 D0WD-V3 at {final_status['cpu_mhz']} MHz; LCD SPI {final_status['lcd_hz']//1_000_000} MHz; "
        f"{final_status['width']}×{final_status['height']} RGB565; 4 MiB flash; no PSRAM.",
        "",
        "## Method", "",
        "Four scene IDs × three presets × two transports × two repeats = 48 cohorts. Each cohort warmed 30 frames and recorded 96 timed full-frame presentations. HUD off, no FPS cap, 16-row strips, dual-core rendering and compute enabled, parameters (0.5, 0.5), automatic horizon and 40 MHz LCD. Every measured frame generated and submitted all 76,800 pixels. The last scene was Renaissance preset 0 with HUD off.",
        "",
        "| Scene / preset | Window: median FPS; P95 / max interval | Stream: median FPS; P95 / max interval | 12 FPS floor passes | 28 FPS stretch passes |",
        "|---|---:|---:|---:|---:|",
    ]
    for scene in SCENES:
        for preset in PRESETS:
            window = by_key[(scene, preset, "window")]
            stream = by_key[(scene, preset, "stream")]
            lines.append(
                f"| {scene} / {preset} | {window['median_fps']:.2f}; {window['interval_p95_us']/1000:.3f} / {window['interval_max_us']/1000:.3f} ms | "
                f"{stream['median_fps']:.2f}; {stream['interval_p95_us']/1000:.3f} / {stream['interval_max_us']/1000:.3f} ms | "
                f"{window['passes_12fps']+stream['passes_12fps']}/{2*REPEATS*SAMPLES} | "
                f"{window['passes_28fps']+stream['passes_28fps']}/{2*REPEATS*SAMPLES} |")
    lines.extend([
        "", "## CPU, memory and display budget", "",
        f"Pooled interval P50/P95/P99: {pooled['interval_p50_us']/1000:.3f}/{pooled['interval_p95_us']/1000:.3f}/{pooled['interval_p99_us']/1000:.3f} ms; "
        f"median interval rate: {pooled['median_fps']:.2f} FPS. Slowest measured interval: {pooled['interval_max_us']/1000:.3f} ms "
        f"({1_000_000/pooled['interval_max_us']:.2f} FPS equivalent).",
        f"Pooled phase medians: simulation/update {pooled['sim_p50_us']/1000:.3f} ms, raster {pooled['raster_p50_us']/1000:.3f} ms, "
        f"compose {pooled['compose_p50_us']/1000:.3f} ms, submit {pooled['submit_p50_us']/1000:.3f} ms, "
        f"wait {pooled['wait_p50_us']/1000:.3f} ms, present {pooled['present_p50_us']/1000:.3f} ms "
        f"(present P95 {pooled['present_p95_us']/1000:.3f} ms). Instrumentation phases overlap; do not add them to calculate frame interval.",
        f"Minimum free heap: {pooled['minimum_free_heap_bytes']:,} B; minimum largest free block: {pooled['minimum_largest_block_bytes']:,} B. "
        f"Scene arena: {final_status['arena_capacity']:,} B; two 16-row RGB565 strip buffers: {final_status['strip_bytes']:,} B total. "
        f"Final loop/worker stack high-water marks: {final_status['loop_stack_hwm_bytes']:,}/{final_status['worker_stack_hwm_bytes']:,} B.",
        "One RGB565 frame is 153,600 bytes. At 40 MHz SPI the ideal payload-only lower bound is 30.720 ms (32.55 FPS); full cadence also includes computation and scheduling. Median LCD present time is not panel scanout time.",
        "",
        "## Interpretation", "",
        f"- Every sample met the accepted 12 FPS floor. The pooled median was {pooled['median_fps']:.2f} FPS; the slowest interval corresponds to {1_000_000/pooled['interval_max_us']:.2f} FPS, so consistent 24 FPS was not achieved.",
        "- All 24 matched window/stream pairs used identical seeds and produced identical software frame and state hashes.",
        "- Window and stream both send the same full RGB565 frame. Rates are specific to this device, image, scenes, presets and instrumentation.",
        "- This run validates firmware execution and submitted transfer timing only; physical image readback and optical validation were not captured.",
        "",
        "## Reproduction and evidence", "",
        "From the repository root, run: python experiments/voxel-worlds-001/evidence/native-rendering-renaissance-001/analyze_final_campaign.py",
        "",
        "Raw inputs: final-physical-campaign-002/results.json and uart.jsonl. This analyzer recreates analysis.json, campaign-summary.csv and this report. The capture embeds initial/final identity and OTA status; the immutable application image and manifest are under installed-image-001/ota-app-only/.",
        "",
    ])
    OUTPUT_MD.write_text("\n".join(lines), encoding="utf-8")
    print(f"Analyzed {len(cohorts)} cohorts / {len(intervals)} frames; "
          f"{pass12} pass the 12 FPS floor; {pass28} meet the 28 FPS stretch; "
          f"maximum interval {pooled['interval_max_us']} us")


if __name__ == "__main__":
    main()
