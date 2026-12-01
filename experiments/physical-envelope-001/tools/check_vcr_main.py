"""Run actual main.cpp's native API model and strictly validate its transcript.

All times and heap counters in this fixture are synthetic/host observations.
It cannot be passed off as a physical capture or used to claim ESP32 throughput.
"""
import argparse
from collections import Counter
import hashlib
import itertools
import json
from pathlib import Path
import subprocess

import vcr_report

HEADER = ("HOST_MODEL,scope=actual_main_cpp_native_API_model,physical=NOT-RUN,"
          "timing=host_plus_synthetic_yield,heap=synthetic")
COUNTS = "commands=107,exact_frames=72,composite_frames=252,negative_cases=4,physical=NOT-RUN"
PASS = "PASS,vcr-main-model," + COUNTS


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def validate_transcript(path, native_log=None):
    raw = path.read_bytes()
    lines = raw.decode("utf-8", "strict").splitlines()
    require(bool(lines) and lines[0] == HEADER, "Explicit host model scope missing")
    require(lines[-1] == "HOST_MODEL_PASS," + COUNTS, "Native model coverage differs")
    require(sum(x.startswith("HOST_MODEL_PASS,") for x in lines) == 1, "Duplicate completion")
    # Four deliberately failed commands are exercised but omitted from valid cohorts.
    require(sum(x.startswith("HOST_COMMAND,") for x in lines) == 103, "Command coverage differs")
    require(not any(x.startswith(("ERROR,", "FAIL,")) or "runtime error:" in x
                    for x in lines), "Unexpected error in successful fixture")
    cohorts = vcr_report.blocks(lines)
    require(Counter(name for name, _ in cohorts) ==
            Counter(VCRCHECK=24, VCRFRAMES=8, VCRCOMPUTE=8), "Incomplete command cohorts")
    seen = Counter()
    controls = {}
    samples = 0
    for name, block in cohorts:
        item = vcr_report.validate_vcr_records(name, block)
        ctx = item["context"]
        key = name, ctx["variant"], int(ctx["mode"]), int(ctx["rows"])
        seen[key] += 1
        for (preset, _), (frame, digest) in item["hashes"].items():
            control = ctx["variant"], preset, frame
            require(controls.get(control, digest) == digest,
                    "Hash differs across mode, strip height or command")
            controls[control] = digest
        samples += sum(len(values) for (tag, _, _), values in item["samples"].items()
                       if tag == "VTT")
    expected = Counter()
    for variant, mode in itertools.product(vcr_report.VARIANTS, (2, 3)):
        for rows in (4, 8, 16):
            expected["VCRCHECK", variant, mode, rows] = 1
        for name in ("VCRFRAMES", "VCRCOMPUTE"):
            expected[name, variant, mode, 8] = 1
    require(seen == expected, "Duplicate or missing variant/mode/rows cohort")
    require(samples == 5760, "Sample frame coverage differs")
    require(set(controls) ==
            set(itertools.product(vcr_report.VARIANTS, range(3), (17, 56, 99, 142))),
            "Control frame coverage differs")
    for preset, frame in itertools.product(range(3), (17, 56, 99, 142)):
        require(controls["reference", preset, frame] == controls["exact", preset, frame],
                "Exact/reference control mismatch")
    for preset, digest in enumerate(("3db6142e", "e8d39a2e", "6418ae66")):
        require(controls["reference", preset, 17] == digest, "Frozen predecessor control changed")
    native_sha = None
    if native_log is not None:
        oracle, native_sha = vcr_report.native_hashes(native_log)
        for key, digest in controls.items():
            require(oracle[key] == digest, "Actual-main/native oracle mismatch: " + repr(key))
    return dict(classification="native actual-main API model; not physical measurements",
                physical="NOT-RUN", blocks=40, check_cohorts=24, frame_cohorts=8,
                compute_cohorts=8, sample_frames=samples, independent_oil_frames=72,
                independent_composite_frames=252, negative_cases=4,
                transcript_sha256=hashlib.sha256(raw).hexdigest(),
                native_oracle_sha256=native_sha,
                production_parser_sha256=hashlib.sha256(Path(vcr_report.__file__).read_bytes()).hexdigest())


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--exe", type=Path, required=True)
    p.add_argument("--transcript", type=Path, required=True)
    p.add_argument("--native-log", type=Path)
    p.add_argument("--summary", type=Path)
    p.add_argument("--timeout", type=int, default=300)
    a = p.parse_args()
    require(a.timeout > 0, "Timeout must be positive")
    a.transcript.parent.mkdir(parents=True, exist_ok=True)
    result = subprocess.run([str(a.exe.resolve()), str(a.transcript.resolve())],
                            text=True, capture_output=True, timeout=a.timeout, check=False)
    if result.returncode or result.stdout.strip() != PASS or result.stderr:
        raise RuntimeError("Native model failed:\n" + result.stdout + result.stderr)
    report = validate_transcript(a.transcript, a.native_log)
    report["executable_sha256"] = hashlib.sha256(a.exe.read_bytes()).hexdigest()
    output = a.summary or a.transcript.with_suffix(".validation.json")
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print("PASS,vcr-main-protocol,blocks=40,checks=24,frames=8,compute=8,"
          "samples=5760,composite_frames=252,physical=NOT-RUN")


if __name__ == "__main__":
    main()
