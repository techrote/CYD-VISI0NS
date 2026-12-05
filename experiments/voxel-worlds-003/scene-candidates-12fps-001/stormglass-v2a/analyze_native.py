from __future__ import annotations

import csv
import json
from pathlib import Path


EVIDENCE = Path(__file__).parent / "native-evidence-001"
MAX_SAMPLES = 15_360
MEASURED_FRAMES = 180
PRESETS = {
    0: ("Cobalt Break", 2, "Tidal"),
    1: ("Ember Breach", 4, "Mineral"),
    2: ("Green Tempest", 7, "Verdant"),
}


def percentile(values: list[int], p: int) -> int:
    ordered = sorted(values)
    rank = max(1, (len(ordered) * p + 99) // 100)
    return ordered[rank - 1]


def summarize(preset: int, description: tuple[str, int, str]) -> dict[str, object]:
    path = EVIDENCE / f"timing-p{preset}.csv"
    with path.open(newline="", encoding="utf-8") as stream:
        rows = list(csv.DictReader(stream))
    if len(rows) != MEASURED_FRAMES:
        raise SystemExit(f"{path}: expected {MEASURED_FRAMES} rows, got {len(rows)}")
    if [int(row["frame"]) for row in rows] != list(range(MEASURED_FRAMES)):
        raise SystemExit(f"{path}: frame sequence missing or reordered")
    unique_frames = len({row["pixel_hash"] for row in rows})
    if unique_frames < 2:
        raise SystemExit(f"{path}: output did not visibly animate in the recorded hashes")
    samples = [int(row["projection_samples"]) for row in rows]
    if max(samples) > MAX_SAMPLES:
        raise SystemExit(f"{path}: projection sample bound exceeded: {max(samples)}")
    times = {
        name: [int(row[column]) for row in rows]
        for name, column in (("update", "update_us"), ("raster", "raster_us"), ("combined", "total_us"))
    }
    label, palette_index, palette_name = description
    return {
        "preset": preset,
        "name": label,
        "palette_index": palette_index,
        "palette": palette_name,
        "frames": len(rows),
        "unique_pixel_hashes": unique_frames,
        "projection_samples": {
            "min": min(samples), "p50": percentile(samples, 50),
            "p95": percentile(samples, 95), "max": max(samples),
            "hard_bound": MAX_SAMPLES,
        },
        "host_us": {
            key: {"p50": percentile(values, 50), "p95": percentile(values, 95), "max": max(values)}
            for key, values in times.items()
        },
        "evidence_csv": path.name,
    }


def main() -> int:
    results = [summarize(preset, description) for preset, description in PRESETS.items()]
    result = {
        "scope": "native-host-only; does not qualify Xtensa execution or LCD timing",
        "scene": "stormglass-v2a / Cobalt Runnel",
        "capture_size": "320x240 RGB565 source, written as native-size PPM",
        "seed": "0x53544732",
        "parameters": {"x": 0.53, "y": 0.38, "horizon_row": -1, "compute_executor": "none"},
        "measured_frames_per_preset": MEASURED_FRAMES,
        "strict_12fps_complete_frame_deadline_us": 83_333,
        "presets": results,
    }
    (EVIDENCE / "analysis.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    lines = [
        "# Stormglass native-host analysis",
        "",
        "Host-only result. These times are not ESP32 frame times or FPS evidence.",
        "",
        "| Preset | Unique RGB565 frame hashes | Samples min / p50 / p95 / max (cap) | Update p50 / p95 / max µs | Raster p50 / p95 / max µs | Combined p50 / p95 / max µs |",
        "|---|---:|---:|---:|---:|---:|",
    ]
    for row in results:
        s = row["projection_samples"]
        h = row["host_us"]
        lines.append(
            f"| {row['name']} / {row['palette']} | {row['unique_pixel_hashes']} "
            f"| {s['min']} / {s['p50']} / {s['p95']} / {s['max']} ({s['hard_bound']}) "
            f"| {h['update']['p50']} / {h['update']['p95']} / {h['update']['max']} "
            f"| {h['raster']['p50']} / {h['raster']['p95']} / {h['raster']['max']} "
            f"| {h['combined']['p50']} / {h['combined']['p95']} / {h['combined']['max']} |"
        )
    lines += [
        "",
        "The frame cap of 15,360 ray/map visits is a source-level upper bound (48 steps × 320 columns).",
        "The 12 FPS complete-frame deadline is 83,333 µs. These host timings do not estimate CYD FPS.",
        "",
    ]
    (EVIDENCE / "ANALYSIS.md").write_text("\n".join(lines), encoding="utf-8")
    print("PASS: 3 CSVs, 540 ordered frames, sample bounds, analysis.json and ANALYSIS.md")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
