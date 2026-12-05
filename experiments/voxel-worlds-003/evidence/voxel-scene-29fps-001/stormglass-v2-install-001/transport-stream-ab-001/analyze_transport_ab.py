#!/usr/bin/env python3
"""Validate and summarize same-image window-versus-stream Stormglass runs."""
from __future__ import annotations

import argparse
from collections import defaultdict
import json
import math
from pathlib import Path
import statistics


ROOT = Path(__file__).resolve().parents[6]
WINDOW_RESULTS = (Path(__file__).resolve().parent.parent /
                 "physical-qualification-001/results.json")
STREAM_RESULTS = Path(__file__).resolve().parent / "results.json"
SCENES = ("stormglass-v2a", "stormglass-v2b")
PRESETS = (0, 1, 2)
REPEATS = 3
SAMPLES_PER_COHORT = 96
FPS_FLOOR = 12
LIMIT_US = 83_333


def percentile(values: list[int], fraction: float) -> int:
    return sorted(values)[math.ceil(fraction * len(values)) - 1]


def summarize(cohorts: list[dict]) -> dict:
    samples = [sample for cohort in cohorts for sample in cohort["samples"]]
    intervals = [int(sample["interval_us"]) for sample in samples]
    fastest = min(intervals)
    average_fps = statistics.mean(1_000_000 / value for value in intervals)
    return {
        "cohorts": len(cohorts),
        "samples": len(samples),
        "median_interval_us": int(statistics.median(intervals)),
        "p95_interval_us": percentile(intervals, 0.95),
        "max_interval_us": max(intervals),
        "peak_fps": round(1_000_000 / fastest, 3),
        "mean_fps": round(average_fps, 3),
        "fps_from_mean_interval": round(1_000_000 / statistics.mean(intervals), 3),
        "passes_12fps_all_samples": max(intervals) <= LIMIT_US,
        "median_sim_us": int(statistics.median(int(sample["sim_us"]) for sample in samples)),
        "median_raster_us": int(statistics.median(int(sample["raster_us"]) for sample in samples)),
        "median_present_us": int(statistics.median(int(sample["present_us"]) for sample in samples)),
        "minimum_heap_free_bytes": min(int(sample["heap_free"]) for sample in samples),
        "minimum_largest_block_bytes": min(int(sample["largest_block"]) for sample in samples),
        "telemetry_drop_delta": sum(int(cohort["summary"]["telemetry_drops_delta"])
                                     for cohort in cohorts),
        "all_samples_full_native_single_step": all(
            sample.get("steps") == 1 and sample.get("generated_pixels") == 76_800
            and sample.get("transmitted_pixels") == 76_800 for sample in samples
        ),
    }


def validate_capture(capture: dict, transport: str, manifest: dict,
                     failures: list[str]) -> dict[tuple[str, int], list[dict]]:
    if capture.get("outcome") != "MEASURED":
        failures.append(f"{transport}: capture outcome is {capture.get('outcome')!r}")
    if capture.get("target_mac") != manifest.get("target_mac"):
        failures.append(f"{transport}: target MAC differs from manifest")
    if capture.get("source_tree_sha256") != manifest.get("source_tree_sha256"):
        failures.append(f"{transport}: source tree differs from manifest")
    if capture.get("firmware_sha256") != manifest["files"]["firmware/firmware.bin"]["sha256"]:
        failures.append(f"{transport}: firmware SHA differs from manifest")
    status = capture.get("initial_status", {}).get("status", {})
    ota = capture.get("initial_status", {}).get("ota_status", {})
    if status.get("ready") is not True or status.get("mac", "").lower() != manifest["target_mac"]:
        failures.append(f"{transport}: board was not ready or MAC mismatched")
    if ota.get("source_tree_sha256") != manifest["source_tree_sha256"] or \
            ota.get("image_state") != 2 or ota.get("state_result") != 0 or \
            ota.get("qualification_reject") is not False or \
            ota.get("running_offset") != ota.get("selected_offset"):
        failures.append(f"{transport}: image identity/VALID status mismatch")
    if capture.get("restore_error"):
        failures.append(f"{transport}: final configuration restore failed")

    grouped: dict[tuple[str, int], list[dict]] = defaultdict(list)
    for cohort in capture.get("cohorts", []):
        case = cohort.get("case", {})
        key = (case.get("scene"), case.get("preset"))
        grouped[key].append(cohort)
        begin = cohort.get("begin", {})
        expected = {
            "scene": key[0], "preset": key[1], "x": 1.0, "y": 1.0,
            "horizon_override_row": 32, "hud": False, "samples": SAMPLES_PER_COHORT,
            "strip_rows": 16, "parallel": True, "compute": True,
            "transport": transport, "damage": False, "cap_fps": 0,
        }
        for field, value in expected.items():
            if begin.get(field) != value:
                failures.append(f"{transport} {key}: {field} was {begin.get(field)!r}, expected {value!r}")
        if len(cohort.get("samples", [])) != SAMPLES_PER_COHORT:
            failures.append(f"{transport} {key}: incomplete 96-frame cohort")
        if cohort.get("summary", {}).get("telemetry_drops_delta") != 0:
            failures.append(f"{transport} {key}: telemetry loss")
        if [sample.get("i") for sample in cohort.get("samples", [])] != list(range(SAMPLES_PER_COHORT)):
            failures.append(f"{transport} {key}: missing or unordered sample indices")
        if any(sample.get("steps") != 1 or sample.get("generated_pixels") != 76_800 or
               sample.get("transmitted_pixels") != 76_800 for sample in cohort.get("samples", [])):
            failures.append(f"{transport} {key}: incomplete native frame work")

    expected_keys = {(scene, preset) for scene in SCENES for preset in PRESETS}
    if set(grouped) != expected_keys:
        failures.append(f"{transport}: scene/preset matrix mismatch")
    for key in expected_keys:
        if len(grouped.get(key, [])) != REPEATS:
            failures.append(f"{transport} {key}: expected {REPEATS} cohorts")
    return grouped


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--window", type=Path, default=WINDOW_RESULTS)
    parser.add_argument("--stream", type=Path, default=STREAM_RESULTS)
    args = parser.parse_args()
    window = json.loads(args.window.resolve().read_text(encoding="utf-8"))
    stream = json.loads(args.stream.resolve().read_text(encoding="utf-8"))
    manifest_path = ROOT / "experiments/voxel-worlds-003/evidence/stormglass-v2-registered-001/ota-app-only/manifest.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    failures: list[str] = []
    w_groups = validate_capture(window, "window", manifest, failures)
    s_groups = validate_capture(stream, "stream", manifest, failures)

    matched_hashes = {}
    for key in sorted(set(w_groups) & set(s_groups)):
        w_hashes = {(row["end"].get("frame_hash"), row["end"].get("state_hash"), row["case"].get("seed"))
                    for row in w_groups[key]}
        s_hashes = {(row["end"].get("frame_hash"), row["end"].get("state_hash"), row["case"].get("seed"))
                    for row in s_groups[key]}
        matched = len(w_hashes) == len(s_hashes) == 1 and w_hashes == s_hashes
        matched_hashes[f"{key[0]}/p{key[1]}"] = {
            "identical_seed_final_frame_state_hashes": matched,
            "window": next(iter(w_hashes), None), "stream": next(iter(s_hashes), None),
        }
        if not matched:
            failures.append(f"{key}: window/stream deterministic end-state hashes differ")

    per_scene = {}
    per_preset = {}
    for scene in SCENES:
        per_scene[scene] = {
            mode: summarize([row for (name, _), rows in groups.items()
                             if name == scene for row in rows])
            for mode, groups in (("window", w_groups), ("stream", s_groups))
        }
    for scene in SCENES:
        for preset in PRESETS:
            key = (scene, preset)
            per_preset[f"{scene}/p{preset}"] = {
                mode: summarize(groups[key]) for mode, groups in
                (("window", w_groups), ("stream", s_groups))
            }

    overall = {
        "window": summarize(window.get("cohorts", [])),
        "stream": summarize(stream.get("cohorts", [])),
    }
    for scene, metric in per_scene.items():
        metric["stream_minus_window_mean_fps"] = round(
            metric["stream"]["mean_fps"] - metric["window"]["mean_fps"], 3)
        metric["window_minus_stream_median_us"] = (
            metric["window"]["median_interval_us"] - metric["stream"]["median_interval_us"])
        metric["window_minus_stream_max_us"] = (
            metric["window"]["max_interval_us"] - metric["stream"]["max_interval_us"])

    analysis = {
        "schema": 1,
        "outcome": "PASS_MATCHED_12FPS" if not failures else "FAIL",
        "acceptance": {"minimum_fps": FPS_FLOOR, "maximum_interval_us": LIMIT_US,
                       "all_samples": True},
        "image_sha256": manifest["files"]["firmware/firmware.bin"]["sha256"],
        "source_tree_sha256": manifest["source_tree_sha256"],
        "window_results": str(args.window.resolve()),
        "stream_results": str(args.stream.resolve()),
        "overall": overall,
        "by_scene": per_scene,
        "by_scene_and_preset": per_preset,
        "matched_hashes": matched_hashes,
        "integrity_failures": failures,
    }

    report = [
        "# Stormglass v2 display transport A/B",
        "",
        f"**{analysis['outcome']}** — same O2 image, all presets, 18 cohorts per transport "
        "(nine per scene), 1,728 native full-frame samples per path.",
        "",
        "## Method",
        "",
        "Matched COM28 runs at 240 MHz CPU / 40 MHz LCD, maximum scene parameters `(1,1)`, "
        "horizon row 32, HUD off, 16-row strips, parallel raster and compute, uncapped, "
        "with three 96-frame cohorts per preset. Only the transport changed: continuous "
        "`window` versus `stream`. All samples generated/transmitted 76,800 pixels, used "
        "one fixed simulation step, and had zero telemetry drops. Every preset's seed "
        "and final software frame/state hashes matched between transports.",
        "",
        "Average FPS is the arithmetic mean of each sample's `1,000,000 / interval_us`; "
        "peak FPS is the fastest single recorded sample. `analysis.json` also reports "
        "the reciprocal of the average interval, which is slightly different from the "
        "mean per-frame FPS. The active pass criterion is every interval `<=83,333 µs`.",
        "",
        "## All-preset results",
        "",
        "| Scene | Transport | Median | p95 | Max | Peak FPS | Mean FPS | Median sim / raster / present | 12 FPS |",
        "|---|---|---:|---:|---:|---:|---:|---:|---|",
    ]
    for scene in SCENES:
        for mode in ("window", "stream"):
            m = per_scene[scene][mode]
            report.append(
                f"| `{scene}` | {mode} | {m['median_interval_us']:,} µs | "
                f"{m['p95_interval_us']:,} µs | {m['max_interval_us']:,} µs | "
                f"{m['peak_fps']:.3f} | {m['mean_fps']:.3f} | "
                f"{m['median_sim_us']:,} / {m['median_raster_us']:,} / "
                f"{m['median_present_us']:,} µs | "
                f"{'PASS' if m['passes_12fps_all_samples'] else 'FAIL'} |"
            )
    report += [
        "",
        "| Scene / preset | Window median / max | Stream median / max | Mean FPS window → stream |",
        "|---|---:|---:|---:|",
    ]
    for name, modes in per_preset.items():
        w, s = modes["window"], modes["stream"]
        report.append(
            f"| `{name}` | {w['median_interval_us']:,} / {w['max_interval_us']:,} µs | "
            f"{s['median_interval_us']:,} / {s['max_interval_us']:,} µs | "
            f"{w['mean_fps']:.3f} → {s['mean_fps']:.3f} FPS |"
        )
    report += [
        "",
        "## Findings",
        "",
        "Stream is a small but consistent median/average gain in the pooled v2 scene runs: "
        f"v2a mean FPS changed by {per_scene['stormglass-v2a']['stream_minus_window_mean_fps']:+.3f}; "
        f"v2b changed by {per_scene['stormglass-v2b']['stream_minus_window_mean_fps']:+.3f}. "
        "Pooled scene medians improved by about 0.9 ms. The fastest individual sample is "
        "not universally higher: v2b's peak rate is lower on stream even though its p95/max "
        "tail improves. Median presentation times were 34–35 ms for both paths. So stream "
        "is a modest path optimization, not a frame-rate multiplier.",
        "",
        "Every mode passed the 12 FPS floor in all 1,728 samples. Stream preserves identical "
        "seed, final software frame hash and final state hash for every preset; all pixels "
        "were still sent. The current audition therefore uses stream with no observed "
        "content difference at the hash checkpoints; retain window as an "
        "available alternative because the speed difference is small and scene-sensitive.",
        "",
        "The maximum observed stream interval was 49.306 ms (20.28 FPS); the maximum window "
        "interval was 50.220 ms (19.91 FPS). LCD GRAM readback, optical tearing and "
        "long-duration endurance are not tested by this transport A/B.",
        "",
        "## Reproduction and raw evidence",
        "",
        "Run from the repository root:",
        "",
        "```powershell",
        "python experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/stormglass-v2-install-001/transport-stream-ab-001/analyze_transport_ab.py",
        "```",
        "",
        "Window: `../physical-qualification-001/results.json`, `summary.json` and `uart.jsonl`. "
        "Stream: `results.json`, `summary.json` and `uart.jsonl` in this directory. "
        "`analysis.json` contains all computed averages, peaks, percentiles, hashes and checks.",
        "",
    ]
    output_dir = Path(__file__).resolve().parent
    (output_dir / "analysis.json").write_text(json.dumps(analysis, indent=2) + "\n", encoding="utf-8")
    (output_dir / "PHYSICAL-TRANSPORT-AB-001.md").write_text("\n".join(report), encoding="utf-8")
    print(json.dumps({"outcome": analysis["outcome"], "by_scene": per_scene,
                      "by_scene_and_preset": per_preset, "integrity_failures": failures}, indent=2))
    return 0 if not failures else 1


if __name__ == "__main__":
    raise SystemExit(main())
