"""Independent arithmetic/input receipt for completed DMA ABBA evidence; no UART."""
from collections import defaultdict
import hashlib
import json
from math import ceil
from pathlib import Path

LAB = Path(__file__).resolve().parents[1]
ROOT = LAB.parents[2]
RIG = ROOT / "experiments/voxel-worlds-003/evidence/dma-prepare-physical-001"
CAPTURE = RIG / "abba-001"

def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()
def rank(values, fraction=.5):
    values = sorted(values)
    return values[max(0, ceil(len(values) * fraction) - 1)]

def main():
    data = json.loads((CAPTURE / "results.json").read_text())
    analysis = json.loads((CAPTURE / "analysis.json").read_text())
    assert data["outcome"] == "MEASURED" and not data["invalid_attempts"]
    assert analysis["outcome"] == "TIMING_AND_NATIVE_EVIDENCE_VALID"
    assert len(data["cohorts"]) == analysis["cohorts"] == 24
    assert sum(len(c["samples"]) for c in data["cohorts"]) == analysis["samples"] == 2304
    native = analysis["native_audit"]
    assert native["outcome"] == "HOST_TARGET_SOFTWARE_HASHES_MATCH" and native["cohorts"] == 24
    assert len(native["matches"]) == 24 and all(row["matches_host"] for row in native["matches"])
    groups, repeats = defaultdict(list), defaultdict(dict)
    for offset in range(0, 24, 4):
        assert [c["case"]["prepare_before_wait"] for c in data["cohorts"][offset:offset+4]] == [False, True, True, False]
    for cohort in data["cohorts"]:
        case = cohort["case"]
        assert len(cohort["samples"]) == 96 and all(s["steps"] == 1 for s in cohort["samples"])
        key = case["scene"], case["transport"], case["prepare_before_wait"]
        groups[key].extend(cohort["samples"])
        repeats[key[:2]][case["prepare_before_wait"], case["repeat"]] = rank([s["interval_us"] for s in cohort["samples"]])
    assert len(groups) == 12 and all(len(samples) == 192 for samples in groups.values())
    phase_fields = ("sim_us", "raster_us", "prepare_us", "submit_us", "wait_us", "present_us", "transfer_ownership_us")
    checked = []
    for row in analysis["groups"]:
        key = row["scene"], row["transport"], row["prepare_before_wait"]
        samples = groups[key]
        for label, fraction in (("p50", .5), ("p95", .95), ("p99", .99)):
            assert rank([s["interval_us"] for s in samples], fraction) == row["interval_"+label+"_us"]
        assert max(s["interval_us"] for s in samples) == row["interval_max_us"]
        assert min(s["heap_free"] for s in samples) == row["min_heap_free"]
        assert min(s["largest_block"] for s in samples) == row["min_largest_block"]
        for field in phase_fields:
            assert rank([s[field] for s in samples]) == row[field+"_p50"]
        checked.append({k:row[k] for k in ("scene", "transport", "prepare_before_wait", "interval_p50_us", "interval_p95_us", "interval_max_us", "min_heap_free", "min_largest_block", *[f+"_p50" for f in phase_fields])})
    paired = []
    for comparison in analysis["comparisons"]:
        key = comparison["scene"], comparison["transport"]
        off = rank([s["interval_us"] for s in groups[*key, False]])
        on = rank([s["interval_us"] for s in groups[*key, True]])
        assert comparison["interval_p50_off_us"] == off and comparison["interval_p50_on_us"] == on
        assert comparison["on_minus_off_p50_us"] == on-off
        assert abs(comparison["off_to_on_reduction_percent"] - 100*(1-on/off)) < 1e-12
        paired.append({**comparison, "repeat_on_minus_off_p50_us": [repeats[key][True, r] - repeats[key][False, r] for r in (0, 1)]})
    status = [c["configured_status"]["status"] for c in data["cohorts"]]
    stack = {field: sorted({s[field] for s in status}) for field in ("loop_stack_hwm_bytes", "worker_stack_hwm_bytes")}
    paths = [CAPTURE / name for name in ("results.json", "uart.jsonl", "analysis.json", "groups.csv", "comparisons.csv")]
    paths += [RIG / name for name in ("analyze_dma.py", "rig.py", "capture.py", "host-oracles-001/manifest.json", "installed-image-001/ota-app-only/manifest.json", "install-candidate-001/receipt.json")]
    payload = {"outcome": "PASS_INDEPENDENT_COMPLETED_EVIDENCE_ARITHMETIC_REVIEW", "cohorts":24,"timed_samples":2304,
        "native_final_matches":24,"group_samples":192,"comparisons":paired,"phase_groups":checked,
        "configured_stack_observations_bytes":stack,
        "minimum_heap_bytes":min(s["heap_free"] for samples in groups.values() for s in samples),
        "minimum_largest_block_bytes":min(s["largest_block"] for samples in groups.values() for s in samples),
        "scope":"Completed same-image UART timing plus final native software hash evidence; no independent hardware or panel observation",
        "inputs_sha256":{p.relative_to(ROOT).as_posix():sha(p) for p in paths}}
    (LAB / "evidence/physical-results-review-001.json").write_text(json.dumps(payload, indent=2)+"\n", encoding="utf8", newline="\n")
    for row in paired:
        print(row["scene"], row["transport"], row["interval_p50_off_us"], "->", row["interval_p50_on_us"], row["repeat_on_minus_off_p50_us"])
    print("PASS 24 cohorts/2304 samples; 12 independent group quantiles/phases/memory, six comparisons and 24 native matches")

if __name__ == "__main__": main()
