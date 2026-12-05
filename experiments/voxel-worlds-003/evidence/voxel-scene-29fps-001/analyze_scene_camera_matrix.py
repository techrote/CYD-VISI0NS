#!/usr/bin/env python3
"""Validate and summarize the physical multi-world camera sweep."""
from __future__ import annotations

from collections import defaultdict
import hashlib
import json
from pathlib import Path
import statistics
import sys


ROOT = Path(__file__).resolve().parents[4]
RUN = ROOT / "experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/physical-framing-ab-001/scene-camera-matrix-001"
RUNS = [
    RUN,
    ROOT / "experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/physical-framing-ab-001/solarflux-horizon-001",
]
OUT = RUN / "analysis"
FPS12_LIMIT_US = 83_333
EXPECTED_MAC = "b8:bb:11:82:b2:24"


def sha256(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def percentile(values: list[int], p: float) -> int:
    ordered = sorted(values)
    return ordered[max(0, min(len(ordered) - 1, int((len(ordered) * p + 0.999999) - 1)))]


def main() -> int:
    datasets = []
    run_evidence = {}
    for run in RUNS:
        source = run / "results.json"
        data = json.loads(source.read_text(encoding="utf-8"))
        if data.get("outcome") != "MEASURED":
            raise SystemExit(f"run is not complete: {run.name}: {data.get('outcome')}")
        initial = data["initial_status"]
        status = initial["status"]
        ota = initial["ota_status"]
        if status.get("mac", "").lower() != EXPECTED_MAC:
            raise SystemExit(f"physical result MAC mismatch in {run.name}")
        if ota.get("source_tree_sha256") != data.get("source_tree_sha256"):
            raise SystemExit(f"status and capture source-tree fingerprints differ in {run.name}")
        datasets.append((run, source, data))
        run_evidence[run.name] = {"raw_uart_sha256": sha256(run / "uart.jsonl"),
                                  "results_sha256": sha256(source),
                                  "cohorts": len(data["cohorts"])}
    data = datasets[0][2]
    if any(row[2]["firmware_sha256"] != data["firmware_sha256"]
           or row[2]["source_tree_sha256"] != data["source_tree_sha256"] for row in datasets):
        raise SystemExit("combined scene runs do not use the same installed application and source tree")

    groups: dict[tuple, list[dict]] = defaultdict(list)
    horizon_hashes: dict[tuple, dict[int, set[str]]] = defaultdict(lambda: defaultdict(set))
    param_hashes: dict[tuple, dict[float, set[str]]] = defaultdict(lambda: defaultdict(set))
    all_intervals: list[int] = []
    sample_total = 0
    bad_pixels = bad_drops = bad_steps = 0
    for run, source, data in datasets:
        for cohort in data["cohorts"]:
            case = cohort["case"]
            samples = cohort["samples"]
            if len(samples) != 96:
                raise SystemExit(f"incomplete cohort: {case}")
            if cohort["end"].get("external_commands") != 0:
                raise SystemExit(f"serial interference detected: {case}")
            if cohort["summary"].get("telemetry_drops_delta") != 0:
                bad_drops += 1
            intervals = [int(sample["interval_us"]) for sample in samples]
            all_intervals.extend(intervals)
            sample_total += len(samples)
            bad_pixels += sum(sample.get("transmitted_pixels") != 76800 for sample in samples)
            bad_steps += sum(sample.get("steps") != 1 for sample in samples)
            key = (case["scene"], int(case["preset"]), float(case["param_y"]), int(case["horizon_row"]))
            groups[key].append(cohort)
            horizon_key = (case["scene"], int(case["preset"]), float(case["param_y"]))
            horizon_hashes[horizon_key][int(case["horizon_row"])].add(str(cohort["end"].get("frame_hash")))
            param_key = (case["scene"], int(case["preset"]), int(case["horizon_row"]))
            param_hashes[param_key][float(case["param_y"])].add(str(cohort["end"].get("frame_hash")))

    if bad_drops or bad_pixels or bad_steps:
        raise SystemExit(f"integrity failure: drop cohorts={bad_drops}, non-full frames={bad_pixels}, non-one-step samples={bad_steps}")
    distinct_horizon_groups = sum(
        len(values) == 3 and all(len(hashes) == 1 for hashes in values.values())
        and len({next(iter(hashes)) for hashes in values.values()}) == 3
        for values in horizon_hashes.values())
    if distinct_horizon_groups != len(horizon_hashes):
        raise SystemExit(f"horizon control hash checks failed in {len(horizon_hashes) - distinct_horizon_groups}/{len(horizon_hashes)} groups")
    distinct_parameter_groups = sum(
        len(values) == 2 and all(len(hashes) == 1 for hashes in values.values())
        and len({next(iter(hashes)) for hashes in values.values()}) == 2
        for values in param_hashes.values())
    low_high_parameter_groups = sum(len(values) == 2 for values in param_hashes.values())

    rows = []
    for (scene, preset, eye_or_density, horizon), cohorts in sorted(groups.items()):
        samples = [sample for cohort in cohorts for sample in cohort["samples"]]
        intervals = [int(sample["interval_us"]) for sample in samples]
        raster = [int(sample["raster_us"]) for sample in samples]
        present = [int(sample["present_us"]) for sample in samples]
        max_interval = max(intervals)
        rows.append({
            "scene": scene, "preset": preset, "param_y": eye_or_density,
            "horizon_row": "auto" if horizon < 0 else horizon,
            "cohorts": len(cohorts), "samples": len(samples),
            "median_us": int(statistics.median(intervals)),
            "p95_us": percentile(intervals, 0.95), "max_us": max_interval,
            "median_fps": round(1_000_000 / statistics.median(intervals), 3),
            "p95_raster_us": percentile(raster, 0.95),
            "p95_present_us": percentile(present, 0.95),
            "passes_12fps_all_samples": max_interval <= FPS12_LIMIT_US,
            "max_interval_budget_us": FPS12_LIMIT_US,
            "frame_hashes": sorted({cohort["end"].get("frame_hash") for cohort in cohorts}),
            "state_hashes": sorted({cohort["end"].get("state_hash") for cohort in cohorts}),
        })

    analysis = {
        "schema": 1,
        "outcome": "PASS_INTEGRITY_ANALYZED",
        "target": "every captured frame interval <= 83,333 us (12 FPS floor)",
        "mission_mac": EXPECTED_MAC,
        "source_tree_sha256": data["source_tree_sha256"],
        "firmware_sha256": data["firmware_sha256"],
        "source_run_evidence": run_evidence,
        "cohorts": sum(len(row[2]["cohorts"]) for row in datasets),
        "samples": sample_total,
        "integrity": {"telemetry_drop_cohorts": bad_drops, "non_full_native_frames": bad_pixels,
                       "non_one_step_samples": bad_steps, "external_commands": 0},
        "pooled": {"median_us": int(statistics.median(all_intervals)),
                   "p95_us": percentile(all_intervals, 0.95), "max_us": max(all_intervals),
                   "passes_12fps_all_samples": max(all_intervals) <= FPS12_LIMIT_US},
        "groups": rows,
        "visible_control_checks": {
            "horizon_groups": len(horizon_hashes),
            "horizon_groups_with_three_distinct_hashes_auto_42_32": distinct_horizon_groups,
            "param_y_groups": len(param_hashes),
            "param_y_groups_with_low_and_high_values": low_high_parameter_groups,
            "param_y_groups_with_distinct_low_high_hashes": distinct_parameter_groups,
            "scope": "software frame-hash changes only; no LCD GRAM readback or visual acceptance",
        },
        "limitations": ["UART timing and software raster hashes only; LCD GRAM readback is unavailable.",
                        "One 96-frame cohort per configuration is exploratory, not repeated qualification.",
                        "param_y is scene-specific: camera height on voxel terrain, canopy density on Canopy, and flare lift on Solar Flux."],
    }
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "analysis.json").write_text(json.dumps(analysis, indent=2) + "\n", encoding="utf-8")
    lines = [
        "# Physical voxel-scene camera sweep",
        "",
        f"- Firmware SHA-256: `{analysis['firmware_sha256']}`",
        f"- Source tree SHA-256: `{analysis['source_tree_sha256']}`",
        f"- Source-run UART/result hashes are listed in `{OUT.name}/analysis.json`.",
        f"- Scope: {analysis['cohorts']} cohorts, {analysis['samples']:,} timed frames, 320×240 full-frame transfer.",
        "- Acceptance metric: every sample interval ≤83,333 µs (12 FPS floor).",
        "- All cohorts were serial-isolated; every frame used one fixed simulation step, and no telemetry drops were observed.",
        f"- Horizon overrides (auto/42/32) changed the software frame hash in all {distinct_horizon_groups}/{len(horizon_hashes)} tested scene/preset/param-Y groups.",
        f"- Low/high `param_y` changed the software frame hash in {distinct_parameter_groups}/{low_high_parameter_groups} scene/preset/horizon comparisons; Canopy preset 1 is the exception. `param_y` semantics vary by scene.",
        "",
        "| Scene | Preset | param Y | Horizon row | Cohorts | Median ms | p95 ms | Max ms | Median FPS | 12 FPS all samples |",
        "|---|---:|---:|---:|---:|---:|---:|---:|---:|---|",
    ]
    for row in rows:
        hz = row["horizon_row"]
        lines.append(f"| {row['scene']} | {row['preset']} | {row['param_y']:.2f} | {hz} | {row['cohorts']} | {row['median_us']/1000:.3f} | {row['p95_us']/1000:.3f} | {row['max_us']/1000:.3f} | {row['median_fps']:.2f} | {'PASS' if row['passes_12fps_all_samples'] else 'FAIL'} |")
    lines += [
        "",
        f"Pooled result: median {analysis['pooled']['median_us']/1000:.3f} ms, p95 {analysis['pooled']['p95_us']/1000:.3f} ms, maximum {analysis['pooled']['max_us']/1000:.3f} ms; 12 FPS all-sample gate {'PASS' if analysis['pooled']['passes_12fps_all_samples'] else 'FAIL'}.",
        "",
        "## Limits",
        "",
        "These measurements are physical UART benchmark results, not photographs or LCD GRAM readback. Software frame hashes identify the rendered buffer. A single 96-frame cohort per configuration is an exploratory comparison; repeat promising camera settings before qualification. `param_y` means camera eye height on terrain worlds, canopy density on Canopy and flare lift on Solar Flux, so comparisons must be interpreted within each scene.",
        "",
        "Reproduce with:",
        "",
        "```powershell",
        "python experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/analyze_scene_camera_matrix.py",
        "```",
    ]
    (OUT / "PHYSICAL-RESULTS-001.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(json.dumps({"outcome": analysis["outcome"], "cohorts": analysis["cohorts"],
                      "samples": sample_total, "pooled": analysis["pooled"],
                      "group_count": len(rows), "report": str(OUT / "PHYSICAL-RESULTS-001.md")}, indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main())
