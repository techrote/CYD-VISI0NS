#!/usr/bin/env python3
"""Compare Squallglass host measurements and deterministic gallery output."""

from __future__ import annotations

import argparse
import csv
import json
import statistics
from pathlib import Path

from PIL import Image, ImageChops, ImageStat


def read_benchmark(path: Path) -> dict:
    by_preset: dict[int, dict] = {}
    with path.open(newline="", encoding="utf-8-sig") as stream:
        reader = csv.DictReader(stream)
        for row in reader:
            if row.get("scene") != "squallglass":
                continue
            preset = int(row["preset"])
            sample = int(row["sample"])
            group = by_preset.setdefault(preset, {"samples": {}, "raster": {}})
            sample_row = group["samples"].setdefault(sample, {
                "hashes": set(), "simulation_us": []
            })
            sample_row["hashes"].add(row["frame_hash"].lower())
            sample_row["simulation_us"].append(int(row["simulation_us"]))
            choice = (int(row["rows"]), row["worker"])
            group["raster"].setdefault(choice, []).append(int(row["raster_us"]))

    result = {}
    for preset, group in by_preset.items():
        sample_hashes = {
            str(sample): sorted(item["hashes"])
            for sample, item in group["samples"].items()
        }
        simulation = [
            statistics.median(item["simulation_us"])
            for item in group["samples"].values()
        ]
        raster = {
            f"{rows}-{worker}": {
                "median_us": statistics.median(values),
                "p95_us": sorted(values)[int((len(values) - 1) * 0.95)],
            }
            for (rows, worker), values in group["raster"].items()
        }
        result[preset] = {
            "samples": len(group["samples"]),
            "one_hash_per_sample": all(len(hashes) == 1 for hashes in sample_hashes.values()),
            "frame_hashes": sample_hashes,
            "simulation_median_us": statistics.median(simulation),
            "simulation_p95_us": sorted(simulation)[int((len(simulation) - 1) * 0.95)],
            "raster": raster,
        }
    return result


def compare_gallery(reference: Path, candidate: Path) -> dict:
    reference_image = Image.open(reference).convert("RGB")
    candidate_image = Image.open(candidate).convert("RGB")
    if reference_image.size != candidate_image.size:
        raise ValueError(f"Image dimensions differ: {reference_image.size} vs {candidate_image.size}")
    delta = ImageChops.difference(reference_image, candidate_image)
    channels = delta.split()
    maximum = ImageChops.lighter(ImageChops.lighter(channels[0], channels[1]), channels[2])
    changed = maximum.point(lambda value: 255 if value else 0).histogram()[255]
    return {
        "size": list(reference_image.size),
        "changed_pixels": changed,
        "changed_fraction": changed / (reference_image.width * reference_image.height),
        "mean_absolute_channel_delta": sum(ImageStat.Stat(delta).mean) / 3.0,
        "maximum_channel_delta": max(channel.getextrema()[1] for channel in channels),
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--reference-csv", type=Path, required=True)
    parser.add_argument("--candidate-csv", type=Path, required=True)
    parser.add_argument("--reference-gallery", type=Path, required=True)
    parser.add_argument("--candidate-gallery", type=Path, required=True)
    parser.add_argument("--out", type=Path)
    args = parser.parse_args()

    reference = read_benchmark(args.reference_csv)
    candidate = read_benchmark(args.candidate_csv)
    presets = sorted(set(reference) & set(candidate))
    report = {"scene": "squallglass", "presets": {}}
    for preset in presets:
        ref, fast = reference[preset], candidate[preset]
        shared_samples = set(ref["frame_hashes"]) & set(fast["frame_hashes"])
        equal = sum(
            ref["frame_hashes"][sample] == fast["frame_hashes"][sample]
            for sample in shared_samples
        )
        pixel_diff = compare_gallery(
            args.reference_gallery / f"squallglass-{preset}.ppm",
            args.candidate_gallery / f"squallglass-{preset}.ppm",
        )
        report["presets"][preset] = {
            "reference": {k: v for k, v in ref.items() if k != "frame_hashes"},
            "candidate": {k: v for k, v in fast.items() if k != "frame_hashes"},
            "benchmark_frames_equal": equal,
            "benchmark_frames_compared": len(shared_samples),
            "gallery_pixel_difference": pixel_diff,
        }
    encoded = json.dumps(report, indent=2, sort_keys=True)
    print(encoded)
    if args.out:
        args.out.write_text(encoded + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
