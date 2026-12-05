"""Fresh strict replay and independent arithmetic for CLOSED Amber captures.

No serial import or port operation. Never writes into the capture. Existing
output directories reject; run only after the operator declares it terminal.
"""
import argparse
from collections import defaultdict
import hashlib
import json
import math
from pathlib import Path
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[4]
RIG = ROOT / "experiments/voxel-worlds-003/evidence/amber003-physical-001"


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def rank(values, fraction):
    return sorted(values)[math.ceil(len(values) * fraction) - 1]


def metrics(samples):
    values = [sample["interval_us"] for sample in samples]
    return dict(samples=len(values), interval_p50_us=rank(values, .5),
                interval_p95_us=rank(values, .95), interval_p99_us=rank(values, .99),
                interval_max_us=max(values), median_fps=1e6 / rank(values, .5),
                average_fps=1e6 * len(values) / sum(values), peak_fps=1e6 / min(values),
                supplied_simulation_steps=sum(sample["steps"] for sample in samples),
                passes_12fps=sum(value <= 83333 for value in values),
                passes_28fps=sum(value <= 35714 for value in values),
                min_heap_free=min(sample["heap_free"] for sample in samples),
                min_largest_block=min(sample["largest_block"] for sample in samples))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--capture", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    capture, output = args.capture.resolve(), args.output.resolve()
    if output == capture or output.is_relative_to(capture):
        raise ValueError("Review output must stay outside the frozen capture")
    stored = json.loads((capture / "analysis.json").read_text(encoding="utf8"))
    if stored.get("outcome") != "TIMING_AND_NATIVE_EVIDENCE_VALID":
        raise ValueError("Terminal strict raw/native analysis is required")
    before = {name: digest(capture / name) for name in
              ("results.json", "uart.jsonl", "analysis.json", "groups.csv", "comparisons.csv", "trace_counters.csv")
              if (capture / name).exists()}
    data = json.loads((capture / "results.json").read_text(encoding="utf8"))
    profile = data["profile"]
    if profile not in ("fixed", "trace") or len(data["cohorts"]) != 24:
        raise ValueError("Complete 24-cohort Amber profile required")
    if stored["results_sha256"] != before["results.json"] or stored["uart_sha256"] != before["uart.jsonl"]:
        raise ValueError("Stored raw/result binding changed")
    output.mkdir(parents=True, exist_ok=False)
    command = [sys.executable, str(RIG / "analyze.py"), "--capture", str(capture),
               "--package", stored["package"]["path"],
               "--install-receipt", stored["installation"]["path"],
               "--oracle-manifest", stored["native_oracles"]["path"],
               "--output", str(output / "strict-replay")]
    result = subprocess.run(command, cwd=ROOT, text=True, capture_output=True, encoding="utf8")
    (output / "strict-console.txt").write_text(result.stdout + result.stderr, encoding="utf8")
    if result.returncode:
        raise ValueError("Fresh strict analyzer rejected: " + result.stderr)
    fresh = json.loads((output / "strict-replay/analysis.json").read_text(encoding="utf8"))
    if fresh != stored:
        raise ValueError("Fresh strict analysis does not reproduce retained result")
    groups, cohorts = defaultdict(list), defaultdict(list)
    for cohort in data["cohorts"]:
        case = cohort["case"]
        key = (case["trial_variant"], case["arm"], case["bench_steps"], case["cap_fps"])
        groups[key].extend(cohort["samples"])
        cohorts[(key[0], key[2], key[3])].append(cohort)
        if profile == "trace":
            actual = cohort["end"]["app_step_end"] - cohort["end"]["app_step_collect_begin"]
            if actual != sum(sample["steps"] for sample in cohort["samples"]):
                raise ValueError("Actual trace context accounting changed")
    rows = []
    for key, samples in sorted(groups.items()):
        trial, arm, steps, cap = key
        row = dict(trial_variant=trial, arm=arm, bench_steps=steps, cap_fps=cap, **metrics(samples))
        expected = next(group for group in stored["groups"] if all(group[name] == row[name]
                        for name in ("trial_variant", "arm", "bench_steps", "cap_fps")))
        for name, value in row.items():
            if expected[name] != value:
                raise ValueError("Independent statistic differs: " + name)
        row["step_histogram"] = {str(n): sum(s["steps"] == n for s in samples) for n in range(5)}
        rows.append(row)
    repeats = []
    for (trial, steps, cap), points in sorted(cohorts.items()):
        if [point["case"]["arm"] for point in points] != ["reference", "candidate", "candidate", "reference"]:
            raise ValueError("Actual ABBA order differs")
        for repeat, (ref, candidate) in enumerate(((points[0], points[1]), (points[3], points[2]))):
            a, b = metrics(ref["samples"]), metrics(candidate["samples"])
            repeats.append(dict(trial_variant=trial, bench_steps=steps, cap_fps=cap, repeat=repeat,
                                reference=a, candidate=b,
                                p50_reduction_percent=100 * (1 - b["interval_p50_us"] / a["interval_p50_us"])))
    if len(rows) != 12 or len(repeats) != 12:
        raise ValueError("Unexpected group or paired-repeat count")
    after = {name: digest(capture / name) for name in before}
    if after != before:
        raise ValueError("Frozen capture changed during review")
    receipt = dict(status="PASS", scope="Independent closed-capture strict replay/arithmetic; no ports or optical result",
                   profile=profile, package=stored["package"], cohorts=24, samples=2304,
                   groups=rows, paired_repeats=repeats,
                   supplied_steps=sum(row["supplied_simulation_steps"] for row in rows),
                   passes_12fps=sum(row["passes_12fps"] for row in rows),
                   passes_28fps=sum(row["passes_28fps"] for row in rows),
                   command=command, original_files_unchanged_sha256=before,
                   reviewer_sha256=digest(Path(__file__)),
                   analyzer_sha256=digest(RIG / "analyze.py"), rig_sha256=digest(RIG / "amber_rig.py"))
    (output / "review.json").write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf8")
    print(json.dumps({key: value for key, value in receipt.items() if key not in
                      ("groups", "paired_repeats", "command", "original_files_unchanged_sha256")}, indent=2))


if __name__ == "__main__":
    main()
