#!/usr/bin/env python3
"""Replay the physical evaluator's kernel contract against native target-source output."""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path

import evaluate


def validate_transcript(transcript: dict) -> dict:
    if (transcript.get("status") != "PASS" or transcript.get("physical") != "NOT-RUN"
            or transcript.get("mode") != "normal"
            or transcript.get("evidence") != "actual main/board/telemetry/display source under synthetic hardware boundaries"):
        raise ValueError("Expected the explicitly synthetic normal firmware-source transcript")
    identity = current = pending_restore = None
    passed = failed = restored = 0
    records = transcript.get("records")
    if not isinstance(records, list):
        raise ValueError("Firmware transcript has no records")
    for record in records:
        kind = record.get("type")
        if kind == "status":
            identity = record
        elif kind == "kernels_begin":
            if current is not None or pending_restore is not None or identity is None:
                raise ValueError("Overlapping or unidentified kernel cohort")
            current = {"identity": identity, "begin": record, "checks": [], "results": [], "samples": []}
        elif kind in ("kernel_check", "kernel_result", "kernel_sample"):
            if current is None:
                raise ValueError("Kernel observation outside a declared cohort")
            current[{"kernel_check": "checks", "kernel_result": "results", "kernel_sample": "samples"}[kind]].append(record)
        elif kind == "kernels_end":
            if current is None:
                raise ValueError("Kernel end without begin")
            current["end"] = record
            if record.get("pass") is True:
                evaluate.validate_kernels(current, current["begin"]["repetitions"])
                passed += 1
            else:
                failed += 1
            if record.get("request_id") != current["begin"].get("request_id"):
                raise ValueError("Kernel end request identity mismatch")
            pending_restore = record["request_id"]
            current = None
        elif kind == "kernels_restore":
            if pending_restore is None or record.get("request_id") != pending_restore or record.get("pass") is not True:
                raise ValueError("Missing or failed correlated scene restoration")
            pending_restore = None
            restored += 1
    if current is not None or pending_restore is not None or passed < 1:
        raise ValueError("Incomplete transcript or no qualified kernel cohort")
    return {"schema": 1, "evidence": "native-target-source-to-evaluator-contract", "pass": True,
            "kernel_cohorts_validated": passed, "failed_cohorts_retained": failed, "restorations": restored,
            "cases_per_cohort": len(evaluate.KERNEL_CASES), "gates_per_cohort": len(evaluate.KERNEL_CHECKS),
            "physical_cyd": "NOT-RUN", "clock": "synthetic; no performance interpretation"}


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("transcript", type=Path)
    args = parser.parse_args()
    data = args.transcript.read_bytes()
    result = validate_transcript(json.loads(data, parse_constant=evaluate.reject_json_constant))
    result["transcript_sha256"] = hashlib.sha256(data).hexdigest()
    result["validator_sha256"] = hashlib.sha256(Path(evaluate.__file__).read_bytes()).hexdigest()
    result["replay_tool_sha256"] = hashlib.sha256(Path(__file__).read_bytes()).hexdigest()
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
