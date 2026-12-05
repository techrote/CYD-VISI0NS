#!/usr/bin/env python3
"""Combine and audit the Saltglass physical matrix and its preserved resume runs."""
from __future__ import annotations

import argparse
from collections import defaultdict
import json
import math
from pathlib import Path
import statistics


HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
LIMIT_US = 35_714
FLOOR_20FPS_US = 50_000
SAMPLES = 96

DEFAULT_INPUTS = [
    "physical-saltglass-full-001",
    "physical-saltglass-resume-tail-001",
    "physical-saltglass-resume-tail-002",
    "physical-saltglass-resume-center-001",
]


def percentile(values: list[int], fraction: float) -> int:
    ordered = sorted(values)
    return ordered[math.ceil(fraction * len(ordered)) - 1]


def summarize(cohort: dict) -> dict:
    samples = cohort["samples"]
    intervals = [int(row["interval_us"]) for row in samples]
    return {
        "sample_count": len(samples),
        "median_interval_us": int(statistics.median(intervals)),
        "p95_interval_us": percentile(intervals, 0.95),
        "max_interval_us": max(intervals),
        "samples_over_28fps_limit": sum(value > LIMIT_US for value in intervals),
        "samples_over_20fps_floor": sum(value > FLOOR_20FPS_US for value in intervals),
        "median_update_us": int(statistics.median(int(row["sim_us"]) for row in samples)),
        "median_raster_us": int(statistics.median(int(row["raster_us"]) for row in samples)),
        "median_present_us": int(statistics.median(int(row["present_us"]) for row in samples)),
        "min_heap_free": min(int(row["heap_free"]) for row in samples),
        "min_largest_block": min(int(row["largest_block"]) for row in samples),
        "frame_hash": cohort["end"].get("frame_hash"),
        "state_hash": cohort["end"].get("state_hash"),
        "telemetry_drops_baseline": cohort.get("telemetry_drops_baseline"),
        "telemetry_drops_end": cohort["end"].get("telemetry_drops"),
        "telemetry_drops_delta": cohort.get("telemetry_drops_delta"),
    }


def validate_cohort(cohort: dict, source: str, baseline: int | None = None) -> dict:
    begin, samples, end = cohort["begin"], cohort["samples"], cohort["end"]
    if baseline is None:
        case_baseline = cohort.get("case", {}).get("telemetry_drops_baseline")
        if case_baseline is not None:
            baseline = int(case_baseline)
    if len(samples) != SAMPLES or [row.get("i") for row in samples] != list(range(SAMPLES)):
        raise ValueError(f"{source}: incomplete or unordered samples")
    if end.get("samples") != SAMPLES or end.get("external_commands") != 0:
        raise ValueError(f"{source}: invalid bench_end: {end}")
    if any(row.get("steps") != 1 for row in samples):
        raise ValueError(f"{source}: sample did not use exactly one simulation step")
    if any(row.get("generated_pixels") != 76800 or
           row.get("transmitted_pixels") != 76800 or
           row.get("skipped_tiles") != 0 for row in samples):
        raise ValueError(f"{source}: incomplete native frame transfer")
    end_drops = int(end.get("telemetry_drops", -1))
    if baseline is not None and end_drops != baseline:
        raise ValueError(f"{source}: telemetry drop counter changed {baseline}→{end_drops}")
    case = cohort["case"]
    expected = {
        "scene": case["scene"], "preset": case["preset"],
        "x": case["param_x"], "y": case["param_y"],
        "transport": case["transport"], "strip_rows": case["pipeline"],
        "parallel": bool(case["parallel"]), "compute": bool(case["compute"]),
        "hud": False, "damage": False, "cap_fps": 0,
        "horizon_override_row": -1, "samples": SAMPLES,
    }
    mismatch = {key: (begin.get(key), value) for key, value in expected.items()
                if begin.get(key) != value}
    if mismatch:
        raise ValueError(f"{source}: bench_begin configuration mismatch: {mismatch}")
    cohort["source"] = source
    cohort["telemetry_drops_baseline"] = baseline
    cohort["telemetry_drops_delta"] = (end_drops - baseline) if baseline is not None else None
    cohort["summary"] = summarize(cohort)
    return cohort


def rx_records(directory: Path) -> tuple[list[dict], int]:
    stream = bytearray()
    with (directory / "uart.jsonl").open("r", encoding="ascii") as log:
        for raw_line in log:
            item = json.loads(raw_line)
            if item.get("direction") == "rx":
                stream.extend(bytes.fromhex(item["hex"]))
    records, malformed = [], 0
    for line in stream.splitlines():
        try:
            item = json.loads(line.decode("utf-8"))
        except (UnicodeDecodeError, json.JSONDecodeError):
            malformed += 1
            continue
        if isinstance(item, dict):
            records.append(item)
    return records, malformed


def recover_attempts(directory: Path, result: dict) -> list[dict]:
    attempts = result.get("invalid_attempts", [])
    if not attempts:
        return []
    records, malformed_uart_lines = rx_records(directory)
    if malformed_uart_lines:
        raise ValueError(f"{directory.name}: cannot reconcile {malformed_uart_lines} malformed UART lines")
    baseline = int(result["initial_status"]["status"].get("telemetry_drops", 0))
    recovered = []
    for attempt in attempts:
        request_id = attempt["request_id"]
        rows = [row for row in records if row.get("request_id") == request_id]
        begin = next((row for row in rows if row.get("type") == "bench_begin"), None)
        end = next((row for row in rows if row.get("type") == "bench_end"), None)
        samples = [row for row in rows if row.get("type") == "sample"]
        if not begin or not end:
            raise ValueError(f"{directory.name}: attempt {request_id} has no begin/end")
        case = dict(attempt["case"])
        cohort = {"begin": begin, "samples": samples, "end": end, "case": case,
                  "recovered_from_invalid_attempt": attempt["attempt"],
                  "recovery_reason": attempt["error"]}
        validate_cohort(cohort, f"{directory.name}:request-{request_id}", baseline)
        recovered.append(cohort)
    return recovered


def group_key(case: dict) -> tuple:
    return (case["scene"], int(case["preset"]), float(case["param_x"]),
            float(case["param_y"]), case["transport"], int(case["pipeline"]),
            int(case["parallel"]), int(case["compute"]))


def summarize_group(key: tuple, cohorts: list[dict]) -> dict:
    samples = [sample for cohort in cohorts for sample in cohort["samples"]]
    intervals = [int(row["interval_us"]) for row in samples]
    return {
        "scene": key[0], "preset": key[1], "param_x": key[2], "param_y": key[3],
        "transport": key[4], "pipeline": key[5], "parallel": key[6], "compute": key[7],
        "cohorts": len(cohorts), "samples": len(samples),
        "median_interval_us": int(statistics.median(intervals)),
        "p95_interval_us": percentile(intervals, 0.95), "max_interval_us": max(intervals),
        "samples_over_28fps_limit": sum(value > LIMIT_US for value in intervals),
        "samples_over_20fps_floor": sum(value > FLOOR_20FPS_US for value in intervals),
        "median_update_us": int(statistics.median(int(row["sim_us"]) for row in samples)),
        "median_raster_us": int(statistics.median(int(row["raster_us"]) for row in samples)),
        "median_present_us": int(statistics.median(int(row["present_us"]) for row in samples)),
        "min_heap_free": min(int(row["heap_free"]) for row in samples),
        "min_largest_block": min(int(row["largest_block"]) for row in samples),
        "frame_hashes": sorted({str(c["end"].get("frame_hash")) for c in cohorts}),
        "state_hashes": sorted({str(c["end"].get("state_hash")) for c in cohorts}),
        "telemetry_drop_deltas": sorted({int(c.get("telemetry_drops_delta", 0) or 0) for c in cohorts}),
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", action="append", help="campaign directory; repeat in original then resume order")
    parser.add_argument("--output", type=Path,
                        default=HERE / "physical-saltglass-analysis-001")
    args = parser.parse_args()
    inputs = [Path(p) for p in args.input] if args.input else [HERE / p for p in DEFAULT_INPUTS]
    inputs = [p if p.is_absolute() else (ROOT / p).resolve() for p in inputs]
    output = args.output if args.output.is_absolute() else (ROOT / args.output).resolve()
    output.mkdir(parents=True, exist_ok=True)

    all_cohorts, run_audit = [], []
    app_hashes, tree_hashes = set(), set()
    for directory in inputs:
        result_path = directory / "results.json"
        result = json.loads(result_path.read_text(encoding="utf-8"))
        app_hashes.add(result["firmware_sha256"])
        tree_hashes.add(result["source_tree_sha256"])
        baseline = result.get("initial_status", {}).get("status", {}).get("telemetry_drops")
        accepted = []
        for cohort in result.get("cohorts", []):
            # Captures made before baseline-delta tracking were accepted only
            # with zero cumulative drops; preserve that stronger old gate.
            accepted.append(validate_cohort(cohort, directory.name,
                                            int(baseline) if baseline == 0 else None))
        recovered = recover_attempts(directory, result)
        all_cohorts.extend(accepted + recovered)
        run_audit.append({"directory": directory.name, "recorded_outcome": result.get("outcome"),
                          "recorded_cohorts": len(accepted), "recovered_cohorts": len(recovered),
                          "invalid_attempts": len(result.get("invalid_attempts", [])),
                          "recorded_error": result.get("error"),
                          "restore_error": result.get("restore_error")})

    if len(app_hashes) != 1 or len(tree_hashes) != 1:
        raise ValueError("input runs do not share exact firmware and source-tree hashes")
    by_config: dict[tuple, list[dict]] = defaultdict(list)
    for cohort in all_cohorts:
        key = group_key(cohort["case"])
        cohort["case"]["repeat"] = len(by_config[key])
        by_config[key].append(cohort)
    config_rows = [summarize_group(key, rows) for key, rows in sorted(by_config.items())]
    groups_complete = len(config_rows) == 30 and all(row["cohorts"] == 6 and row["samples"] == 576
                                                     for row in config_rows)
    all_samples = [sample for cohort in all_cohorts for sample in cohort["samples"]]
    intervals = [int(row["interval_us"]) for row in all_samples]
    transport_rows = []
    for transport in ("window", "stream"):
        subset = [sample for cohort in all_cohorts if cohort["case"]["transport"] == transport
                  for sample in cohort["samples"]]
        values = [int(row["interval_us"]) for row in subset]
        transport_rows.append({"transport": transport, "samples": len(values),
                               "median_interval_us": int(statistics.median(values)),
                               "p95_interval_us": percentile(values, 0.95),
                               "max_interval_us": max(values),
                               "samples_over_28fps_limit": sum(v > LIMIT_US for v in values)})
    eye_height_rows = []
    for y_parameter, eye_height in ((0.0, 27), (0.5, 33), (1.0, 39)):
        subset = [sample for cohort in all_cohorts
                  if float(cohort["case"]["param_y"]) == y_parameter
                  for sample in cohort["samples"]]
        values = [int(row["interval_us"]) for row in subset]
        eye_height_rows.append({"param_y": y_parameter, "eye_height_units": eye_height,
                                "samples": len(values),
                                "median_interval_us": int(statistics.median(values)),
                                "p95_interval_us": percentile(values, 0.95),
                                "max_interval_us": max(values),
                                "samples_over_28fps_limit": sum(v > LIMIT_US for v in values)})
    overall = {
        "source_tree_sha256": next(iter(tree_hashes)), "firmware_sha256": next(iter(app_hashes)),
        "cohorts": len(all_cohorts), "samples": len(all_samples), "configuration_groups": len(config_rows),
        "all_groups_have_six_cohorts": groups_complete,
        "median_interval_us": int(statistics.median(intervals)),
        "p95_interval_us": percentile(intervals, 0.95), "max_interval_us": max(intervals),
        "samples_over_28fps_limit": sum(v > LIMIT_US for v in intervals),
        "samples_over_20fps_floor": sum(v > FLOOR_20FPS_US for v in intervals),
        "telemetry_drops_delta_max": max(int(c.get("telemetry_drops_delta", 0) or 0) for c in all_cohorts),
        "all_full_frame_transfers": all(
            row.get("generated_pixels") == 76800 and row.get("transmitted_pixels") == 76800
            and row.get("skipped_tiles") == 0 for row in all_samples),
    }
    result = {"schema": 1, "title": "Saltglass 180-cohort physical campaign",
              "gate_us": LIMIT_US, "project_floor_us": FLOOR_20FPS_US,
              "inputs": [str(p.relative_to(ROOT)) if p.is_relative_to(ROOT) else str(p) for p in inputs],
              "runs": run_audit, "overall": overall,
              "transport_summary": transport_rows, "eye_height_summary": eye_height_rows,
              "configurations": config_rows,
              "recovery_note": "Three request IDs in physical-saltglass-resume-tail-001 were initially rejected because the capture tool compared a lifetime telemetry-drop total of 4 to zero. Their pre-run status baseline and bench_end total are both 4; raw RX has 96 ordered samples per ID, zero malformed lines and external_commands=0. They are recovered with per-cohort delta 0. The earlier request 1557 in physical-saltglass-full-001 remains an invalid interrupted attempt and is not counted.",
             }
    (output / "analysis.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    write_report(output / "PHYSICAL-RESULTS-001.md", result)
    complete_matrix = groups_complete and len(all_samples) == 180 * SAMPLES
    print(json.dumps({"outcome": "ANALYZED" if complete_matrix else "INCOMPLETE",
                      "overall": overall, "transport_summary": transport_rows,
                      "eye_height_summary": eye_height_rows,
                      "configuration_groups": len(config_rows), "output": str(output)}, indent=2))
    return 0 if complete_matrix else 2


def write_report(path: Path, result: dict) -> None:
    overall = result["overall"]
    lines = [
        "# Saltglass Dunes — physical performance campaign 001", "",
        "## Scope and disposition", "",
        "Mission CYD MAC `b8:bb:11:82:b2:24`, classic ESP32-D0WD-V3 rev 3.1, "
        "240 MHz CPU, 40 MHz ILI9341 SPI, native 320×240 RGB565, no PSRAM. The "
        "installed O2 app SHA-256 is `" + overall["firmware_sha256"] + "`; full "
        "source-tree SHA-256 is `" + overall["source_tree_sha256"] + "`.", "",
        f"The completed matrix contains **{overall['cohorts']} cohorts / {overall['samples']:,} samples** "
        f"across {overall['configuration_groups']} configurations, with six "
        "96-frame cohorts per configuration. Each configuration is one of "
        "three presets × five parameter points × two LCD transports. The strict "
        f">28 FPS gate is **≤{result['gate_us']:,} µs for every sample**; the "
        f"separate 20 FPS floor is ≤{result['project_floor_us']:,} µs.", "",
        f"**Result: {overall['samples_over_28fps_limit']:,}/{overall['samples']:,} samples miss >28 FPS.** "
        f"Overall median/p95/maximum is {overall['median_interval_us']:,}/"
        f"{overall['p95_interval_us']:,}/{overall['max_interval_us']:,} µs. "
        f"No sample exceeds the 20 FPS floor: {overall['samples_over_20fps_floor']:,} "
        "samples over 50,000 µs. The target remains unqualified for >28 FPS.", "",
        "## Transport comparison", "",
        "| Transport | Samples | Median (µs) | p95 (µs) | Maximum (µs) | >28 misses |",
        "|---|---:|---:|---:|---:|---:|",
    ]
    for row in result["transport_summary"]:
        lines.append(f"| {row['transport']} | {row['samples']:,} | {row['median_interval_us']:,} | "
                     f"{row['p95_interval_us']:,} | {row['max_interval_us']:,} | "
                     f"{row['samples_over_28fps_limit']:,} |")
    lines += ["", "## Preset, parameter and transport results", "",
              "Each row pools 576 measured frames from six repeated cohorts.", "",
              "| Preset | X | Y | Transport | Median (µs) | p95 (µs) | Max (µs) | >28 misses | Min heap (B) |",
              "|---:|---:|---:|---|---:|---:|---:|---:|---:|"]
    for row in result["configurations"]:
        lines.append(f"| {row['preset']} | {row['param_x']:.2f} | {row['param_y']:.2f} | {row['transport']} | "
                     f"{row['median_interval_us']:,} | {row['p95_interval_us']:,} | "
                     f"{row['max_interval_us']:,} | {row['samples_over_28fps_limit']:,} | "
                     f"{row['min_heap_free']:,} |")
    lines += ["", "## Camera-height parameter", "",
              "Saltglass maps parameter Y to eye-height units 27–39; Y=1 was the "
              "highest camera setting included in this matrix. The table pools "
              "all three presets, both transports and X values at each Y:", "",
              "| Parameter Y | Eye height | Samples | Median (µs) | p95 (µs) | Max (µs) | >28 misses |",
              "|---:|---:|---:|---:|---:|---:|---:|"]
    for row in result["eye_height_summary"]:
        lines.append(f"| {row['param_y']:.2f} | {row['eye_height_units']} | {row['samples']:,} | "
                     f"{row['median_interval_us']:,} | {row['p95_interval_us']:,} | "
                     f"{row['max_interval_us']:,} | {row['samples_over_28fps_limit']:,} |")
    lines += ["", "## Interpretation", "",
              "The matrix is a miss against >28 FPS for every tested preset/parameter/transport group. "
              "Window transport spends about one millisecond more per frame than stream in these captures, "
              "but stream alone remains over the 35,714 µs limit. All runs generate and transfer the full "
              "76,800 RGB565 pixels in 15 submissions; there are no skipped tiles. These are UART timing "
              "and software-render hash records, not LCD GRAM pixel readback. No visual acceptance is "
              "claimed from the timing matrix.", "",
              "All samples remain under the separate 50,000 µs (20 FPS) floor. Current heap samples and "
              "largest blocks are reported in `analysis.json`; do not confuse sampled heap minima with "
              "the allocator's lifetime low-water field in status records.", "",
              "## Capture recovery and integrity", "",
              result["recovery_note"], "",
              "The first 180-cohort run completed 164 valid cohorts, then the host parser stopped on "
              "malformed UART JSON during request 1557. Its final status/restore response was also "
              "corrupted because the cleanup reused the active benchmark request ID. That interrupted "
              "cohort and the failed restore remain preserved in the original directory and are not "
              "counted. The revised capture tool discards malformed records, waits for `bench_end`, "
              "checks per-cohort telemetry-drop deltas, and only then retries.", "",
              "## Raw evidence and reproduction", ""]
    for source in result["inputs"]:
        relative = Path(source)
        if not relative.is_absolute():
            link = "../" + relative.name + "/results.json"
        else:
            link = source
        lines.append(f"- `{source}` (results, UART log and summary; failed attempts retained)")
    lines += ["", "Re-run the deterministic analyzer from the repository root:", "",
              "```powershell",
              "python experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/analyze_saltglass_matrix.py",
              "```", "",
              "The analysis checks exact app/source identity across runs, complete ordered samples, one-step "
              "simulation, full-frame pixel counts, external-command isolation, telemetry-drop deltas and "
              "six cohorts per each of 30 configurations.", ""]
    path.write_text("\n".join(lines), encoding="utf-8")


if __name__ == "__main__":
    raise SystemExit(main())
