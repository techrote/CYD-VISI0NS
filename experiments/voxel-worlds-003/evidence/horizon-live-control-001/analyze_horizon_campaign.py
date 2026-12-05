"""Reproducibly summarize the matched physical horizon control campaign."""
from __future__ import annotations

import csv
import json
import math
import statistics
from pathlib import Path


ROOT = Path(__file__).resolve().parent
RESULT = json.loads((ROOT / "campaign-results.json").read_text(encoding="utf-8"))


def percentile(values: list[int], fraction: float) -> int:
    ordered = sorted(values)
    return ordered[max(0, math.ceil(fraction * len(ordered)) - 1)]


def summarize(cohort: dict) -> dict:
    samples = cohort["samples"]
    intervals = [int(row["interval_us"]) for row in samples]
    present = [int(row["present_us"]) for row in samples]
    raster = [int(row["raster_us"]) for row in samples]
    return {
        "request_id": cohort["begin"]["request_id"],
        "horizon_row": cohort["begin"]["horizon_override_row"],
        "samples": len(samples),
        "median_interval_us": int(statistics.median(intervals)),
        "p95_interval_us": percentile(intervals, 0.95),
        "max_interval_us": max(intervals),
        "deadline_misses_over_50000us": sum(value > 50_000 for value in intervals),
        "median_present_us": int(statistics.median(present)),
        "p95_present_us": percentile(present, 0.95),
        "median_raster_us": int(statistics.median(raster)),
        "p95_raster_us": percentile(raster, 0.95),
        "frame_hash": cohort["end"]["frame_hash"],
        "state_hash": cohort["end"]["state_hash"],
    }


if RESULT["outcome"] != "PASS":
    raise SystemExit(f"campaign outcome is {RESULT['outcome']!r}")
if len(RESULT["benchmarks"]) != 6:
    raise SystemExit("expected three matched horizon auto/54 pairs")

rows = [summarize(cohort) for cohort in RESULT["benchmarks"]]
pairs = []
for index in range(0, len(rows), 2):
    auto, explicit = rows[index:index + 2]
    a_begin = RESULT["benchmarks"][index]["begin"]
    b_begin = RESULT["benchmarks"][index + 1]["begin"]
    if (auto["horizon_row"], explicit["horizon_row"]) != (-1, 54):
        raise SystemExit(f"unexpected horizon pair at indexes {index}/{index + 1}")
    for field in ("scene", "preset", "model", "seed", "samples", "strip_rows", "parallel", "compute", "transport"):
        if a_begin[field] != b_begin[field]:
            raise SystemExit(f"pair {index // 2 + 1} mismatched {field}")
    if auto["samples"] != 96 or explicit["samples"] != 96:
        raise SystemExit("each cohort must contain exactly 96 samples")
    if (auto["frame_hash"], auto["state_hash"]) != (explicit["frame_hash"], explicit["state_hash"]):
        raise SystemExit(f"pair {index // 2 + 1} changed frame/state hash")
    pairs.append({
        "pair": index // 2 + 1,
        "scene": a_begin["scene"],
        "preset": a_begin["preset"],
        "seed": a_begin["seed"],
        "auto_median_interval_us": auto["median_interval_us"],
        "row54_median_interval_us": explicit["median_interval_us"],
        "median_delta_us_row54_minus_auto": explicit["median_interval_us"] - auto["median_interval_us"],
        "auto_p95_interval_us": auto["p95_interval_us"],
        "row54_p95_interval_us": explicit["p95_interval_us"],
        "auto_max_interval_us": auto["max_interval_us"],
        "row54_max_interval_us": explicit["max_interval_us"],
        "identical_frame_and_state_hashes": True,
    })

summary = {
    "schema": 1,
    "outcome": "PASS",
    "source_tree_sha256": RESULT["source_tree_sha256"],
    "firmware_sha256": RESULT["firmware_sha256"],
    "port": RESULT["port"],
    "target_mac": RESULT["target_mac"],
    "physical_capture_scope": RESULT["physical_capture"],
    "frame_deadline_us": 50_000,
    "frame_hash_scope": RESULT["benchmarks"][0]["end"].get("frame_hash_scope"),
    "cohorts": rows,
    "matched_pairs": pairs,
    "max_interval_us_all_cohorts": max(row["max_interval_us"] for row in rows),
    "deadline_misses_all_cohorts": sum(row["deadline_misses_over_50000us"] for row in rows),
    "physical_pixel_readback": RESULT.get("physical_pixel_readback", "not recorded"),
    "finished_utc": RESULT["finished_utc"],
}
(ROOT / "campaign-summary.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
with (ROOT / "campaign-summary.csv").open("w", newline="", encoding="utf-8") as output:
    writer = csv.DictWriter(output, fieldnames=list(rows[0]))
    writer.writeheader()
    writer.writerows(rows)
print(json.dumps({
    "outcome": summary["outcome"],
    "cohorts": len(rows),
    "matched_pairs": len(pairs),
    "max_interval_us_all_cohorts": summary["max_interval_us_all_cohorts"],
    "deadline_misses_all_cohorts": summary["deadline_misses_all_cohorts"],
    "pairs": pairs,
}, indent=2))
