#!/usr/bin/env python3
"""Summarize complete physical windows while preserving a failed cohort's status."""
from __future__ import annotations
import argparse
import csv
import hashlib
import json
import math
from pathlib import Path
from evaluate import validate_window

def nearest_rank(values: list[int], percentile: int) -> int:
    if not values: raise ValueError("No samples")
    if not 1 <= percentile <= 100: raise ValueError("Invalid percentile")
    return sorted(values)[math.ceil(len(values)*percentile/100)-1]

def summarize(window: dict) -> dict:
    begin, samples, end = window["begin"], window["samples"], window["end"]
    validate_window(begin, samples, end, begin["samples"])
    if end.get("telemetry_drops") != window["before"].get("telemetry_drops"):
        raise ValueError("Telemetry loss occurred during the window")
    result = dict(window["case"])
    result.update(seed=begin["seed"], palette=begin["palette"], x=begin["x"], y=begin["y"],
                  samples=len(samples), cap_fps=begin["cap_fps"], simulation=begin["simulation"],
                  present_fps=len(samples)*1_000_000/sum(s["interval_us"] for s in samples),
                  heap_free_min=min(s["heap_free"] for s in samples), largest_block_min=min(s["largest_block"] for s in samples),
                  state_hash=end["state_hash"])
    for field in ("sim_us", "raster_us", "compose_us", "submit_us", "wait_us", "present_us", "interval_us",
                  "main_render_us", "worker_render_us", "join_us", "service_gap_us"):
        values = [s[field] for s in samples]
        for suffix, value in (("p50", nearest_rank(values,50)), ("p95",nearest_rank(values,95)),
                              ("p99",nearest_rank(values,99)), ("max",max(values))):
            result[f"{field}_{suffix}"] = value
    if end.get("cpu_sampler"):
        a, b = end["cpu_begin"], end["cpu_end"]
        for core in range(2):
            total = (b[2*core]-a[2*core]) & 0xffffffff
            busy = (b[2*core+1]-a[2*core+1]) & 0xffffffff
            if busy > total: raise ValueError("Inconsistent CPU tick counters")
            result[f"core{core}_busy_tick_percent"] = 100*busy/total if total else None
    return result

def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    args = parser.parse_args()
    folder = args.folder.resolve()
    capture = json.loads((folder/"capture.json").read_text())
    rows = []
    for entry in capture["windows"]:
        path = (folder/entry["file"]).resolve()
        if not path.is_relative_to(folder): raise ValueError("Invalid capture file path")
        if hashlib.sha256(path.read_bytes()).hexdigest() != entry["sha256"]: raise ValueError("Capture checksum mismatch")
        rows.append(summarize(json.loads(path.read_text())))
    summary = {"schema":1,"evidence":"physical-firmware-capture", "capture_status":capture["status"],
               "source":capture["source_expected"],"complete_windows":len(rows),"windows":rows,
               "limits":["Software present completion is not panel scanout or contact-to-photon latency.",
                         "Main and worker render times overlap; phase totals must not be added indiscriminately.",
                         "CPU occupancy is tick-sampled task attribution, not cycle-exact utilization.",
                         "Warmup, fixed-step-per-present timing and serial dump are separate intervals."]}
    (folder/"summary.json").write_text(json.dumps(summary,indent=2)+"\n")
    if rows:
        keys = list(dict.fromkeys(key for row in rows for key in row))
        with (folder/"summary.csv").open("w",newline="") as f:
            writer=csv.DictWriter(f,fieldnames=keys);writer.writeheader();writer.writerows(rows)
    print(json.dumps({"capture_status":capture["status"],"complete_windows":len(rows),"summary":str(folder/"summary.json")}))

if __name__ == "__main__": main()
