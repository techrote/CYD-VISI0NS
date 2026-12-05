#!/usr/bin/env python3
"""Summarize complete physical windows while preserving a failed cohort's status."""
from __future__ import annotations
import argparse
import csv
import hashlib
import json
import math
from pathlib import Path
from evaluate import validate_begin, validate_window

def nearest_rank(values: list[int], percentile: int) -> int:
    if not values: raise ValueError("No samples")
    if not 1 <= percentile <= 100: raise ValueError("Invalid percentile")
    return sorted(values)[math.ceil(len(values)*percentile/100)-1]

def lifecycle_summary(windows: list[dict]) -> dict:
    """Compare repeated *matching* post-window states without declaring a leak."""
    groups = {}
    fields = ("source", "scene", "preset", "model", "seed", "palette", "x", "y", "hud",
              "strip_rows", "parallel", "compute", "transport", "damage", "samples", "warmup")
    for window in windows:
        begin, after = window["begin"], window["after"]
        for name in ("heap_free", "largest_block", "loop_stack_hwm_bytes", "worker_stack_hwm_bytes"):
            if type(after.get(name)) is not int or after[name] < 0:
                raise ValueError("Incomplete lifecycle memory observation: " + name)
        if after["largest_block"] > after["heap_free"]:
            raise ValueError("Inconsistent lifecycle heap observation")
        key = tuple(begin[name] for name in fields)
        groups.setdefault(key, []).append(after)
    cohorts = []
    for key, observations in groups.items():
        if len(observations) < 2: continue
        first, last = observations[0], observations[-1]
        cohort = dict(zip(fields, key))
        cohort.update(visits=len(observations),
                      heap_free_first=first["heap_free"], heap_free_last=last["heap_free"],
                      heap_free_delta=last["heap_free"]-first["heap_free"],
                      largest_block_first=first["largest_block"], largest_block_last=last["largest_block"],
                      largest_block_delta=last["largest_block"]-first["largest_block"],
                      heap_free_min=min(o["heap_free"] for o in observations),
                      largest_block_min=min(o["largest_block"] for o in observations),
                      loop_stack_hwm_min=min(o["loop_stack_hwm_bytes"] for o in observations),
                      worker_stack_hwm_min=min(o["worker_stack_hwm_bytes"] for o in observations))
        # Preserve intermediate dips too; a later recovery must remain visible.
        cohort["decrease_observed"] = (cohort["heap_free_min"] < cohort["heap_free_first"] or
                                        cohort["largest_block_min"] < cohort["largest_block_first"])
        cohorts.append(cohort)
    return {"repeated_cohorts": len(cohorts), "cohorts": cohorts,
            "scope": "Post-window allocator observations for identical workloads; a decrease requires review, and a finite stable cohort does not prove absence of leaks. Lazy driver/worker allocation and fragmentation remain separate explanations."}

def summarize(window: dict) -> dict:
    begin, samples, end = window["begin"], window["samples"], window["end"]
    validate_begin(begin,window["case"],window["before"])
    validate_window(begin, samples, end, begin["samples"])
    if end.get("telemetry_drops") != window["before"].get("telemetry_drops"):
        raise ValueError("Telemetry loss occurred during the window")
    result = dict(window["case"])
    result["window_status"]=window.get("status","unrecorded")
    result.update(seed=begin["seed"], palette=begin["palette"], x=begin["x"], y=begin["y"],
                  samples=len(samples), cap_fps=begin["cap_fps"], simulation=begin["simulation"],
                  present_fps=len(samples)*1_000_000/sum(s["interval_us"] for s in samples),
                  heap_free_min=min(s["heap_free"] for s in samples), largest_block_min=min(s["largest_block"] for s in samples),
                  state_hash=end["state_hash"],frame_hash=end["frame_hash"],matched_oracle=window.get("matched_oracle","unchecked"))
    result.update(transport=begin["transport"],damage=begin["damage"],compute=begin["compute"],model=begin["model"],
                  generated_pixels=sum(s["generated_pixels"] for s in samples),
                  transmitted_pixels=sum(s["transmitted_pixels"] for s in samples),
                  submissions=sum(s["submissions"] for s in samples),
                  fullscreen_pixel_fraction=sum(s["transmitted_pixels"] for s in samples)/(len(samples)*76800))
    if "after" in window:
        after = window["after"]
        result.update(transition_us=after["transition_us"],
                      loop_stack_hwm_bytes=after["loop_stack_hwm_bytes"],
                      worker_stack_hwm_bytes=after["worker_stack_hwm_bytes"])
    for field in ("sim_us", "raster_us", "compose_us", "submit_us", "wait_us", "present_us", "interval_us",
                  "main_render_us", "worker_render_us", "join_us", "service_gap_us", "service_us", "compare_us",
                  "transfer_ownership_us", "completion_observed_us"):
        values = [s[field] for s in samples]
        for suffix, value in (("p50", nearest_rank(values,50)), ("p95",nearest_rank(values,95)),
                              ("p99",nearest_rank(values,99)), ("max",max(values))):
            result[f"{field}_{suffix}"] = value
    if end.get("cpu_sampler"):
        a, b = end["cpu_begin"], end["cpu_end"]
        if any(not isinstance(v,list) or len(v)!=4 or any(type(n) is not int or not 0<=n<=0xffffffff for n in v) for v in (a,b)):
            raise ValueError("Malformed CPU tick counters")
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
    rows, windows = [], []
    for entry in capture["windows"]:
        path = (folder/entry["file"]).resolve()
        if not path.is_relative_to(folder): raise ValueError("Invalid capture file path")
        if hashlib.sha256(path.read_bytes()).hexdigest() != entry["sha256"]: raise ValueError("Capture checksum mismatch")
        window = json.loads(path.read_text())
        rows.append(summarize(window)); windows.append(window)
    summary = {"schema":1,"evidence":"physical-firmware-capture", "capture_status":capture["status"],
               "source":capture["source_expected"],"complete_windows":len(rows),"windows":rows,
               "lifecycle":lifecycle_summary(windows),
               "limits":["Software present completion is not panel scanout or contact-to-photon latency.",
                         "Main and worker render times overlap; phase totals must not be added indiscriminately.",
                         "Transfer ownership includes queued and in-flight time until a wait observes release; it overlaps rasterization.",
                         "Pixel counts describe accepted driver submissions, not optically verified panel output.",
                         "CPU occupancy is tick-sampled task attribution, not cycle-exact utilization.",
                         "Warmup, fixed-step-per-present timing and serial dump are separate intervals."]}
    (folder/"summary.json").write_text(json.dumps(summary,indent=2)+"\n")
    if rows:
        keys = list(dict.fromkeys(key for row in rows for key in row))
        with (folder/"summary.csv").open("w",newline="") as f:
            writer=csv.DictWriter(f,fieldnames=keys);writer.writeheader();writer.writerows(rows)
    print(json.dumps({"capture_status":capture["status"],"complete_windows":len(rows),"summary":str(folder/"summary.json")}))

if __name__ == "__main__": main()
