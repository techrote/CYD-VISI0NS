#!/usr/bin/env python3
"""Validate and summarize the three-scene CYD stress qualification."""
from __future__ import annotations

import argparse
from datetime import datetime, timezone
import hashlib
import json
import math
from pathlib import Path
import statistics


HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
TARGET_MAC = "b8:bb:11:82:b2:24"
SCENES = ("stormglass", "verdantsink", "citadelpass")
PRESETS = (0, 1, 2)
REPEATS = (0, 1, 2)
SAMPLES_PER_COHORT = 96
INTERVAL_LIMIT_US = 83_333


def percentile(values: list[int], fraction: float) -> int:
    return sorted(values)[math.ceil(fraction * len(values)) - 1]


def require(condition: bool, message: str) -> None:
    if not condition:
        raise ValueError(message)


def read_json(path: Path) -> dict:
    return json.loads(path.read_text(encoding="utf-8"))


def verify_bundle(bundle: dict, tree: str) -> None:
    status, ota = bundle["status"], bundle["ota_status"]
    require(status.get("mac", "").lower() == TARGET_MAC, "status MAC mismatch")
    require(status.get("ready") is True, "board did not report ready")
    require(status.get("board") == "ESP32-2432S028R-ILI9341", "unexpected board")
    require(status.get("chip") == "ESP32-D0WD-V3" and status.get("cores") == 2,
            "unexpected chip/core identity")
    require(status.get("cpu_mhz") == 240 and status.get("lcd_hz") == 40_000_000,
            "clock configuration differs from the qualified operating point")
    require(status.get("width") == 320 and status.get("height") == 240,
            "display is not native 320x240")
    require(ota.get("source_tree_sha256") == tree, "running source-tree digest mismatch")
    require(ota.get("image_state") == 2 and ota.get("state_result") == 0,
            "running OTA image is not VALID")
    require(ota.get("running_offset") == ota.get("selected_offset"),
            "selected and running OTA slots differ")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("run", nargs="?", type=Path,
                        default=HERE / "scene-trio-stress-qualification-001")
    parser.add_argument("--package", type=Path,
                        default=ROOT / "out" / "voxel-scene-trio-physical-001" / "ota-app-only")
    parser.add_argument("--out", type=Path)
    parser.add_argument("--assessment", default="",
                        help="visual/qualification note to preserve in the report")
    args = parser.parse_args()
    run = args.run if args.run.is_absolute() else (ROOT / args.run).resolve()
    package = args.package if args.package.is_absolute() else (ROOT / args.package).resolve()
    manifest = read_json(package / "manifest.json")
    result = read_json(run / "results.json")

    tree = manifest["source_tree_sha256"]
    image_sha = manifest["files"]["firmware/firmware.bin"]["sha256"]
    image_path = package / "firmware" / "firmware.bin"
    require(hashlib.sha256(image_path.read_bytes()).hexdigest() == image_sha,
            "packaged app image hash mismatch")
    require(result["outcome"] == "MEASURED", "capture outcome is not MEASURED")
    require(result["port"] == "COM28" and result["target_mac"].lower() == TARGET_MAC,
            "physical target identity mismatch")
    require(result["dtr"] is False and result["rts"] is False,
            "serial line controls were not held low")
    require(result["source_tree_sha256"] == tree, "capture tree differs from package")
    require(result["firmware_sha256"] == image_sha, "capture image differs from package")
    verify_bundle(result["initial_status"], tree)
    verify_bundle(result["final_status"], tree)

    cohorts = result["cohorts"]
    expected_keys = {(scene, preset, repeat)
                     for scene in SCENES for preset in PRESETS for repeat in REPEATS}
    seen: set[tuple[str, int, int]] = set()
    all_intervals: list[int] = []
    by_scene: dict[str, list[dict]] = {scene: [] for scene in SCENES}
    for cohort in cohorts:
        case = cohort["case"]
        key = (case["scene"], int(case["preset"]), int(case["repeat"]))
        require(key in expected_keys and key not in seen, f"unexpected/duplicate cohort {key}")
        seen.add(key)
        require(case.get("param_x") == 1.0 and case.get("param_y") == 1.0,
                f"stress parameters mismatch in {key}")
        require(case.get("horizon_row") == 32 and case.get("transport") == "window"
                and case.get("pipeline") == 16 and bool(case.get("parallel"))
                and bool(case.get("compute")),
                f"stress configuration mismatch in {key}")
        samples = cohort["samples"]
        require(len(samples) == SAMPLES_PER_COHORT, f"incomplete samples in {key}")
        require([row.get("i") for row in samples] == list(range(SAMPLES_PER_COHORT)),
                f"sample order mismatch in {key}")
        require(all(row.get("steps") == 1 for row in samples),
                f"simulation-step mismatch in {key}")
        require(all(row.get("generated_pixels") == 76_800
                    and row.get("transmitted_pixels") == 76_800 for row in samples),
                f"incomplete native frame transfer in {key}")
        require(cohort["summary"].get("telemetry_drops_delta") == 0,
                f"UART telemetry loss in {key}")
        begin, end = cohort["begin"], cohort["end"]
        require(begin.get("scene") == case["scene"] and begin.get("preset") == case["preset"],
                f"begin record mismatch in {key}")
        require(end.get("samples") == SAMPLES_PER_COHORT,
                f"end record mismatch in {key}")
        intervals = [int(row["interval_us"]) for row in samples]
        all_intervals.extend(intervals)
        by_scene[case["scene"]].append(cohort)

    require(seen == expected_keys, f"missing cohorts: {sorted(expected_keys - seen)}")
    require(len(cohorts) == 27 and len(all_intervals) == 27 * SAMPLES_PER_COHORT,
            "unexpected cohort or sample total")
    overall_max = max(all_intervals)

    scene_summaries = []
    for scene in SCENES:
        rows = by_scene[scene]
        values = [int(sample["interval_us"])
                  for row in rows for sample in row["samples"]]
        scene_summaries.append({
            "scene": scene,
            "cohorts": len(rows),
            "samples": len(values),
            "median_interval_us": int(statistics.median(values)),
            "p95_interval_us": percentile(values, 0.95),
            "max_interval_us": max(values),
            "min_free_heap_bytes": min(int(sample["heap_free"])
                                        for row in rows for sample in row["samples"]),
            "min_largest_block_bytes": min(int(sample["largest_block"])
                                            for row in rows for sample in row["samples"]),
            "passes_12fps_every_sample": max(values) <= INTERVAL_LIMIT_US,
        })

    analysis = {
        "schema": 1,
        "created_utc": datetime.now(timezone.utc).isoformat(),
        "run_directory": str(run),
        "package_directory": str(package),
        "port": "COM28",
        "target_mac": TARGET_MAC,
        "firmware_sha256": image_sha,
        "source_tree_sha256": tree,
        "build": manifest.get("build", {}),
        "stress_case": {
            "presets": list(PRESETS), "parameters": [1.0, 1.0],
            "horizon_row": 32, "transport": "window", "pipeline_rows": 16,
            "parallel_raster": True, "compute_worker": True,
            "display": "320x240 RGB565", "cpu_mhz": 240, "lcd_hz": 40_000_000,
        },
        "cohorts": len(cohorts),
        "samples": len(all_intervals),
        "interval_limit_us": INTERVAL_LIMIT_US,
        "pooled_median_interval_us": int(statistics.median(all_intervals)),
        "pooled_p95_interval_us": percentile(all_intervals, 0.95),
        "pooled_max_interval_us": overall_max,
        "slowest_observed_fps": round(1_000_000 / overall_max, 3),
        "passes_12fps_every_sample": overall_max <= INTERVAL_LIMIT_US,
        "scene_summaries": scene_summaries,
        "scope": "On-device UART timing and software frame hashes; no LCD GRAM readback.",
    }
    out = args.out.resolve() if args.out else run / "analysis"
    out.mkdir(parents=True, exist_ok=True)
    (out / "analysis.json").write_text(json.dumps(analysis, indent=2) + "\n", encoding="utf-8")

    lines = [
        "# Three-scene voxel stress qualification",
        "",
        f"**Run:** `{run.name}`  ",
        f"**Mission CYD:** COM28, MAC `{TARGET_MAC}`  ",
        f"**App SHA-256:** `{image_sha}`  ",
        f"**Source-tree SHA-256:** `{tree}`",
        "",
        "## Stress configuration",
        "",
        "All scenes were measured at native 320×240 RGB565, O2, 240 MHz CPU, "
        "40 MHz LCD SPI, 16-row window transfers, dual-core raster enabled, "
        "compute worker enabled, normalized route pace and eye height `1.0`, "
        "and horizon row 32. Each of the three scene presets received three "
        "separate 96-frame cohorts.",
        "",
        "## Results",
        "",
        "| Scene | Cohorts | Frames | Median | p95 | Maximum | Slowest observed | Free heap min | Largest block min | 12 FPS every sample |",
        "|---|---:|---:|---:|---:|---:|---:|---:|---:|:---:|",
    ]
    for row in scene_summaries:
        lines.append(
            f"| `{row['scene']}` | {row['cohorts']} | {row['samples']} | "
            f"{row['median_interval_us']:,} µs | {row['p95_interval_us']:,} µs | "
            f"{row['max_interval_us']:,} µs | {1_000_000 / row['max_interval_us']:.2f} FPS | "
            f"{row['min_free_heap_bytes']:,} B | {row['min_largest_block_bytes']:,} B | "
            f"{'PASS' if row['passes_12fps_every_sample'] else 'FAIL'} |"
        )
    assessment = args.assessment or (
        "The Verdant Sink camera-space correction in this exact image has now "
        "been physically measured. This run establishes timing only; visual "
        "acceptance remains a separate judgement."
    )
    package_display = str(package.relative_to(ROOT)) if package.is_relative_to(ROOT) else str(package)
    lines += [
        "",
        f"The campaign contains **{len(cohorts)} cohorts / {len(all_intervals):,} "
        f"complete frame samples**. Pooled median/p95/maximum intervals are "
        f"{analysis['pooled_median_interval_us']:,}/{analysis['pooled_p95_interval_us']:,}/"
        f"{overall_max:,} µs. The slowest observed cadence is "
        f"{analysis['slowest_observed_fps']:.2f} FPS; the all-samples 12 FPS "
        f"deadline is 83,333 µs. Overall: **{'PASS' if analysis['passes_12fps_every_sample'] else 'FAIL'}**.",
        "",
        "## Interpretation and limits",
        "",
        "Every sample was a complete, unscaled 320×240 frame with one fixed "
        "simulation step. UART telemetry had no per-cohort loss. The frame "
        "hashes identify firmware-rendered pixel sequences; this CYD has no "
        "LCD GRAM readback, so the capture does not prove panel-pixel identity "
        "or optical presentation quality. The 27-cohort run is a repeated "
        "stress qualification at the tested route/camera settings, not a "
        "multi-day thermal or power-cycle endurance test.",
        "",
        "The three scenes meet the measured 12 FPS floor at this operating "
        "point. " + assessment,
        "",
        "## Raw evidence and reproduction",
        "",
        "- `../results.json` — parsed request/cohort/sample records and exact "
        "initial/final status bundles.",
        "- `../summary.json` — per-cohort summary.",
        "- `../uart.jsonl` — timestamped raw TX/RX bytes.",
        "- `../manifest.json` — copied package manifest for the run.",
        "- `analysis.json` — this analyzer's validated machine output.",
        f"- Firmware package: `{package_display}/`.",
        "",
        "Re-run with:",
        "",
        "```powershell",
        "python experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/analyze_scene_trio.py",
        "```",
        "",
    ]
    (out / "PHYSICAL-RESULTS-001.md").write_text("\n".join(lines), encoding="utf-8")
    print(json.dumps({
        "outcome": "PASS_12FPS" if analysis["passes_12fps_every_sample"] else "FAIL_12FPS",
        "cohorts": len(cohorts), "samples": len(all_intervals),
        "pooled_median_us": analysis["pooled_median_interval_us"],
        "pooled_p95_us": analysis["pooled_p95_interval_us"],
        "pooled_max_us": overall_max,
        "slowest_fps": analysis["slowest_observed_fps"],
        "scene_summaries": scene_summaries,
        "analysis": str(out / "analysis.json"),
    }, indent=2))
    return 0 if analysis["passes_12fps_every_sample"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
