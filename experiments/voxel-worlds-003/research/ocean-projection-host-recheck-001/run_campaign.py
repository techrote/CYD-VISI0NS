#!/usr/bin/env python3
"""Randomized-block host-only recheck of Squallglass projection variants."""
from __future__ import annotations
import csv, hashlib, json, os, platform, random, statistics, subprocess, sys, time
from collections import defaultdict
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]
OUT = Path(__file__).resolve().parent
BINARIES = {
    "reference64": ROOT / "out/ocean-split-reference/Release/display_scene_benchmark.exe",
    "split32_exact": ROOT / "out/ocean-split-fast/Release/display_scene_benchmark.exe",
    "q12_approx": ROOT / "out/ocean-q12-fast/Release/display_scene_benchmark.exe",
}
SOURCES = [ROOT / "src/population/ocean.cpp", ROOT / "include/visions/population/ocean_ray.h"]
BLOCKS = 6
FRAMES = 40
WARMUP = 12
SEED = 20261204


def sha256(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for block in iter(lambda: f.read(1024 * 1024), b""):
            h.update(block)
    return h.hexdigest()


def percentile(values: list[int], p: float) -> int:
    ordered = sorted(values)
    return ordered[min(len(ordered) - 1, int((len(ordered) - 1) * p))]


def read_run(path: Path) -> dict:
    sim: dict[tuple[int, int], set[int]] = defaultdict(set)
    hashes: dict[tuple[int, int], set[str]] = defaultdict(set)
    raster: dict[tuple[int, int, str], list[int]] = defaultdict(list)
    present: dict[tuple[int, int, str], list[int]] = defaultdict(list)
    with path.open(newline="", encoding="utf-8-sig") as stream:
        for row in csv.DictReader(stream):
            if row.get("scene") != "squallglass":
                continue
            p, s = int(row["preset"]), int(row["sample"])
            sim[p, s].add(int(row["simulation_us"]))
            hashes[p, s].add(row["frame_hash"].lower())
            key = (p, int(row["rows"]), row["worker"])
            raster[key].append(int(row["raster_us"]))
            present[key].append(int(row["present_us"]))
    if len(sim) != 3 * FRAMES:
        raise RuntimeError(f"{path}: expected {3*FRAMES} sample/preset entries, got {len(sim)}")
    if any(len(v) != 1 for v in sim.values()) or any(len(v) != 1 for v in hashes.values()):
        raise RuntimeError(f"{path}: timing or frame hash was inconsistent across pipeline choices")
    sim_values = [next(iter(v)) for v in sim.values()]
    return {
        "simulation_median_us": statistics.median(sim_values),
        "simulation_p95_us": percentile(sim_values, .95),
        "frame_hashes": {f"{p}:{s}": next(iter(v)) for (p, s), v in hashes.items()},
        "raster": {f"{p}:{rows}:{worker}": {"median_us": statistics.median(v), "p95_us": percentile(v, .95)} for (p, rows, worker), v in raster.items()},
        "present": {f"{p}:{rows}:{worker}": {"median_us": statistics.median(v), "p95_us": percentile(v, .95)} for (p, rows, worker), v in present.items()},
    }


def main() -> None:
    for name, binary in BINARIES.items():
        if not binary.is_file():
            raise SystemExit(f"Missing benchmark executable for {name}: {binary}")
    try:
        head = subprocess.check_output(["git", "-C", str(ROOT), "rev-parse", "HEAD"], text=True).strip()
        dirty = subprocess.check_output(["git", "-C", str(ROOT), "status", "--porcelain"], text=True).strip()
    except Exception:
        head, dirty = "unknown", "unknown"
    metadata = {
        "study": "ocean-projection-host-recheck-001",
        "classification": "host-only; native memory sink; not ESP32 or LCD performance",
        "started_utc": datetime.now(timezone.utc).isoformat(),
        "root": str(ROOT), "head": head, "worktree_dirty": bool(dirty),
        "python": sys.version, "platform": platform.platform(),
        "blocks": BLOCKS, "frames_per_preset_per_run": FRAMES, "warmup_per_preset_per_run": WARMUP,
        "random_seed": SEED,
        "source_sha256_start": {str(p.relative_to(ROOT)): sha256(p) for p in SOURCES},
        "binaries": {name: {"path": str(p), "sha256": sha256(p), "size_bytes": p.stat().st_size} for name, p in BINARIES.items()},
        "variants": {
            "reference64": "VISIONS_OCEAN_Q12_RAY=0, VISIONS_OCEAN_SPLIT_Q15_RAY=0",
            "split32_exact": "VISIONS_OCEAN_Q12_RAY=0, VISIONS_OCEAN_SPLIT_Q15_RAY=1",
            "q12_approx": "VISIONS_OCEAN_Q12_RAY=1 (Q12 approximation; split flag irrelevant)",
        },
    }
    (OUT / "metadata.json").write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    rng = random.Random(SEED)
    runs: dict[tuple[int, str], dict] = {}
    manifest = []
    for block in range(BLOCKS):
        order = list(BINARIES)
        rng.shuffle(order)
        for position, variant in enumerate(order):
            run_name = f"block-{block+1:02d}-{position+1}-{variant}"
            csv_path = OUT / f"{run_name}.csv"
            command = [str(BINARIES[variant]), "--scene", "squallglass", "--frames", str(FRAMES), "--warmup", str(WARMUP)]
            started = time.perf_counter()
            completed = subprocess.run(command, cwd=ROOT, text=True, capture_output=True, check=True)
            elapsed = time.perf_counter() - started
            csv_path.write_text(completed.stdout, encoding="utf-8")
            if completed.stderr:
                (OUT / f"{run_name}.stderr.txt").write_text(completed.stderr, encoding="utf-8")
            parsed = read_run(csv_path)
            runs[block, variant] = parsed
            manifest.append({"block": block+1, "position": position+1, "variant": variant,
                             "command": command, "csv": csv_path.name, "csv_sha256": sha256(csv_path),
                             "wall_seconds": round(elapsed, 6), "rows": sum(1 for _ in csv_path.open(encoding="utf-8"))-1})
            print(f"{run_name}: {elapsed:.3f}s")
    metadata["source_sha256_end"] = {str(p.relative_to(ROOT)): sha256(p) for p in SOURCES}
    metadata["completed_utc"] = datetime.now(timezone.utc).isoformat()
    metadata["source_stable_during_run"] = metadata["source_sha256_start"] == metadata["source_sha256_end"]
    metadata["runs"] = manifest
    (OUT / "metadata.json").write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")

    comparisons = {}
    for candidate in ("split32_exact", "q12_approx"):
        per_case = {}
        for preset in range(3):
            for rows, worker in ((1,"serial"),(4,"serial"),(8,"serial"),(16,"serial"),(4,"two-host-threads"),(8,"two-host-threads"),(16,"two-host-threads")):
                key = f"{preset}:{rows}:{worker}"
                ratios, deltas = [], []
                for block in range(BLOCKS):
                    base = runs[block, "reference64"]["raster"][key]["median_us"]
                    cand = runs[block, candidate]["raster"][key]["median_us"]
                    ratios.append((cand / base - 1.0) * 100.0)
                    deltas.append(cand - base)
                per_case[key] = {"median_percent_change_vs_reference": round(statistics.median(ratios), 3),
                                 "block_min_percent_change": round(min(ratios), 3),
                                 "block_max_percent_change": round(max(ratios), 3),
                                 "median_delta_us": round(statistics.median(deltas), 3)}
        sim_ratios = []
        for block in range(BLOCKS):
            base = runs[block, "reference64"]["simulation_median_us"]
            cand = runs[block, candidate]["simulation_median_us"]
            sim_ratios.append((cand / base - 1.0) * 100.0)
        comparisons[candidate] = {"raster_by_preset_rows_worker": per_case,
                                  "simulation_median_percent_change_vs_reference_by_block": [round(v,3) for v in sim_ratios]}
    hash_parity = all(runs[b,"reference64"]["frame_hashes"] == runs[b,"split32_exact"]["frame_hashes"] for b in range(BLOCKS))
    report = {"classification": metadata["classification"], "metadata_file": "metadata.json",
              "exact_reference_vs_split32_hashes_match_for_all_runs": hash_parity,
              "comparisons": comparisons}
    (OUT / "summary.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(f"Exact-reference/split32 frame hashes match: {hash_parity}")
    print(f"Evidence directory: {OUT}")

if __name__ == "__main__":
    main()

