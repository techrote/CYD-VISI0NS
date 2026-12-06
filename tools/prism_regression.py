#!/usr/bin/env python3
"""Exact-frame comparison of the pre-expansion Prism catalogue on two builds."""
import argparse
import csv
import hashlib
import json
import subprocess
import tempfile
from pathlib import Path

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--reference", required=True, type=Path)
    ap.add_argument("--candidate", required=True, type=Path)
    ap.add_argument("--reference-sha", required=True)
    ap.add_argument("--candidate-sha", required=True)
    ap.add_argument("--out", required=True, type=Path)
    args = ap.parse_args()
    reference, candidate = args.reference.resolve(), args.candidate.resolve()
    def invoke(exe, *cmd):
        return json.loads(subprocess.run([str(exe), *map(str, cmd)], check=True, capture_output=True, text=True).stdout)
    old, new = invoke(reference, "list"), invoke(candidate, "list")
    for catalog, expected in ((old, args.reference_sha), (new, args.candidate_sha)):
        source = catalog["source"]
        if len(source) < 12 or not expected.startswith(source) or catalog["source_dirty"]:
            raise RuntimeError("unexpected source identity")
    before = [s for s in old["scenes"] if s["id"].startswith("prism-")]
    after = [s for s in new["scenes"] if s["id"].startswith("prism-")]
    if len(before) != 19 or len(after) != 23 or [s["id"] for s in before] != [s["id"] for s in after[:19]]:
        raise RuntimeError("unexpected catalogue or registry order")
    for a, b in zip(before, after):
        if any(a[k] != b[k] for k in ("id", "seed", "presets")):
            raise RuntimeError("existing metadata changed")
    results = []
    with tempfile.TemporaryDirectory(prefix="prism-regression-") as td:
        for scene in before:
            for preset in range(3):
                for x, y in ((0.5, 0.5), (1.0, 0.0)):
                    cohorts = []
                    for index, (exe, catalog) in enumerate(((reference, old), (candidate, new))):
                        path = Path(td) / f"cohort-{index}.csv"
                        receipt = invoke(exe, "benchmark", "--scene", scene["id"], "--preset", preset,
                                         "--palette", 2, "--seed", scene["seed"], "--x", x, "--y", y,
                                         "--compute", 0, "--samples", 96, "--warmup", 30, "--out", path)
                        if receipt["source"] != catalog["source"] or receipt["source_dirty"]:
                            raise RuntimeError("benchmark source mismatch")
                        with path.open(newline="") as f:
                            rows = list(csv.DictReader(f))
                        if len(rows) != 96 or any(row["source"] != catalog["source"] for row in rows):
                            raise RuntimeError("incomplete or mismatched benchmark")
                        hashes = [row["frame_hash"] for row in rows]
                        if not all(hashes):
                            raise RuntimeError("missing frame hash")
                        cohorts.append(hashes)
                    equal = cohorts[0] == cohorts[1]
                    results.append({"scene": scene["id"], "preset": preset, "x": x, "y": y,
                                    "frames": 96, "equal": equal,
                                    "reference_digest": hashlib.sha256("\n".join(cohorts[0]).encode()).hexdigest(),
                                    "candidate_digest": hashlib.sha256("\n".join(cohorts[1]).encode()).hexdigest()})
                    print(f"{'PASS' if equal else 'FAIL'} {scene['id']}:{preset} x={x} y={y}", flush=True)
    report = {"reference": args.reference_sha, "candidate": args.candidate_sha,
              "cohorts": results, "frame_pairs": sum(r["frames"] for r in results),
              "passed": all(r["equal"] for r in results)}
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    if len(results) != 114 or not report["passed"]:
        raise RuntimeError("Prism regression failed")

if __name__ == "__main__":
    main()
