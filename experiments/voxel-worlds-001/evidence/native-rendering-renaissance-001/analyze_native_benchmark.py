#!/usr/bin/env python3
"""Validate and summarize the native-only Renaissance voxel benchmark CSVs."""
from __future__ import annotations

import argparse
import csv
import json
import math
import statistics
from collections import defaultdict
from pathlib import Path


def load(path: Path) -> list[dict[str, str]]:
    with path.open(newline="", encoding="utf-8-sig") as handle:
        return list(csv.DictReader(handle))


def rank(values: list[int], percentile: int) -> int:
    ordered = sorted(values)
    return ordered[math.ceil(len(ordered) * percentile / 100) - 1]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--raw", type=Path, required=True)
    parser.add_argument("--summary", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()

    raw, summaries = load(args.raw), load(args.summary)
    required = {"source", "scene", "preset", "seed", "repeat", "sample", "mode",
                "update_ns", "raster_ns", "frame_hash", "state_hash"}
    if not raw or not summaries or not required.issubset(raw[0]):
        raise ValueError("missing raw benchmark rows/columns")
    sources = {row["source"] for row in raw} | {row["source"] for row in summaries}
    if len(sources) != 1:
        raise ValueError("mixed native source identities")
    by_group: dict[tuple[str, str, str, str], list[dict[str, str]]] = defaultdict(list)
    by_frame: dict[tuple[str, str, str, str], set[tuple[str, str]]] = defaultdict(set)
    for row in raw:
        key = (row["scene"], row["preset"], row["repeat"], row["mode"])
        by_group[key].append(row)
        by_frame[(row["scene"], row["preset"], row["repeat"], row["sample"])].add(
            (row["frame_hash"], row["state_hash"]))
    if len(by_group) != 96 or len(raw) != 9216 or len(summaries) != 96:
        raise ValueError(f"unexpected benchmark size: {len(raw)} samples, {len(by_group)} cohorts, {len(summaries)} summaries")
    if any(len(values) != 1 for values in by_frame.values()):
        raise ValueError("matched software frame/state hashes differ across modes")

    summary_map = {(r["scene"], r["preset"], r["repeat"], r["mode"]): r for r in summaries}
    if set(summary_map) != set(by_group):
        raise ValueError("raw and summary cohort keys differ")
    modes_expected = {"voxelworld": {"reference-serial", "reference-parallel", "candidate-serial", "candidate-interleave", "candidate-grouped4"},
                      "tidelock": {"reference-serial", "reference-parallel", "candidate-serial", "candidate-interleave", "candidate-grouped4"},
                      "renaissance": {"candidate-serial", "candidate-interleave", "candidate-grouped4"},
                      "expedition": {"candidate-serial", "candidate-interleave", "candidate-grouped4"}}
    for scene in modes_expected:
        for preset in range(3):
            for repeat in range(2):
                actual = {mode for s, p, r, mode in by_group if (s, p, r) == (scene, str(preset), str(repeat))}
                if actual != modes_expected[scene]:
                    raise ValueError(f"unexpected mode set for {scene}/{preset}/{repeat}: {actual}")
    for key, rows in by_group.items():
        if [int(row["sample"]) for row in rows] != list(range(1, 97)):
            raise ValueError(f"missing/duplicate timed samples in {key}")
        summary = summary_map[key]
        for source_field, median_field, p95_field, p99_field in (
            ("update_ns", "update_p50_ns", "update_p95_ns", "update_p99_ns"),
            ("raster_ns", "raster_p50_ns", "raster_p95_ns", "raster_p99_ns"),
        ):
            values = [int(row[source_field]) for row in rows]
            for percentile, field in ((50, median_field), (95, p95_field), (99, p99_field)):
                if int(summary[field]) != rank(values, percentile):
                    raise ValueError(f"summary mismatch for {key} {field}")

    aggregate = {}
    for mode in sorted({row["mode"] for row in summaries}):
        rows = [row for row in summaries if row["mode"] == mode]
        aggregate[mode] = {
            "cohorts": len(rows),
            "median_of_cohort_update_p50_ns": round(statistics.median(int(r["update_p50_ns"]) for r in rows)),
            "median_of_cohort_update_p95_ns": round(statistics.median(int(r["update_p95_ns"]) for r in rows)),
            "median_of_cohort_raster_p50_ns": round(statistics.median(int(r["raster_p50_ns"]) for r in rows)),
            "median_of_cohort_raster_p95_ns": round(statistics.median(int(r["raster_p95_ns"]) for r in rows)),
        }

    paired = {}
    for earlier, later in (("candidate-serial", "candidate-interleave"),
                           ("candidate-interleave", "candidate-grouped4")):
        comparisons = {}
        for field in ("update_p50_ns", "raster_p50_ns"):
            reductions = []
            for row in summaries:
                if row["mode"] != earlier:
                    continue
                key = (row["scene"], row["preset"], row["repeat"], later)
                before = int(row[field])
                after = int(summary_map[key][field])
                reductions.append((before - after) * 100.0 / before)
            comparisons[field + "_reduction_percent"] = {
                "median": round(statistics.median(reductions), 2),
                "minimum": round(min(reductions), 2),
                "maximum": round(max(reductions), 2),
                "paired_cohorts": len(reductions),
            }
        paired[earlier + "_to_" + later] = comparisons

    result = {
        "schema": 1,
        "source": next(iter(sources)),
        "scope": "native host computation and RGB565 raster only; no LCD transfer, SPI, or physical CYD measurements",
        "checks": {"raw_samples": len(raw), "cohorts": len(by_group), "summary_rows": len(summaries),
                   "timed_frames_per_cohort": 96, "matched_software_frame_and_state_hashes": True,
                   "summary_quantiles_recomputed": True},
        "aggregate": aggregate,
        "paired_reductions": paired,
    }
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(result, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
