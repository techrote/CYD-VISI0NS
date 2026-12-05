"""Validate and summarize a live Saltglass framing sweep capture."""
from __future__ import annotations

import hashlib
import json
import math
from pathlib import Path
import statistics


ROOT = Path(__file__).resolve().parents[4]
RUN = ROOT / "experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/physical-framing-ab-001/horizon-high-eye-001"
REPORT_DIR = ROOT / "experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/physical-framing-analysis-001"
MAC = "b8:bb:11:82:b2:24"
TREE = "463d618337ee76dae45b0cf6e92d451705076c8563bbebf2bc2d3e7d6e73eb1d"
APP = "ffb3af56f7e594b4643d53b69488b45b03b1e3b43104cd4d36dca3abca7e9110"
ROWS = (-1, 54, 42, 32)
SAMPLES = 96
LIMIT_28 = 35_714
LIMIT_20 = 50_000


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for block in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def percentile(values: list[int], p: float) -> int:
    ordered = sorted(values)
    return ordered[math.ceil(p * len(ordered)) - 1]


def main() -> None:
    data = json.loads((RUN / "results.json").read_text(encoding="utf-8"))
    status = data["initial_status"]["status"]
    ota = data["initial_status"]["ota_status"]
    if data["outcome"] != "MEASURED" or data["invalid_attempts"]:
        raise RuntimeError("capture did not complete cleanly")
    if status.get("mac", "").lower() != MAC or ota.get("source_tree_sha256") != TREE:
        raise RuntimeError("capture identity mismatch")
    if data.get("firmware_sha256") != APP:
        raise RuntimeError("capture application hash mismatch")
    if data.get("dtr") is not False or data.get("rts") is not False:
        raise RuntimeError("serial control line was not kept low")
    if len(data["cohorts"]) != len(ROWS) * 6:
        raise RuntimeError("expected six complete repeats for each of four framing rows")

    groups: dict[int, list[dict]] = {row: [] for row in ROWS}
    for cohort in data["cohorts"]:
        case = cohort["case"]
        row = int(case["horizon_row"])
        if row not in groups:
            raise RuntimeError(f"unexpected horizon row {row}")
        for key, expected in (("scene", "saltglass"), ("preset", 0),
                              ("transport", "stream"), ("pipeline", 16),
                              ("parallel", 1), ("compute", 1),
                              ("param_x", 0.5), ("param_y", 1.0)):
            if case.get(key) != expected:
                raise RuntimeError(f"unexpected workload {key}={case.get(key)}")
        samples = cohort["samples"]
        if len(samples) != SAMPLES or [sample["i"] for sample in samples] != list(range(SAMPLES)):
            raise RuntimeError("sample count/order invalid")
        if any(sample.get("steps") != 1 or sample.get("transmitted_pixels") != 76800
               or sample.get("generated_pixels") != 76800 for sample in samples):
            raise RuntimeError("non-full-frame or non-unit-step cohort")
        if cohort["end"].get("external_commands") != 0:
            raise RuntimeError("external command overlap detected")
        summary = cohort["summary"]
        if summary.get("telemetry_drops_delta") != 0:
            raise RuntimeError("telemetry loss detected")
        if cohort["begin"].get("horizon_override_row") != row:
            raise RuntimeError("bench_begin horizon identity mismatch")
        groups[row].append(cohort)

    analysis_groups = []
    for row in ROWS:
        cohorts = groups[row]
        if len(cohorts) != 6:
            raise RuntimeError(f"horizon row {row}: expected 6 repeats, got {len(cohorts)}")
        samples = [sample for cohort in cohorts for sample in cohort["samples"]]
        intervals = [int(sample["interval_us"]) for sample in samples]
        frame_hashes = sorted({cohort["end"].get("frame_hash") for cohort in cohorts})
        state_hashes = sorted({cohort["end"].get("state_hash") for cohort in cohorts})
        if len(frame_hashes) != 1 or len(state_hashes) != 1:
            raise RuntimeError(f"nondeterministic repeated endpoint at horizon {row}")
        analysis_groups.append({
            "horizon_row": row,
            "label": "auto (default row 72)" if row == -1 else str(row),
            "camera_eye_height": 39,
            "cohorts": len(cohorts),
            "samples": len(samples),
            "median_interval_us": int(statistics.median(intervals)),
            "p95_interval_us": percentile(intervals, 0.95),
            "max_interval_us": max(intervals),
            "samples_over_28fps_limit": sum(value > LIMIT_28 for value in intervals),
            "samples_over_20fps_floor": sum(value > LIMIT_20 for value in intervals),
            "median_raster_us": int(statistics.median(int(s["raster_us"]) for s in samples)),
            "median_present_us": int(statistics.median(int(s["present_us"]) for s in samples)),
            "min_heap_free_bytes": min(int(s["heap_free"]) for s in samples),
            "min_largest_block_bytes": min(int(s["largest_block"]) for s in samples),
            "frame_hash": frame_hashes[0],
            "state_hash": state_hashes[0],
            "telemetry_drops_delta_max": max(int(c["summary"]["telemetry_drops_delta"]) for c in cohorts),
        })

    all_samples = [sample for row in groups.values() for cohort in row for sample in cohort["samples"]]
    intervals = [int(sample["interval_us"]) for sample in all_samples]
    uart_hash = sha256(RUN / "uart.jsonl")
    script_hash = sha256(Path(__file__).resolve().parent / "capture_scene_matrix.py")
    result = {
        "schema": 1,
        "title": "Saltglass high-eye live horizon comparison",
        "outcome": "ANALYZED",
        "board_mac": MAC,
        "source_tree_sha256": TREE,
        "firmware_sha256": APP,
        "capture_rows": list(ROWS),
        "settings": {"scene": "saltglass", "preset": 0, "x": 0.5, "y": 1.0,
                      "eye_height_units": 39, "transport": "stream", "strip_rows": 16,
                      "parallel": True, "compute": True, "native_pixels": 76800,
                      "repeats_per_row": 6, "samples_per_repeat": SAMPLES},
        "overall": {"cohorts": len(data["cohorts"]), "samples": len(all_samples),
                    "median_interval_us": int(statistics.median(intervals)),
                    "p95_interval_us": percentile(intervals, 0.95),
                    "max_interval_us": max(intervals),
                    "samples_over_28fps_limit": sum(value > LIMIT_28 for value in intervals),
                    "samples_over_20fps_floor": sum(value > LIMIT_20 for value in intervals),
                    "telemetry_drop_delta_max": max(int(c["summary"]["telemetry_drops_delta"])
                                                     for c in data["cohorts"])},
        "groups": analysis_groups,
        "capture_uart_sha256": uart_hash,
        "capture_script_sha256": script_hash,
        "limitations": ["UART timings and software frame hashes only; CYD LCD GRAM has no readback.",
                        "Rows 54/42/32 were timed but not visually reviewed by the owner in this capture.",
                        "No live draw-distance control is present in this installed image."],
    }
    REPORT_DIR.mkdir(parents=True, exist_ok=True)
    (REPORT_DIR / "analysis.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    lines = [
        "# Saltglass live horizon / high-camera physical comparison",
        "",
        f"Mission CYD `{MAC}`; Saltglass O2 app `{APP}`; firmware-input tree `{TREE}`.",
        "Six repeated 96-frame cohorts per row, preset 0, x=0.5, highest camera eye height 39,",
        "stream16, parallel + compute enabled, 240 MHz CPU and 40 MHz LCD. Each configuration pools 576 frames.",
        "",
        "| Live horizon | Median (µs) | p95 (µs) | Max (µs) | >28 misses | >20 floor misses | Raster median (µs) | Present median (µs) |",
        "|---|---:|---:|---:|---:|---:|---:|---:|",
    ]
    for group in analysis_groups:
        lines.append(f"| {group['label']} | {group['median_interval_us']:,} | {group['p95_interval_us']:,} | "
                     f"{group['max_interval_us']:,} | {group['samples_over_28fps_limit']:,}/576 | "
                     f"{group['samples_over_20fps_floor']:,}/576 | {group['median_raster_us']:,} | "
                     f"{group['median_present_us']:,} |")
    lines.extend([
        "",
        "All 2,304 timed frames were complete native 320×240 submissions, with one fixed simulation step, zero external commands and zero telemetry-drop delta. Repeated software frame/state hashes were stable for each row.",
        "",
        "The median remains approximately 37.000 ms for every row; the steeper horizon did not improve the complete-frame interval. Rows 42 and 32 show rare approximately 38.1 ms tail samples while retaining the same median. The 35,714 µs >28 FPS gate remains missed. Transfer remains the dominant cost. These are timing and software-hash results, not LCD panel pixel readback or visual acceptance.",
        "",
        "## Reproduction and evidence",
        "",
        "- Raw RX/TX and all per-frame samples: `../physical-framing-ab-001/horizon-high-eye-001/`.",
        "- Analyzer: `../analyze_framing_sweep.py`.",
        "- UART SHA-256: `" + uart_hash + "`.",
        "- Capture script SHA-256: `" + script_hash + "`.",
        "- Run from repository root: `python experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/analyze_framing_sweep.py`.",
        "- Host visual samples (not physical images): `../native-framing-audition-003/`.",
    ])
    (REPORT_DIR / "PHYSICAL-RESULTS-001.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(json.dumps({"outcome": result["outcome"], "groups": analysis_groups,
                      "overall": result["overall"], "uart_sha256": uart_hash}, indent=2))


if __name__ == "__main__":
    main()
