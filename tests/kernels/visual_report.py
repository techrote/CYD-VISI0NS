#!/usr/bin/env python3
"""Build exact-size review sheets from the native kernel preview/oracle output.

Requires Pillow, as does the integrated gallery. No resampling or generated
artwork is used. The reference sheet is based on raw intensity before RGB565.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import math
from pathlib import Path

from PIL import Image, ImageDraw


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def reference_sheet(source: Path, destination: Path) -> None:
    width, height, label = 320, 240, 32
    rows = [(preset, cohort) for preset in range(3) for cohort in ("default", "stress")]
    sheet = Image.new("RGB", (width * 3, 54 + len(rows) * (height + label)), "#0c0f18")
    draw = ImageDraw.Draw(sheet)
    for column, title in enumerate(("NATIVE DOUBLE REFERENCE", "SELECTED COMPACT GRID", "ABS ERROR x8 (WHITE >=32 CODES)")):
        draw.text((column * width + 8, 12), title, fill="#dce6f5")
    measurements = []
    for row, (preset, cohort) in enumerate(rows):
        stem = f"interference-p{preset}-{cohort}"
        reference_path = source / f"{stem}-reference.pgm"
        selected_path = source / f"{stem}-selected.pgm"
        with Image.open(reference_path) as im:
            reference = im.convert("L")
        with Image.open(selected_path) as im:
            selected = im.convert("L")
        if reference.size != (width, height) or selected.size != reference.size:
            raise ValueError(f"Unexpected source dimensions: {stem}")
        differences = [a - b for a, b in zip(selected.tobytes(), reference.tobytes())]
        absolute = [abs(value) for value in differences]
        maximum = max(absolute)
        maximum_index = absolute.index(maximum)
        rms = math.sqrt(sum(value * value for value in differences) / len(differences))
        error_image = Image.frombytes("L", reference.size, bytes(min(255, value * 8) for value in absolute))
        y = 54 + row * (height + label)
        draw.text((8, y + 9), f"PRESET {preset} / {cohort.upper()} / RMS {rms:.3f} / MAX {maximum}", fill="#dce6f5")
        for column, im in enumerate((reference, selected, error_image)):
            sheet.paste(im.convert("RGB"), (column * width, y + label))
        measurements.append({
            "preset": preset, "cohort": cohort, "rms_intensity": rms,
            "maximum_intensity": maximum,
            "bias_intensity": sum(differences) / len(differences),
            "first_maximum_xy": [maximum_index % width, maximum_index // width],
            "reference_pgm_sha256": sha256(reference_path),
            "selected_pgm_sha256": sha256(selected_path),
        })
    sheet.save(destination / "interference-reference.png")
    (destination / "interference-reference-images.json").write_text(json.dumps({
        "scope": "HOST_NATIVE_VISUAL_REFERENCE", "target_visual_acceptance": "NOT-RUN",
        "dimensions": [width, height], "logical_updates": 180,
        "seed": "0x57415645", "default_parameters": [0.5, 0.5],
        "stress_parameters": [1.0, 1.0], "error_display_multiplier": 8,
        "error_display_saturation_codes": 32, "rows": measurements,
    }, indent=2) + "\n")


def preview_sheet(source: Path, destination: Path) -> None:
    scenes = ("plasma", "interference", "warp", "spectral", "fractal")
    width, height, label = 320, 240, 28
    sheet = Image.new("RGB", (width * 3, len(scenes) * (height + label)), "#0c0f18")
    motion = Image.new("RGB", (width * 4, len(scenes) * (height + label)), "#0c0f18")
    draw, motion_draw = ImageDraw.Draw(sheet), ImageDraw.Draw(motion)
    for row, scene in enumerate(scenes):
        y = row * (height + label)
        for preset in range(3):
            with Image.open(source / f"{scene}-p{preset}-t180.ppm") as im:
                sheet.paste(im, (preset * width, y + label))
            draw.text((preset * width + 8, y + 8), f"{scene.upper()} / PRESET {preset}", fill="#dce6f5")
        for column, tick in enumerate((60, 120, 180, 240)):
            with Image.open(source / f"{scene}-p0-t{tick}.ppm") as im:
                motion.paste(im, (column * width, y + label))
            motion_draw.text((column * width + 8, y + 8), f"{scene.upper()} / UPDATE CALL {tick + 1}", fill="#dce6f5")
    sheet.save(destination / "kernel-presets.png")
    motion.save(destination / "kernel-motion.png")


def alternatives_sheet(source: Path, destination: Path) -> None:
    """Keep rejected and selected algorithms equally visible for owner review."""
    width, height, label = 320, 240, 32
    variants = (
        ("reference", "NATIVE DOUBLE REFERENCE"),
        ("nonlinear-before", "NONLINEAR BEFORE RECONSTRUCTION"),
        ("uncompensated", "LINEAR RECONSTRUCTION FIRST"),
        ("selected", "SELECTED WITH COMPENSATION"),
    )
    rows = [(preset, cohort) for preset in range(3) for cohort in ("default", "stress")]
    sheet = Image.new("RGB", (width * len(variants), 54 + len(rows) * (height + label)), "#0c0f18")
    draw = ImageDraw.Draw(sheet)
    for column, (_, title) in enumerate(variants):
        draw.text((column * width + 8, 12), title, fill="#dce6f5")
    records = []
    for row, (preset, cohort) in enumerate(rows):
        stem = f"interference-p{preset}-{cohort}"
        with Image.open(source / f"{stem}-reference.pgm") as original:
            reference = original.convert("L").tobytes()
        record = {"preset": preset, "cohort": cohort, "variants": {}}
        for column, (name, _) in enumerate(variants):
            path = source / f"{stem}-{name}.pgm"
            with Image.open(path) as original:
                image = original.convert("L")
            if image.size != (width, height):
                raise ValueError(f"Unexpected source dimensions: {path}")
            differences = [a - b for a, b in zip(image.tobytes(), reference)]
            rms = math.sqrt(sum(value * value for value in differences) / len(differences))
            maximum = max(abs(value) for value in differences)
            first_maximum = next(i for i, value in enumerate(differences) if abs(value) == maximum)
            y = 54 + row * (height + label)
            draw.text((column * width + 8, y + 9),
                      f"P{preset} {cohort.upper()} | RMS {rms:.3f} | MAX {maximum}", fill="#dce6f5")
            sheet.paste(image.convert("RGB"), (column * width, y + label))
            record["variants"][name] = {
                "rms_intensity": rms, "maximum_intensity": maximum,
                "bias_intensity": sum(differences) / len(differences),
                "first_maximum_xy": [first_maximum % width, first_maximum // width],
                "image_sha256": sha256(path),
            }
        records.append(record)
    sheet.save(destination / "interference-alternatives.png")
    (destination / "reconstruction-comparison.json").write_text(json.dumps({
        "scope": "HOST_NATIVE_VISUAL_REFERENCE", "physical_qualification": "NOT-RUN",
        "dimensions": [width, height], "simulation_grid": [81, 61],
        "logical_updates": 180, "seed": "0x57415645",
        "default_parameters": [0.5, 0.5], "stress_parameters": [1.0, 1.0],
        "representation": "8-bit intensity before palette mapping",
        "negative_result": "Selected compensation reduces RMS in these six cohorts but increases the Prism stress maximum from 68 to 82.",
        "cohorts": records,
    }, indent=2) + "\n")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--reference-dir", type=Path, required=True)
    parser.add_argument("--preview-dir", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    reference_sheet(args.reference_dir, args.output)
    alternatives_sheet(args.reference_dir, args.output)
    if args.preview_dir:
        preview_sheet(args.preview_dir, args.output)


if __name__ == "__main__":
    main()
