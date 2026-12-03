#!/usr/bin/env python3
"""Validate and summarize a qualify_pack.py evidence directory."""

from __future__ import annotations

import argparse
import csv
import hashlib
import json
from pathlib import Path
import statistics
import sys


SCENES = (
    "cafe_wall", "zollner", "poggendorff", "moire_bitplanes",
    "luminance_drift", "radial_sequence", "counterphase_moire",
    "cafe_wall_shear", "invert_mix", "scintillating_grid",
    "simultaneous_contrast", "cornsweet_edge",
    "silk_flow", "braided_currents", "pool_caustics", "turbulent_marble",
    "liquid_crystal", "thin_film_moire",
)
NUMERIC_FIELDS = (
    "repeat", "scene_id", "samples", "kernel_p50_us", "kernel_p95_us",
    "frame_p50_us", "frame_p95_us", "fps_at_frame_p95_x100",
    "heap_free", "heap_largest", "heap_largest_dma", "heap_integrity",
    "strength", "cancel", "hue", "speed", "phase",
    "render_cores",
    "completion_tick",
)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("evidence", type=Path, help="physical-qualification-* directory")
    args = parser.parse_args()
    folder = args.evidence.resolve()
    receipt = json.loads((folder / "receipt.json").read_text(encoding="utf-8"))
    if receipt.get("status") != "complete" or receipt.get("end_state") != "live_auto_tour":
        raise ValueError("Qualification receipt is incomplete or lacks live-tour recovery")

    raw_path = folder / receipt["serial_capture"]
    actual_rx_sha = hashlib.sha256(raw_path.read_bytes()).hexdigest()
    if actual_rx_sha != receipt.get("serial_rx_sha256"):
        raise ValueError("Raw serial capture SHA-256 differs from receipt")

    with (folder / receipt["csv"]).open(newline="", encoding="utf-8") as handle:
        rows = list(csv.DictReader(handle))
    if not rows:
        raise ValueError("Qualification CSV contains no benchmark rows")
    repeats = int(receipt["repeats"])
    scene_ids = [int(value) for value in receipt["scene_ids"]]
    expected_rows = repeats * len(scene_ids)
    if len(rows) != expected_rows or int(receipt["completed_benches"]) != expected_rows:
        raise ValueError(f"Expected {expected_rows} rows and completed benches, found {len(rows)}")
    expected_digest = receipt["source_digest_expected"]
    has_shader_controls = "hue" in rows[0]
    if any(scene_id >= 12 for scene_id in scene_ids) and not has_shader_controls:
        raise ValueError("Shader scenes require the newer BENCH control fields")
    groups: dict[str, list[dict[str, object]]] = {SCENES[i]: [] for i in scene_ids}
    seen: set[tuple[int, int]] = set()
    for raw in rows:
        row = dict(raw)
        for field in NUMERIC_FIELDS:
            if field in row and row[field] != "":
                row[field] = int(row[field])
        key = (int(row["repeat"]), int(row["scene_id"]))
        if key in seen or key[0] not in range(1, repeats + 1) or key[1] not in scene_ids:
            raise ValueError(f"Duplicate or unexpected cohort key: {key}")
        seen.add(key)
        name = SCENES[key[1]]
        if row["name"] != name or row["source_digest"] != expected_digest:
            raise ValueError(f"Scene name or source digest mismatch for {key}")
        if int(row["samples"]) != int(receipt["samples_per_bench"]):
            raise ValueError(f"Wrong sample count for {key}")
        controls = receipt["controls"]
        expected_controls = {
            "mode": controls["mode"],
            "strength": int(controls["strength"]),
            "cancel": int(controls.get("cancel", 255)),
            "hue": int(controls.get("hue", 0)),
            "speed": int(controls["speed"]),
            "phase": int(controls["phase"]),
            "render_cores": int(controls.get("cores", 1)),
        }
        if "quality" in controls:
            expected_controls["quality"] = controls["quality"]
        for field, expected in expected_controls.items():
            if field in row and row[field] != "":
                observed = row[field] if field in ("mode", "quality") else int(row[field])
                if observed != expected:
                    raise ValueError(f"Control {field} mismatch for {key}: {observed} != {expected}")
        if int(row["heap_integrity"]) != 1:
            raise ValueError(f"Heap integrity did not pass for {key}")
        if int(row["frame_p95_us"]) < int(row["frame_p50_us"]):
            raise ValueError(f"Frame p95 precedes p50 for {key}")
        expected_rate = 100000000 // int(row["frame_p95_us"])
        if int(row["fps_at_frame_p95_x100"]) != expected_rate:
            raise ValueError(f"Frame-rate reciprocal mismatch for {key}")
        if row["raw_done"] != (
            f"BENCH_DONE,tick={row['completion_tick']},source_digest={expected_digest}"):
            raise ValueError(f"Completion provenance mismatch for {key}")
        groups[name].append(row)

    if len(seen) != expected_rows:
        raise ValueError("Missing repeat/scene combinations")

    scene_summaries = []
    for scene_id in scene_ids:
        name = SCENES[scene_id]
        group = sorted(groups[name], key=lambda row: int(row["repeat"]))
        frame_p95 = [int(row["frame_p95_us"]) for row in group]
        kernel_p95 = [int(row["kernel_p95_us"]) for row in group]
        rates = [int(row["fps_at_frame_p95_x100"]) for row in group]
        scene_summaries.append({
            "scene_id": scene_id,
            "name": name,
            "repeats": len(group),
            "frame_p95_us": {"min": min(frame_p95), "median": statistics.median(frame_p95),
                             "max": max(frame_p95)},
            "kernel_p95_us": {"min": min(kernel_p95), "median": statistics.median(kernel_p95),
                              "max": max(kernel_p95)},
            "fps_at_frame_p95_x100": {"min": min(rates), "median": statistics.median(rates),
                                      "max": max(rates)},
            "heap_free_bytes": {"min": min(int(row["heap_free"]) for row in group),
                                "max": max(int(row["heap_free"]) for row in group)},
            "largest_dma_block_bytes": {"min": min(int(row["heap_largest_dma"]) for row in group),
                                        "max": max(int(row["heap_largest_dma"]) for row in group)},
            "all_heap_integrity_passed": True,
        })

    summary = {
        "status": "PASS",
        "method": "For each scene, render and display fixed-control frames; each value is a per-cohort percentile over the requested samples.",
        "interpretation": "fps_at_frame_p95_x100 is the reciprocal rate implied by p95 completed-frame service time; it is a conservative rate, not a percentile of per-frame FPS.",
        "receipt": receipt,
        "raw_serial_sha256_verified": actual_rx_sha,
        "scene_summaries": scene_summaries,
    }
    (folder / "analysis.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")

    controls = receipt["controls"]
    lines = [
        "# Optical-illusion physical qualification",
        "",
        f"- Status: **PASS** — {expected_rows} fixed-control cohorts, {repeats} repeats × {len(scene_ids)} scenes.",
        f"- Firmware SHA-256: `{receipt['firmware_sha256']}`.",
        f"- Embedded source digest: `{expected_digest}`.",
        f"- Target settings: {receipt['cpu_mhz']} MHz CPU, {receipt['lcd_write_hz'] // 1000000} MHz ILI9341 write, {receipt['native_size']} RGB565.",
        f"- Controls: mode `{controls['mode']}`, quality `{controls.get('quality', 'legacy/unknown')}`, strength {controls['strength']}, hue {controls.get('hue', 0)}, phase {controls['phase']}, speed {controls['speed']}, renderer cores {controls.get('cores', 'legacy/unknown')}, radial mode `{controls.get('radial_mode', 'reference')}`; {receipt['samples_per_bench']} frames per cohort.",
        "- Frame time includes rendering, byte swap, SPI command/transfer work, and DMA completion. Kernel time covers only the effect-row generation loop.",
        "- The displayed rate is 100 / p95 frame-service milliseconds. It should be read as a conservative service-rate bound, not a statistically calculated FPS percentile.",
        f"- Raw RX SHA-256 verified: `{actual_rx_sha}`. Raw bytes, TX/RX event log, CSV, and receipt are retained beside this report.",
        "",
        "| Scene | Kernel p95 per cohort (ms, min–median–max) | Completed-frame p95 (ms, min–median–max) | Rate at frame p95 (fps, min–median–max) | Largest DMA block (bytes) | Heap |",
        "|---|---:|---:|---:|---:|---|",
    ]
    for row in scene_summaries:
        kernel = row["kernel_p95_us"]
        frame = row["frame_p95_us"]
        fps = row["fps_at_frame_p95_x100"]
        dma = row["largest_dma_block_bytes"]
        lines.append(
            f"| {row['name']} | {kernel['min']/1000:.3f}–{kernel['median']/1000:.3f}–{kernel['max']/1000:.3f} "
            f"| {frame['min']/1000:.3f}–{frame['median']/1000:.3f}–{frame['max']/1000:.3f} "
            f"| {fps['min']/100:.2f}–{fps['median']/100:.2f}–{fps['max']/100:.2f} "
            f"| {dma['min']}–{dma['max']} | PASS |")
    lines.extend(["", "## Raw evidence", "", "- `serial-rx.bin`: exact bytes received from COM28.",
                  "- `events.jsonl`: timestamped transmitted commands and received lines.",
                  "- `benchmarks.csv`: one raw BENCH row per cohort, with completion tick and digest.",
                  "- `receipt.json`: target controls, image and source provenance, cohort count, and RX hash.",
                  "- `analysis.json`: validated machine-readable summary.", ""])
    (folder / "REPORT.md").write_text("\n".join(lines), encoding="utf-8")
    print(folder / "REPORT.md")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        raise SystemExit(1)
