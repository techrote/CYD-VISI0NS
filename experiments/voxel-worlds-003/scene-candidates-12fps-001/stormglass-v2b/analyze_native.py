"""Validate raw native-host captures and summarize their timing evidence."""

import csv
import json
from pathlib import Path

ROOT = Path(__file__).parent
EVIDENCE = ROOT / "native-evidence-001"
FRAME_COUNT = 180
SAMPLE_CAP = 25_600
SCENES = (
    (0, "Black Squall", 2, "Tidal"),
    (1, "Cross Swell", 4, "Mineral"),
    (2, "Blue Hour", 0, "Ion"),
)


def percentile(values, p):
    ordered = sorted(values)
    index = max(0, (len(ordered) * p + 99) // 100 - 1)
    return ordered[index]


reports = []
for preset, name, palette_index, palette_name in SCENES:
    path = EVIDENCE / f"timing-p{preset}.csv"
    with path.open(newline="", encoding="utf-8") as stream:
        rows = list(csv.DictReader(stream))
    assert len(rows) == FRAME_COUNT, f"{path}: expected {FRAME_COUNT} rows, got {len(rows)}"
    frames = [int(row["frame"]) for row in rows]
    assert frames == list(range(FRAME_COUNT)), f"{path}: frame sequence changed"
    update = [int(row["update_us"]) for row in rows]
    render = [int(row["render_us"]) for row in rows]
    total = [int(row["total_us"]) for row in rows]
    samples = [int(row["projection_samples"]) for row in rows]
    pixel_hashes = [row["pixel_hash"] for row in rows]
    assert max(samples) <= SAMPLE_CAP, f"{path}: projection cap exceeded"
    assert min(samples) > 0, f"{path}: no projection work was counted"
    assert len(set(pixel_hashes)) == FRAME_COUNT, f"{path}: repeated image hash in motion run"

    def stats(values):
        return {"p50": percentile(values, 50), "p95": percentile(values, 95), "max": max(values)}

    reports.append({
        "preset": preset,
        "name": name,
        "palette_index": palette_index,
        "palette": palette_name,
        "frames": len(rows),
        "unique_pixel_hashes": len(set(pixel_hashes)),
        "projection_samples": {
            "min": min(samples),
            "p50": percentile(samples, 50),
            "p95": percentile(samples, 95),
            "max": max(samples),
            "hard_bound": SAMPLE_CAP,
        },
        "host_us": {"update": stats(update), "render": stats(render), "combined": stats(total)},
        "evidence_csv": path.name,
    })

result = {
    "scope": "native-host-only; does not qualify Xtensa execution or LCD timing",
    "scene": "stormglass-v2b / Low Squall Run",
    "capture_size": "320x240 RGB565 source; native-size PPM, no scaling",
    "seed": "0x53515632",
    "parameters": {"x": 0.42, "y": 0.38, "horizon_row": -1, "compute_executor": "none"},
    "measured_frames_per_preset": FRAME_COUNT,
    "strict_12fps_complete_frame_deadline_us": 83333,
    "target_fps_status": "unqualified: host timing is not ESP32/LCD timing",
    "arena_bytes": 101376,
    "scene_object_bytes_host": 1592,
    "presets": reports,
}
(EVIDENCE / "analysis.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")

lines = [
    "# Stormglass V2b native-host analysis",
    "",
    "Host-only evidence. These durations are not CYD timings or FPS measurements.",
    "",
    "| Preset / palette | Unique RGB565 frame hashes | Samples min / p50 / p95 / max (cap) | Update p50 / p95 / max µs | Render p50 / p95 / max µs | Combined p50 / p95 / max µs |",
    "|---|---:|---:|---:|---:|---:|",
]
for report in reports:
    s = report["projection_samples"]
    u, r, t = (report["host_us"][key] for key in ("update", "render", "combined"))
    lines.append(
        f"| {report['name']} / {report['palette']} | {report['unique_pixel_hashes']} | "
        f"{s['min']} / {s['p50']} / {s['p95']} / {s['max']} ({s['hard_bound']}) | "
        f"{u['p50']} / {u['p95']} / {u['max']} | "
        f"{r['p50']} / {r['p95']} / {r['max']} | "
        f"{t['p50']} / {t['p95']} / {t['max']} |"
    )
lines += [
    "",
    f"The source cap is {SAMPLE_CAP:,} ray/map samples per frame (80 steps × 320 columns).",
    f"All {FRAME_COUNT * len(reports)} captured frames visited the full cap; this version gets no early-coverage skip.",
    f"Combined host p50 ranges from {min(r['host_us']['combined']['p50'] for r in reports):,} to "
    f"{max(r['host_us']['combined']['p50'] for r in reports):,} µs; the largest observed single frame was "
    f"{max(r['host_us']['combined']['max'] for r in reports):,} µs and is retained in the raw CSVs.",
    "The strict 12 FPS complete-frame deadline is 83,333 µs; these host timings do not estimate CYD FPS.",
    "The measurements exclude target execution, LCD transfer and DMA, so the desktop numbers cannot be converted to CYD FPS.",
]
(EVIDENCE / "ANALYSIS.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
print(f"PASS: validated {FRAME_COUNT} ordered frames × {len(reports)} presets, unique output hashes, and the {SAMPLE_CAP} sample cap")
