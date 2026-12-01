#!/usr/bin/env python3
"""Summarise retained host CPU benchmarks; never infer ESP32 or LCD speed."""

import argparse
import csv
import json
import math
from pathlib import Path
import statistics

FIELDS = ("prepare_cpu_ns", "raster_cpu_ns", "total_cpu_ns", "total_wall_ns")
KEYS = ("effect", "repeat", "sample", "tick")


def distribution(values):
    ordered = sorted(values)
    return {
        "median": statistics.median(ordered),
        "p95": ordered[math.ceil(len(ordered) * .95) - 1],
        "p99": ordered[math.ceil(len(ordered) * .99) - 1],
        "worst": ordered[-1],
        "minimum": ordered[0],
    }


def load(path):
    with path.open(newline="") as handle:
        rows = list(csv.DictReader(handle))
    if not rows:
        raise ValueError(f"empty cohort: {path}")
    seen = set()
    for row in rows:
        key = tuple(row[k] for k in KEYS)
        if key in seen:
            raise ValueError(f"duplicate sample {key}: {path}")
        seen.add(key)
        for field in FIELDS:
            row[field] = int(row[field])
            if row[field] < 0:
                raise ValueError(f"negative duration: {path}")
        if row["prepare_cpu_ns"] + row["raster_cpu_ns"] != row["total_cpu_ns"]:
            raise ValueError(f"CPU phase accounting differs: {path}")
        if len(row["fnv32"]) != 8:
            raise ValueError(f"invalid frame hash: {path}")
        int(row["fnv32"], 16)
    return rows


def summarise(rows):
    scenes = {}
    for effect in sorted(set(row["effect"] for row in rows)):
        subset = [row for row in rows if row["effect"] == effect]
        repeats = sorted(set(row["repeat"] for row in subset), key=int)
        scenes[effect] = {
            "samples": len(subset),
            "repeats": len(repeats),
            "durations_ms": {
                field.removesuffix("_ns"): distribution([row[field] / 1e6 for row in subset])
                for field in FIELDS
            },
            "repeat_medians_ms": {
                repeat: {
                    field.removesuffix("_ns"): statistics.median(
                        row[field] / 1e6 for row in subset if row["repeat"] == repeat)
                    for field in FIELDS
                } for repeat in repeats
            },
        }
    return scenes


def analyze(paths):
    cohorts = [(path, load(path)) for path in paths]
    reference = {tuple(row[k] for k in KEYS): row["fnv32"] for row in cohorts[0][1]}
    results = {}
    for path, rows in cohorts:
        observed = {tuple(row[k] for k in KEYS): row["fnv32"] for row in rows}
        if observed.keys() != reference.keys():
            raise ValueError(f"cohort coverage differs from {paths[0]}: {path}")
        mismatches = sum(reference[key] != value for key, value in observed.items())
        if mismatches:
            raise ValueError(f"{mismatches} frame hashes differ: {path}")
        results[path.name] = {
            "labels": sorted(set(row["label"] for row in rows)),
            "samples": len(rows),
            "hash_mismatches": mismatches,
            "scenes": summarise(rows),
        }
    return {
        "schema": "cyd-material-host-kernel-benchmark-v1",
        "scope": "Linux native host only; process CPU and host wall time, no ESP32 or DMA measurement",
        "percentile_method": "nearest rank; median uses the arithmetic mean of the middle pair",
        "hash_reference": paths[0].name,
        "physical_24hz_gate": "NOT_RUN",
        "display_phase": "NOT_MEASURED",
        "cohorts": results,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cohorts", type=Path, nargs="+")
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    try:
        result = analyze(args.cohorts)
    except (ValueError, KeyError, OSError) as error:
        parser.error(str(error))
    encoded = json.dumps(result, indent=2) + "\n"
    if args.output:
        args.output.write_text(encoded)
    else:
        print(encoded, end="")


if __name__ == "__main__":
    main()
