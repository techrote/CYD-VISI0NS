"""Audit retained UART against captured cohorts, then report physical intervals."""
from __future__ import annotations
import argparse
from collections import defaultdict
import csv
import json
import math
from pathlib import Path
import campaign

KEYS = ("scene", "preset", "palette", "transport", "parallel", "compute", "pipeline", "param_x", "param_y", "horizon_row", "repeat")

def key(case):
    return tuple(case[k] for k in KEYS)

def rank(values, fraction):
    ordered = sorted(values)
    return ordered[max(0, math.ceil(len(ordered) * fraction) - 1)]

def raw_cohorts(path):
    """Validate raw sequence, including no TX/error/reset/noise in a timed window."""
    active, pending, completed = None, bytearray(), {}
    for row in (json.loads(line) for line in Path(path).read_text(encoding="ascii").splitlines()):
        if row["direction"] == "tx":
            if active is not None:
                raise ValueError("raw UART contains TX during a timed window")
            continue
        if row["direction"] != "rx":
            raise ValueError("unknown UART direction")
        pending.extend(bytes.fromhex(row["hex"]))
        while b"\n" in pending:
            line, _, rest = pending.partition(b"\n")
            pending[:] = rest
            line = line.strip()
            if not line:
                continue
            try:
                event = json.loads(line)
                if not isinstance(event, dict):
                    raise ValueError("non-object event")
            except (json.JSONDecodeError, UnicodeDecodeError, ValueError):
                if active is not None:
                    raise ValueError("malformed/non-JSON row inside raw timed window")
                continue
            kind, rid = event.get("type"), event.get("request_id")
            if kind == "bench_begin":
                if active is not None or rid in completed:
                    raise ValueError("nested or duplicate raw bench_begin")
                active = {"begin": event, "samples": []}
            elif kind in ("sample", "bench_end"):
                if active is None or rid != active["begin"]["request_id"]:
                    raise ValueError("raw timed event outside matching window")
                if kind == "sample":
                    active["samples"].append(event)
                else:
                    active["end"] = event
                    completed[rid] = active
                    active = None
            elif active is not None:
                raise ValueError(f"unexpected raw event during bench: {kind}")
    if active is not None:
        raise ValueError("raw UART ends with active benchmark")
    return completed

def summarize(samples):
    intervals = [s["interval_us"] for s in samples]
    return {"samples": len(samples), "interval_p50_us": rank(intervals, .50),
            "interval_p95_us": rank(intervals, .95), "interval_p99_us": rank(intervals, .99),
            "interval_max_us": max(intervals), "median_fps": 1000000 / rank(intervals, .50),
            "average_fps": 1000000 * len(intervals) / sum(intervals), "peak_fps": 1000000 / min(intervals),
            "passes_12fps": sum(v <= 83333 for v in intervals), "passes_28fps": sum(v <= 35714 for v in intervals),
            "min_heap_free": min(s["heap_free"] for s in samples), "min_largest_block": min(s["largest_block"] for s in samples),
            **{f + "_p50": rank([s[f] for s in samples], .5) for f in campaign.METRICS[1:]}}

def audit(data, package, raw, expected_plan=None):
    if data.get("outcome") != "MEASURED" or data.get("invalid_attempts"):
        raise ValueError("campaign not fully measured, or contains invalid attempts")
    if data.get("rig_package") != package:
        raise ValueError("captured package differs from supplied verified package")
    if data.get("firmware_sha256") != package["image_sha256"] or data.get("source_tree_sha256") != package["source_tree_sha256"]:
        raise ValueError("capture image/source mismatch")
    for field in ("initial_status", "final_status"):
        campaign.verify_identity(data[field], package)
    expected = [key(c) for c in data["rig_plan"]]
    if expected_plan is not None and set(expected) != {key(c) for c in expected_plan}:
        raise ValueError("retained plan differs from complete requested profile")
    if len(set(expected)) != len(expected):
        raise ValueError("duplicate cases in retained plan")
    seen, requests, groups, hashes = set(), set(), defaultdict(list), defaultdict(list)
    for c in data["cohorts"]:
        campaign.validate_cohort(c, package)
        k, rid = key(c["case"]), c["begin"]["request_id"]
        if k in seen or k not in expected or rid in requests:
            raise ValueError("duplicate/unplanned cohort or request")
        seen.add(k)
        requests.add(rid)
        if raw.get(rid) != {f: c[f] for f in ("begin", "samples", "end")}:
            raise ValueError(f"saved cohort differs from raw UART: {rid}")
        groups[k[:-1]].extend(c["samples"])
        scene = c["case"]["scene"]
        canonical = "stormglass-v2l" if scene.startswith("stormglass-v2l") else "stormglass-v2n" if scene.startswith("stormglass-v2n") else scene
        hk = (canonical, c["case"]["preset"], c["case"]["palette"], c["case"]["param_x"], c["case"]["param_y"], c["case"]["horizon_row"])
        hashes[hk].append((c["begin"]["seed"], c["end"]["frame_hash"], c["end"]["state_hash"]))
    if seen != set(expected) or requests != set(raw):
        raise ValueError("missing matrix cohorts or extra raw benchmarks")
    if any(len(set(values)) != 1 for values in hashes.values()):
        raise ValueError("paired seed/frame/state hashes disagree across modes/repeats/aliases")
    rows = [{**dict(zip(KEYS[:-1], k)), **summarize(samples)} for k, samples in sorted(groups.items())]
    return {"outcome": "TIMING_EVIDENCE_VALID", "cohorts": len(seen),
            "scope": "UART render/submit/transfer intervals; no LCD GRAM, optical cadence or owner acceptance",
            "hash_groups_matching": len(hashes), "pooled": summarize([s for c in data["cohorts"] for s in c["samples"]]), "groups": rows}

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--capture", type=Path, required=True)
    p.add_argument("--package", type=Path, required=True)
    p.add_argument("--install-receipt", type=Path, required=True)
    args = p.parse_args()
    package = campaign.load_package(args.package)
    installation = campaign.verify_install(args.install_receipt, package)
    data = json.loads((args.capture / "results.json").read_text(encoding="utf-8"))
    if data.get("rig_installation") != installation:
        raise ValueError("analysis install receipt differs from capture receipt")
    expected_plan = campaign.make_plan(data["rig_profile"], data["repetitions_per_configuration"])
    result = audit(data, package, raw_cohorts(args.capture / "uart.jsonl"), expected_plan)
    result.update({"package": package, "installation": installation,
                   "results_sha256": campaign.digest(args.capture / "results.json"), "uart_sha256": campaign.digest(args.capture / "uart.jsonl")})
    (args.capture / "analysis.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    with (args.capture / "groups.csv").open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=list(result["groups"][0]))
        writer.writeheader()
        writer.writerows(result["groups"])
    print(json.dumps({k: v for k, v in result.items() if k != "groups"}, indent=2))

if __name__ == "__main__":
    main()
