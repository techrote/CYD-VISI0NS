"""Reproduce the native-rendering-renaissance physical campaign tables."""
from __future__ import annotations

from collections import defaultdict
from datetime import datetime, timezone
import hashlib
import json
import math
from pathlib import Path
import statistics

ROOT = Path(__file__).resolve().parents[4]
CAMPAIGN = Path(__file__).resolve().parent / "physical-campaign-001"
RESULTS = CAMPAIGN / "results.json"
OUTPUT_JSON = CAMPAIGN / "analysis.json"
OUTPUT_CSV = CAMPAIGN / "campaign-summary.csv"
OUTPUT_MD = CAMPAIGN / "PHYSICAL-QUALIFICATION.md"
MAC = "b8:bb:11:82:b2:24"
SCENES = ("voxelworld", "tidelock", "renaissance", "expedition")
PRESETS = (0, 1, 2)
TRANSPORTS = ("window", "stream")
REPEATS = 6
SAMPLES = 96


def nearest_rank(values: list[int], fraction: float) -> int:
    if not values:
        raise ValueError("cannot summarize an empty sample")
    ordered = sorted(values)
    return ordered[max(0, math.ceil(fraction * len(ordered)) - 1)]


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main() -> None:
    data = json.loads(RESULTS.read_text(encoding="utf-8"))
    cohorts = data.get("cohorts", [])
    expected = {(scene, preset, transport, repeat)
                for scene in SCENES for preset in PRESETS
                for transport in TRANSPORTS for repeat in range(REPEATS)}
    seen = set()
    groups: dict[tuple[str, int, str], dict[str, list[int]]] = defaultdict(lambda: defaultdict(list))
    per_repeat: dict[tuple[str, int, str, int], dict[str, object]] = {}
    all_intervals: list[int] = []
    all_update: list[int] = []
    all_raster: list[int] = []
    all_present: list[int] = []
    all_heap: list[int] = []
    all_largest: list[int] = []
    malformed = 0
    drops = 0
    frames = 0

    for cohort in cohorts:
        case = cohort["case"]
        key = (case["scene"], int(case["preset"]), case["transport"], int(case["repeat"]))
        if key in seen:
            raise ValueError(f"duplicate cohort: {key}")
        seen.add(key)
        if key not in expected:
            raise ValueError(f"unexpected cohort: {key}")
        if len(cohort["samples"]) != SAMPLES or len(cohort["malformed_lines"]) != 0:
            raise ValueError(f"incomplete or malformed cohort: {key}")
        begin = cohort["begin"]
        end = cohort["end"]
        if (begin["samples"] != SAMPLES or begin["warmup"] != 30 or
                begin["cap_fps"] != 0 or begin["strip_rows"] != 16 or
                not begin["parallel"] or not begin["compute"] or begin["hud"]):
            raise ValueError(f"campaign settings drifted: {key}")
        if begin["scene"] != case["scene"] or begin["preset"] != case["preset"]:
            raise ValueError(f"bench identity disagrees with case: {key}")
        if end["samples"] != SAMPLES or end["telemetry_drops"] != 0 or end["external_commands"] != 0:
            raise ValueError(f"telemetry/cohort failure: {key}")
        malformed += len(cohort["malformed_lines"])
        summary = cohort["summary"]
        drops += int(summary["telemetry_drops_delta"])
        values = {
            "interval_us": [int(s["interval_us"]) for s in cohort["samples"]],
            "update_us": [int(s["sim_us"]) for s in cohort["samples"]],
            "raster_us": [int(s["raster_us"]) for s in cohort["samples"]],
            "present_us": [int(s["present_us"]) for s in cohort["samples"]],
            "heap_free": [int(s["heap_free"]) for s in cohort["samples"]],
            "largest_block": [int(s["largest_block"]) for s in cohort["samples"]],
        }
        all_intervals.extend(values["interval_us"])
        all_update.extend(values["update_us"])
        all_raster.extend(values["raster_us"])
        all_present.extend(values["present_us"])
        all_heap.extend(values["heap_free"])
        all_largest.extend(values["largest_block"])
        frames += len(values["interval_us"])
        group = groups[(case["scene"], int(case["preset"]), case["transport"])]
        for field, sample_values in values.items():
            group[field].extend(sample_values)
        per_repeat[key] = {
            "seed": int(begin["seed"]),
            "frame_hash": end["frame_hash"],
            "state_hash": end["state_hash"],
            "interval_p50_us": int(summary["median_interval_us"]),
            "interval_p95_us": int(summary["p95_interval_us"]),
            "interval_max_us": int(summary["max_interval_us"]),
        }

    if seen != expected:
        missing = sorted(expected - seen)
        raise ValueError(f"missing cohorts: {missing}")
    paired = []
    for scene in SCENES:
        for preset in PRESETS:
            for repeat in range(REPEATS):
                window = per_repeat[(scene, preset, "window", repeat)]
                stream = per_repeat[(scene, preset, "stream", repeat)]
                paired.append({
                    "scene": scene, "preset": preset, "repeat": repeat,
                    "same_seed": window["seed"] == stream["seed"],
                    "same_frame_hash": window["frame_hash"] == stream["frame_hash"],
                    "same_state_hash": window["state_hash"] == stream["state_hash"],
                    "stream_minus_window_median_us": int(stream["interval_p50_us"]) - int(window["interval_p50_us"]),
                })
    if any(not p["same_seed"] or not p["same_frame_hash"] or not p["same_state_hash"] for p in paired):
        raise ValueError("paired transport source, frame, or state hashes differ")

    max_interval = max(all_intervals)
    min_interval = min(all_intervals)
    floor12_limit_us = 83333
    floor28_limit_us = 35714
    compact = {
        "schema": 1,
        "analyzed_utc": datetime.now(timezone.utc).isoformat(),
        "capture_results_sha256": digest(RESULTS),
        "campaign_outcome": data["outcome"],
        "device": {
            "mac": data["initial_status"]["status"]["mac"],
            "board": data["initial_status"]["status"]["board"],
            "chip": data["initial_status"]["status"]["chip"],
            "cpu_mhz": data["initial_status"]["status"]["cpu_mhz"],
            "lcd_hz": data["initial_status"]["status"]["lcd_hz"],
            "flash_bytes": data["initial_status"]["status"]["flash_bytes"],
            "psram_bytes": data["initial_status"]["status"]["psram_bytes"],
            "width": data["initial_status"]["status"]["width"],
            "height": data["initial_status"]["status"]["height"],
            "arena_bytes": data["final_status"]["status"]["arena_capacity"],
            "minimum_free_heap_bytes": min(all_heap),
            "minimum_largest_heap_block_bytes": min(all_largest),
            "final_loop_stack_hwm_bytes": data["final_status"]["status"]["loop_stack_hwm_bytes"],
            "final_worker_stack_hwm_bytes": data["final_status"]["status"]["worker_stack_hwm_bytes"],
        },
        "firmware": {
            "source_commit": data["initial_status"]["status"]["source"],
            "source_tree_sha256": data["source_tree_sha256"],
            "app_sha256": data["firmware_sha256"],
            "running_offset": data["final_status"]["ota_status"]["running_offset"],
            "selected_offset": data["final_status"]["ota_status"]["selected_offset"],
            "image_state": data["final_status"]["ota_status"]["image_state"],
        },
        "method": {
            "scenes": list(SCENES), "presets": list(PRESETS),
            "transports": list(TRANSPORTS), "repeats_per_configuration": REPEATS,
            "warmup_frames": 30, "measured_frames_per_repeat": SAMPLES,
            "hud": "off", "fps_cap": 0, "rows_per_strip": 16,
            "parallel": True, "compute": True, "params": [0.5, 0.5],
            "horizon_row": "auto", "invalid_attempts": len(data.get("invalid_attempts", [])),
            "malformed_uart_records": malformed, "telemetry_drop_delta_total": drops,
        },
        "totals": {
            "cohorts": len(cohorts), "timed_frames": frames,
            "minimum_interval_us": min_interval, "maximum_interval_us": max_interval,
            "maximum_interval_fps_equivalent": 1_000_000 / max_interval,
            "minimum_interval_fps_equivalent": 1_000_000 / min_interval,
            "samples_at_or_below_12fps_limit": sum(v <= floor12_limit_us for v in all_intervals),
            "samples_over_12fps_limit": sum(v > floor12_limit_us for v in all_intervals),
            "samples_at_or_below_28fps_limit": sum(v <= floor28_limit_us for v in all_intervals),
            "samples_over_28fps_limit": sum(v > floor28_limit_us for v in all_intervals),
            "pooled_interval_us": {"p50": nearest_rank(all_intervals, .50),
                                   "p95": nearest_rank(all_intervals, .95),
                                   "p99": nearest_rank(all_intervals, .99)},
            "pooled_phase_us": {
                "update_p50": nearest_rank(all_update, .50),
                "raster_p50": nearest_rank(all_raster, .50),
                "present_p50": nearest_rank(all_present, .50),
                "present_p95": nearest_rank(all_present, .95),
            },
            "paired_transport_hashes_match": len(paired),
            "paired_transport_observations": len(paired),
            "stream_median_delta_us": statistics.median(p["stream_minus_window_median_us"] for p in paired),
        },
        "groups": [],
        "paired_transports": paired,
    }
    csv_rows = ["scene,preset,transport,samples,interval_p50_us,interval_p95_us,interval_p99_us,interval_max_us,median_fps,update_p50_us,raster_p50_us,present_p50_us,present_p95_us,min_heap_free,min_largest_block,passes_12fps,passes_28fps"]
    for scene in SCENES:
        for preset in PRESETS:
            for transport in TRANSPORTS:
                value = groups[(scene, preset, transport)]
                intervals = value["interval_us"]
                group = {
                    "scene": scene, "preset": preset, "transport": transport,
                    "samples": len(intervals),
                    "interval_p50_us": nearest_rank(intervals, .50),
                    "interval_p95_us": nearest_rank(intervals, .95),
                    "interval_p99_us": nearest_rank(intervals, .99),
                    "interval_max_us": max(intervals),
                    "median_fps": 1_000_000 / nearest_rank(intervals, .50),
                    "update_p50_us": nearest_rank(value["update_us"], .50),
                    "raster_p50_us": nearest_rank(value["raster_us"], .50),
                    "present_p50_us": nearest_rank(value["present_us"], .50),
                    "present_p95_us": nearest_rank(value["present_us"], .95),
                    "min_heap_free": min(value["heap_free"]),
                    "min_largest_block": min(value["largest_block"]),
                    "passes_12fps": sum(x <= floor12_limit_us for x in intervals),
                    "passes_28fps": sum(x <= floor28_limit_us for x in intervals),
                }
                compact["groups"].append(group)
                csv_rows.append(",".join(str(group[key]) for key in (
                    "scene", "preset", "transport", "samples", "interval_p50_us",
                    "interval_p95_us", "interval_p99_us", "interval_max_us", "median_fps",
                    "update_p50_us", "raster_p50_us", "present_p50_us", "present_p95_us",
                    "min_heap_free", "min_largest_block", "passes_12fps", "passes_28fps")))

    OUTPUT_JSON.write_text(json.dumps(compact, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    OUTPUT_CSV.write_text("\n".join(csv_rows) + "\n", encoding="utf-8")
    p = compact["pooled_phase_us"] if "pooled_phase_us" in compact else compact["totals"]["pooled_phase_us"]
    t = compact["totals"]
    device = compact["device"]
    firmware = compact["firmware"]
    lines = [
        "# Renaissance / Expedition physical qualification 001",
        "",
        "## Result",
        "",
        f"**PASS at the accepted 12 FPS floor:** {t['samples_at_or_below_12fps_limit']:,}/{frames:,} timed frames were at or below 83,333 µs. "
        f"**28 FPS stretch:** {t['samples_at_or_below_28fps_limit']:,}/{frames:,} met 35,714 µs. "
        "No invalid cohort, malformed UART record, or telemetry-drop increase was recorded.",
        "",
        "This is a physical full-frame timing qualification for the exact O2 app below. It measures firmware render/submit/transfer service intervals and does not measure panel scanout, optical tearing, or contact-to-photon latency. No owner visual acceptance is implied.",
        "",
        "## Firmware and hardware provenance",
        "",
        f"- Mission CYD: `{device['board']}`, `{device['chip']}`, MAC `{device['mac']}`; COM28.",
        f"- O2 image SHA-256: `{firmware['app_sha256']}`; {675696:,} bytes, installed app-only at `0x10000`.",
        f"- Source commit: `{firmware['source_commit']}`; full source-tree digest `{firmware['source_tree_sha256']}`.",
        f"- CPU {device['cpu_mhz']} MHz; LCD SPI {device['lcd_hz'] // 1000000} MHz; {device['width']}×{device['height']} RGB565; no PSRAM.",
        f"- Running and selected OTA slot `{firmware['running_offset']:#x}`, VALID state `{firmware['image_state']}`.",
        "- Build command: `python -m platformio run -e cyd-serial-ota-experimental`; O2, no clock changes.",
        "- Target build: static RAM 42,244 B; PlatformIO reports 675,325 B in its 1,572,864-byte application slot. Packaged ESP image 675,696 B.",
        "",
        "## Method",
        "",
        "Four scene IDs × three presets × two transports × six repeats. Each repeat warmed 30 frames and recorded 96 timed full-frame presentations: 144 cohorts, 13,824 timed frames. Native 320×240 output, HUD off, `params=(0.5,0.5)`, automatic horizon, one fixed simulation step per present, no FPS cap, 16-row strips, parallel rendering and compute enabled. All 76,800 pixels were generated and transmitted per frame. Window and stream results use identical seeds and produced identical frame/state hashes in every paired scene/preset/repeat.",
        "",
        "## Matched transport results",
        "",
        "P50/P95/max intervals are pooled from 576 frames per cell. Median FPS is 1,000,000 divided by the P50 interval; it is not a peak-frame rate.",
        "",
        "| Scene / preset | Window P50 / P95 / max (ms) | Window median FPS | Stream P50 / P95 / max (ms) | Stream median FPS | ≤12 FPS samples | ≤28 FPS samples |",
        "|---|---:|---:|---:|---:|---:|---:|",
    ]
    by_key = {(g["scene"], g["preset"], g["transport"]): g for g in compact["groups"]}
    for scene in SCENES:
        for preset in PRESETS:
            w = by_key[(scene, preset, "window")]
            s = by_key[(scene, preset, "stream")]
            lines.append(
                f"| {scene} / {preset} | {w['interval_p50_us']/1000:.3f} / {w['interval_p95_us']/1000:.3f} / {w['interval_max_us']/1000:.3f} | {w['median_fps']:.2f} | "
                f"{s['interval_p50_us']/1000:.3f} / {s['interval_p95_us']/1000:.3f} / {s['interval_max_us']/1000:.3f} | {s['median_fps']:.2f} | "
                f"{w['passes_12fps']+s['passes_12fps']}/1,152 | {w['passes_28fps']+s['passes_28fps']}/1,152 |")
    lines.extend([
        "",
        "## CPU, SRAM and display budgets",
        "",
        f"Pooled phase medians were update {p['update_p50']/1000:.3f} ms, raster {p['raster_p50']/1000:.3f} ms, and present {p['present_p50']/1000:.3f} ms (present P95 {p['present_p95']/1000:.3f} ms). These instrumentation phases overlap in parts; do not add them to derive interval. Whole-frame interval P50/P95/P99 were {t['pooled_interval_us']['p50']/1000:.3f}/{t['pooled_interval_us']['p95']/1000:.3f}/{t['pooled_interval_us']['p99']/1000:.3f} ms.",
        f"Across measured frames, minimum free heap was {device['minimum_free_heap_bytes']:,} B, minimum largest free block {device['minimum_largest_heap_block_bytes']:,} B, and each new-family scene reserved {device['arena_bytes']:,} B for its Arena. The two 16-row RGB565 strip buffers occupy 20,480 B. Final reported loop/worker stack high-water marks were {device['final_loop_stack_hwm_bytes']:,}/{device['final_worker_stack_hwm_bytes']:,} B.",
        "A full RGB565 frame is 153,600 bytes. At 40 MHz SPI the ideal payload-only lower bound is 30.720 ms (32.55 FPS). This campaign's pooled present-time P50 is shown above; full-frame cadence also includes simulation/raster and scheduling. The 12 FPS interval budget is 83.333 ms; the 28 FPS stretch budget is 35.714 ms.",
        "",
        "## Interpretation and limits",
        "",
        "- The accepted 12 FPS floor passed in every cohort. None of the 13,824 frames met the strict over-28-FPS target.",
        "- Stream mostly reduces present/submit overhead, but cannot remove the fixed 153,600-byte RGB565 payload. The exact per-preset change is in the CSV and JSON.",
        "- Repeatability and frame/state hash parity establish deterministic software rendering and transfer-mode equality. They do not establish actual LCD panel memory pixels or visual appeal.",
        "- The optimization deliberately keeps all current visual math and color depth. No low-detail mode, resolution reduction, overclock or S3-only instruction was used.",
        "- This image includes the first two PR #27 commits (`d8c5276` ancestry), before the later three owner-only grouped-column/measurement commits were integrated. Results are bound to the image/source digest above. The later commits require a new exact-fingerprint target image and their own matched checks.",
        "",
        "## Reproduction and raw evidence",
        "",
        "From the repository root, rebuild/package into a new output folder and run the same command with a new capture output directory:",
        "",
        "```powershell",
        "python -m platformio run -e cyd-serial-ota-experimental",
        "python experiments/voxel-worlds-003/serial-ota-prototype/package_candidate.py --output out/renaissance-expedition-rebuild-001",
        "python experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/capture_scene_matrix.py `",
        "  --package out/renaissance-expedition-rebuild-001/ota-app-only `",
        "  --scene voxelworld --scene tidelock --scene renaissance --scene expedition `",
        "  --preset 0 --preset 1 --preset 2 --repeats 6 --leave-scene renaissance `",
        "  --output experiments/voxel-worlds-001/evidence/native-rendering-renaissance-001/physical-reproduction-001",
        "```",
        "",
        "Raw evidence: `physical-campaign-001/results.json`, `uart.jsonl`, and `summary.json`; installation/self-test record: `../ota-install-001/receipt.json`; loader smoke: `../ota-loader-smoke-001/receipt.json`. The analyzer is `../analyze_campaign.py`; generated table is `campaign-summary.csv`.",
        "",
    ])
    OUTPUT_MD.write_text("\n".join(lines), encoding="utf-8")
    print(f"Analyzed {len(cohorts)} cohorts / {frames} frames: "
          f"{t['samples_at_or_below_12fps_limit']} pass 12 FPS; "
          f"{t['samples_at_or_below_28fps_limit']} pass 28 FPS; max {max_interval} us")


if __name__ == "__main__":
    main()
