#!/usr/bin/env python3
"""Summarize the bounded INTERFERENCE reconstruction experiment.

Input images and metrics come from compare_interference.cpp. Images use native
320x240 intensity values before palette mapping; no artwork is synthesized.
Requires Pillow, already used by the repository gallery.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import math
import statistics
from pathlib import Path

from PIL import Image, ImageDraw


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def cohort(record: dict) -> tuple:
    return tuple(record[key] for key in ("preset", "frequency", "contrast", "updates"))


def summarize(records: list[dict]) -> list[dict]:
    quality = [record for record in records if record["kind"] == "quality"]
    timing = [record for record in records if record["kind"] == "timing"]
    baseline = {cohort(record): record for record in quality if record["candidate"] == "grid4-selected"}
    clock_baseline = {cohort(record): record for record in timing if record["candidate"] == "grid4-selected"}
    if len(baseline) != 81 or len(quality) != 81 * 8 or len(timing) != 81 * 8:
        raise ValueError("Expected complete 81-cohort, eight-candidate qualification and timing records")
    result = []
    for name in dict.fromkeys(record["candidate"] for record in quality):
        selected = [record for record in quality if record["candidate"] == name]
        clocks = [record for record in timing if record["candidate"] == name]
        entry = {"candidate": name, "cohorts": len(selected),
                 "maximum_arena_bytes": max(record["arena_bytes"] for record in selected),
                 "pixels_worsened_total": sum(record["pixels_worsened"] for record in selected)}
        for metric in ("rms", "mean_absolute", "maximum"):
            changes = [record[metric] - baseline[cohort(record)][metric] for record in selected]
            entry[metric] = {
                "improved": sum(change < 0 for change in changes),
                "equal": sum(change == 0 for change in changes),
                "worsened": sum(change > 0 for change in changes),
                "minimum_delta": min(changes), "maximum_delta": max(changes),
            }
        for phase in ("field", "raster"):
            key = f"{phase}_median_ns"
            entry[f"{phase}_median_of_cohort_medians_ns"] = statistics.median(record[key] for record in clocks)
            entry[f"{phase}_median_matched_ratio"] = statistics.median(
                record[key] / clock_baseline[cohort(record)][key] for record in clocks)
            for record in clocks:
                values = sorted(record[f"{phase}_raw_ns"])
                if len(values) != 31 or values[len(values) // 2] != record[key]:
                    raise ValueError("Invalid raw median binding")
                if values[math.ceil(len(values) * .95) - 1] != record[f"{phase}_p95_ns"]:
                    raise ValueError("Invalid raw p95 binding")
                if values[-1] != record[f"{phase}_max_ns"]:
                    raise ValueError("Invalid raw maximum binding")
        result.append(entry)
    return result


def image_sheet(images: Path, destination: Path, records: list[dict]) -> list[dict]:
    variants = ("reference", "grid4-selected", "patch4-hard", "patch4-feather", "grid3-compensated")
    names = ("DOUBLE REFERENCE", "SELECTED 4PX GRID", "LOCAL R4 HARD", "LOCAL R4 FEATHER", "COMPENSATED 3PX GRID")
    width, height, label = 320, 240, 32
    sheet = Image.new("RGB", (width * len(variants), 54 + 6 * (height + label)), "#0c0f18")
    draw = ImageDraw.Draw(sheet)
    lookup = {(record["preset"], record["frequency"], record["candidate"]): record
              for record in records if record["kind"] == "quality" and record["updates"] == 180
              and record["frequency"] == record["contrast"] and record["frequency"] >= .5}
    outputs = []
    for column, name in enumerate(names):
        draw.text((column * width + 8, 12), name, fill="#dce6f5")
    for preset in range(3):
        for level, control in enumerate((.5, 1.0)):
            label_name = "default" if control == .5 else "stress"
            stem = f"p{preset}-{label_name}"
            with Image.open(images / f"{stem}-reference.pgm") as original:
                reference = original.convert("L").tobytes()
            for column, variant in enumerate(variants):
                path = images / f"{stem}-{variant}.pgm"
                with Image.open(path) as original:
                    frame = original.convert("L")
                if frame.size != (width, height):
                    raise ValueError(f"Unexpected dimensions in {path}")
                differences = [int(a) - b for a, b in zip(frame.tobytes(), reference)]
                rms = math.sqrt(sum(value * value for value in differences) / len(differences))
                maximum = max(abs(value) for value in differences)
                if variant != "reference":
                    recorded = lookup[preset, control, variant]
                    if not math.isclose(rms, recorded["rms"], rel_tol=1e-10) or maximum != recorded["maximum"]:
                        raise ValueError(f"Image metrics disagree with native observations: {path}")
                y = 54 + (preset * 2 + level) * (height + label)
                draw.text((column * width + 8, y + 9),
                          f"P{preset} {label_name.upper()} | RMS {rms:.3f} | MAX {maximum}", fill="#dce6f5")
                sheet.paste(frame.convert("RGB"), (column * width, y + label))
                outputs.append({"file": path.name, "sha256": digest(path), "rms": rms, "maximum": maximum})
    sheet.save(destination / "interference-local-comparison.png")

    # A nearest-neighbor 4x crop preserves the actual source-center pixels.
    # Enlarging these samples is only for review; metrics use original pixels.
    crop = Image.new("RGB", (256 * len(variants), 310), "#0c0f18")
    draw = ImageDraw.Draw(crop)
    for column, (variant, name) in enumerate(zip(variants, names)):
        with Image.open(images / f"p1-stress-{variant}.pgm") as original:
            region = original.crop((131, 18, 195, 82)).resize((256, 256), Image.Resampling.NEAREST)
        draw.text((column * 256 + 8, 12), name, fill="#dce6f5")
        draw.text((column * 256 + 8, 30), "PRISM SOURCE (163,50), NEAREST 4X", fill="#a7b7cc")
        crop.paste(region.convert("RGB"), (column * 256, 54))
    crop.save(destination / "interference-local-source.png")
    return outputs


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--raw", type=Path, required=True)
    parser.add_argument("--sanitized", type=Path, required=True)
    parser.add_argument("--images", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--sanitizer-description",
                        default="ASan, UBSan, float-cast-overflow; LeakSanitizer policy belongs to the executing environment")
    parser.add_argument("--run-receipt", type=Path,
                        help="Optional compiler/binary/runtime receipt from the executing environment")
    args = parser.parse_args()
    records = [json.loads(line) for line in args.raw.read_text().splitlines()]
    sanitized = [json.loads(line) for line in args.sanitized.read_text().splitlines()]
    if records[-1] != sanitized[-1] or not records[-1].get("pass"):
        raise ValueError("Native/sanitizer qualification mismatch")
    quality = [record for record in records if record["kind"] == "quality"]
    if quality != [record for record in sanitized if record["kind"] == "quality"]:
        raise ValueError("Native/sanitizer numerical outputs differ")
    args.output.mkdir(parents=True, exist_ok=True)
    report = {
        "schema": 1, "scope": "HOST_NATIVE_RECONSTRUCTION_EXPERIMENT", "physical": "NOT-RUN",
        "default_scene_changed": False, "kernel_protocol_changed": False,
        "seed": "0x57415645", "dimensions": [320, 240], "presets": [0, 1, 2],
        "frequency_controls": [0.0, 0.5, 1.0], "contrast_controls": [0.0, 0.5, 1.0],
        "update_counts": [60, 180, 600], "intensity_representation": "8-bit before palette mapping",
        "local_correction": "Native-pixel Q7 distance maps and Q15 sine; independent double oracle remains approximate",
        "arena_accounting": "Actual Arena alignment for grid then patch arrays; descriptor objects and host vector overhead excluded",
        "timing_excludes": ["phase and gain setup", "palette conversion", "initialization", "hashing", "LCD transfer"],
        "host_caveat": "Other engineering ran concurrently. Raw tails retained; host ratios do not predict classic ESP32 performance.",
        "qualification": records[-1], "sanitizer": args.sanitizer_description,
        "raw_sha256": digest(args.raw), "sanitized_sha256": digest(args.sanitized),
        "candidates": summarize(records), "images": image_sheet(args.images, args.output, records),
    }
    root = Path(__file__).resolve().parents[2]
    paths = [Path(__file__).resolve(), root / "tests/kernels/compare_interference.cpp",
             root / "tests/kernels/interference_motion.inc"]
    paths += sorted((root / "src/kernel_scenes").glob("*.cpp"))
    paths += [root / "src/kernel_scenes/internal.h", root / "src/kernels/math.cpp",
              root / "src/kernels/fractal.cpp", root / "src/kernels/sine_table.cpp",
              root / "include/visions/kernels/math.h", root / "include/visions/kernels/fractal.h",
              root / "include/visions/scene.h", root / "include/visions/compute.h", root / "include/visions/build.h"]
    report["source_sha256"] = {str(path.relative_to(root)): digest(path) for path in paths}
    if args.run_receipt:
        execution = json.loads(args.run_receipt.read_text())
        expected = {"optimized": digest(args.raw), "sanitized": digest(args.sanitized)}
        runs = execution["runs"]
        if len(runs) != 2 or {run["name"] for run in runs} != set(expected):
            raise ValueError("Expected optimized and sanitizer execution records")
        for run in runs:
            if run["exit_code"] != 0 or run["output_sha256"] != expected[run["name"]]:
                raise ValueError("Execution receipt does not bind these successful output files")
        report["execution"] = execution
    (args.output / "interference-local-summary.json").write_text(json.dumps(report, indent=2) + "\n")


if __name__ == "__main__":
    main()
