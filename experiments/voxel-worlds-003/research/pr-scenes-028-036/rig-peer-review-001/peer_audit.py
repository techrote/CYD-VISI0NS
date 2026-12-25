"""Independent offline replay for PR28/30–36 capture receipts.

This tool never creates a serial object and never writes to the live rig.
It reads a closed capture, replays the strict raw/capture/native audit, adds
strict integer checks for transport counters, and can save a review receipt.
"""
from __future__ import annotations

import argparse
import copy
from datetime import datetime, timezone
import json
import math
from pathlib import Path
import sys

EVIDENCE = Path(__file__).resolve().parents[3] / "evidence" / "pr-scenes-028-036-physical001"
ROOT = EVIDENCE.parents[3]
sys.path.insert(0, str(EVIDENCE))
import analyze
import pr_rig as rig

INTEGER_SAMPLE_FIELDS = (
    "generated_pixels", "transmitted_pixels", "submissions", "skipped_tiles",
)
INTEGER_END_FIELDS = (
    "samples", "external_commands", "telemetry_drops", "app_step_end",
)


def strict_types(data: dict) -> list[str]:
    """Validate fields that the shared rig compares numerically but not by type."""
    profile = data["profile"]
    checks = []
    for ci, cohort in enumerate(data["cohorts"]):
        for si, sample in enumerate(cohort["samples"]):
            for field in INTEGER_SAMPLE_FIELDS:
                if type(sample.get(field)) is not int:
                    raise ValueError(f"cohort {ci} sample {si}: {field} must be an integer")
        end = cohort["end"]
        for field in INTEGER_END_FIELDS:
            if type(end.get(field)) is not int:
                raise ValueError(f"cohort {ci} end: {field} must be an integer")
        if rig.protocol(profile) == "fixed":
            for field in ("steps_per_present", "bench_steps"):
                if type(end.get(field)) is not int:
                    raise ValueError(f"cohort {ci} end: {field} must be an integer")
        checks.append("sample counters: " + ", ".join(INTEGER_SAMPLE_FIELDS))
        checks.append("end counters: " + ", ".join(INTEGER_END_FIELDS))
        if rig.protocol(profile) == "fixed":
            checks.append("fixed end counts: steps_per_present, bench_steps")
    return sorted(set(checks))


def nearest_rank(values: list[int], fraction: float) -> int:
    return sorted(values)[max(0, math.ceil(len(values) * fraction) - 1)]


def independent_summary(cohort: dict) -> dict:
    samples = cohort["samples"]
    intervals = [row["interval_us"] for row in samples]
    return {
        "samples": len(samples),
        "interval_p50_us": nearest_rank(intervals, .50),
        "interval_p95_us": nearest_rank(intervals, .95),
        "interval_p99_us": nearest_rank(intervals, .99),
        "interval_max_us": max(intervals),
        "average_fps": 1_000_000 * len(intervals) / sum(intervals),
        "passes_12fps": sum(value <= 83_333 for value in intervals),
        "passes_20fps": sum(value <= 50_000 for value in intervals),
        "passes_24fps": sum(value <= 41_666 for value in intervals),
        "passes_30fps": sum(value <= 33_333 for value in intervals),
        "supplied_steps": sum(row["steps"] for row in samples),
    }


def verify_catalog_coverage() -> dict:
    presets = rig.CATALOG["presets"]
    by_scene: dict[str, list[int]] = {}
    by_pr: dict[int, list[dict]] = {}
    for row in presets:
        by_scene.setdefault(row["scene"], []).append(row["preset"])
        by_pr.setdefault(row["donor_pr"], []).append(row)
    if len(presets) != 72 or len(by_scene) != 24:
        raise ValueError("catalog must contain 24 scene families and 72 presets")
    if any(sorted(indices) != [0, 1, 2] for indices in by_scene.values()):
        raise ValueError("each scene family must cover presets 0, 1 and 2 exactly once")
    if sorted(by_pr) != [28, 30, 31, 32, 33, 34, 35, 36]:
        raise ValueError("catalog PR roster mismatch")
    if any(len(rows) != 9 or len({row["scene"] for row in rows}) != 3 for rows in by_pr.values()):
        raise ValueError("each of eight PRs must contribute three families/nine presets")
    plan = rig.plan("fixed")
    triples = {(row["scene"], row["preset"], row["donor_pr"]) for row in plan}
    expected = {(row["scene"], row["preset"], row["donor_pr"]) for row in presets}
    if len(plan) != 72 or triples != expected:
        raise ValueError("fixed plan does not cover the complete catalog exactly")
    return {
        "catalog_sha256": rig.digest(EVIDENCE / "catalog.json"),
        "families": len(by_scene),
        "presets": len(presets),
        "pr_counts": {str(pr): len(rows) for pr, rows in sorted(by_pr.items())},
        "presets_per_family": 3,
        "fixed_plan_cases": len(plan),
        "passed": True,
    }


def mutation_checks(cohort: dict, package: dict, profile: str) -> list[str]:
    """Prove the supplemental guard rejects non-integer counters, including bools."""
    cases = []
    for field, value in (
        ("generated_pixels", 76_800.0),
        ("transmitted_pixels", 76_800.0),
        ("submissions", 15.0),
        ("skipped_tiles", False),
    ):
        changed = copy.deepcopy(cohort)
        changed["samples"][0][field] = value
        try:
            rig.cohort(changed, package, profile)
        except ValueError:
            raise AssertionError(f"shared rig already rejected {field}={value!r}; expected a demonstrated type gap")
        try:
            strict_types({"profile": profile, "cohorts": [changed]})
        except ValueError:
            cases.append(f"shared-rig-accepts-{field}-noninteger-peer-guard-rejects")
        else:
            raise AssertionError(f"supplemental guard accepted {field}={value!r}")

    # Exercise fixed-profile end values that compare equal to ints in Python.
    if rig.protocol(profile) == "fixed":
        for field, value in (
            ("samples", 96.0),
            ("external_commands", False),
            ("telemetry_drops", False),
            ("app_step_end", 126.0),
            ("steps_per_present", 1.0),
            ("bench_steps", True),
        ):
            changed = copy.deepcopy(cohort)
            changed["end"][field] = value
            try:
                rig.cohort(changed, package, profile)
            except ValueError:
                raise AssertionError(f"shared rig already rejected end {field}={value!r}; expected a demonstrated type gap")
            try:
                strict_types({"profile": profile, "cohorts": [changed]})
            except ValueError:
                cases.append(f"shared-rig-accepts-end-{field}-noninteger-peer-guard-rejects")
            else:
                raise AssertionError(f"supplemental guard accepted end {field}={value!r}")
    return cases


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--profile", choices=("smoke", "fixed", "trace"), required=True)
    parser.add_argument("--capture", type=Path, required=True)
    parser.add_argument("--native-manifest", type=Path, required=True)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()

    package = rig.load_package(EVIDENCE / "candidate-image-001" / "ota-app-only")
    install = rig.core.verify_install(EVIDENCE / "install-candidate-001" / "receipt.json", package)
    data_path = args.capture.resolve() / "results.json"
    raw_path = args.capture.resolve() / "uart.jsonl"
    data = json.loads(data_path.read_text(encoding="utf-8"))
    if data.get("profile") != args.profile or not data.get("finished_utc"):
        raise ValueError("capture is open, incomplete, or has the wrong profile")
    if data.get("outcome") != ("CAPTURED_PENDING_NATIVE" if args.profile == "trace" else "MEASURED"):
        raise ValueError(f"capture outcome is not closed-valid: {data.get('outcome')!r}")
    if data.get("rig_installation") != install:
        raise ValueError("capture's retained install binding changed")
    native, index, native_record = rig.native_manifest(args.native_manifest, package)
    if native.get("profile") != rig.protocol(args.profile):
        raise ValueError("native manifest profile mismatch")

    raw = rig.raw_uart(raw_path, args.profile)
    coverage = verify_catalog_coverage()
    strict_checks = sorted(set(strict_types(data)))
    audited = analyze.audit(data, package, raw, index)
    groups = []
    mutation_results = set()
    for cohort, group in zip(data["cohorts"], audited["groups"]):
        summary = independent_summary(cohort)
        for field in (
            "samples", "interval_p50_us", "interval_p95_us", "interval_p99_us",
            "interval_max_us", "passes_12fps", "passes_20fps", "passes_24fps",
            "passes_30fps", "supplied_simulation_steps",
        ):
            output_field = "supplied_steps" if field == "supplied_simulation_steps" else field
            if group[field] != summary[output_field]:
                raise ValueError(f"independent summary mismatch: {field}")
        # Float calculation check uses a tight epsilon after reconstructing from samples.
        if not math.isclose(group["average_fps"], summary["average_fps"], rel_tol=1e-12):
            raise ValueError("independent average-FPS calculation mismatch")
        groups.append({
            "scene": cohort["case"]["scene"],
            "preset": cohort["case"]["preset"],
            "repeat": cohort["case"]["repeat"],
            "final_App_steps": cohort["final_App_steps"],
            **summary,
            "target_frame_hash": cohort["end"]["frame_hash"],
            "target_state_hash": cohort["end"]["state_hash"],
            "native_match": True,
        })
        if rig.protocol(args.profile) == "fixed":
            mutation_results.update(mutation_checks(cohort, package, args.profile))

    capture_tool_hashes = data.get("tool_sha256", {})
    current_tool_hashes = {
        "capture.py": rig.digest(EVIDENCE / "capture.py"),
        "pr_rig.py": rig.digest(EVIDENCE / "pr_rig.py"),
        "analyze.py": rig.digest(EVIDENCE / "analyze.py"),
    }
    recovery = ROOT / "experiments/voxel-worlds-003/research/pr-scenes-028-036/agent-c/smoke-runtime-recovery-001"
    recovered_hashes = {}
    if (recovery / "recovery.json").is_file():
        recovered = json.loads((recovery / "recovery.json").read_text(encoding="utf-8"))
        recovered_hashes = recovered.get("recovered_sha256", {})
    started = datetime.fromisoformat(data["started_utc"].replace("Z", "+00:00"))
    provenance = {}
    for name in ("capture.py", "pr_rig.py"):
        path = EVIDENCE / name
        file_mtime = datetime.fromtimestamp(path.stat().st_mtime, timezone.utc)
        relative = str(path.resolve().relative_to(ROOT)).replace("\\", "/")
        recorded = capture_tool_hashes.get(relative)
        provenance[name] = {
            "capture_finally_sha256": recorded,
            "current_sha256": current_tool_hashes[name],
            "recovered_pre_edit_sha256": recovered_hashes.get(name),
            "current_mtime_utc": file_mtime.isoformat(),
            "capture_started_utc": data["started_utc"],
            "current_file_mtime_after_capture_start": file_mtime > started,
            "finally_hash_matches_recovery": recorded is not None and recorded == recovered_hashes.get(name),
            "semantics": "capture.py records current path bytes in finally; when the file mtime is after started_utc, loaded-source identity is only inferred from process start and the archived pre-edit source.",
        }
    receipt = {
        "outcome": "PASS",
        "scope": "Offline raw UART structure, exact native frame/state comparison, independent interval summaries and supplemental integer typing; no serial access and no LCD GRAM/optical claim.",
        "profile": args.profile,
        "capture_path": str(args.capture.resolve()),
        "capture_results_sha256": rig.digest(data_path),
        "capture_uart_sha256": rig.digest(raw_path),
        "capture_finished_utc": data["finished_utc"],
        "package": package,
        "retained_install": install,
        "native_manifest": native_record,
        "catalog_coverage": coverage,
        "audit_outcome": audited["outcome"],
        "cohorts": audited["cohorts"],
        "samples": audited["samples"],
        "strict_type_checks": strict_checks,
        "strict_type_checked_cohorts": len(data["cohorts"]),
        "supplemental_mutations_rejected": sorted(mutation_results),
        "supplemental_mutation_cohorts": len(data["cohorts"]) if rig.protocol(args.profile) == "fixed" else 0,
        "capture_tool_hashes": capture_tool_hashes,
        "current_tool_hashes": current_tool_hashes,
        "source_provenance": provenance,
        "tool_hash_semantics": "finally-time path-byte hashes are not, by themselves, proof of module bytes loaded at process start.",
        "tool_hash_match": {
            "capture.py": capture_tool_hashes.get(str((EVIDENCE / "capture.py").resolve().relative_to(ROOT)).replace("\\", "/")) == current_tool_hashes["capture.py"],
            "pr_rig.py": capture_tool_hashes.get(str((EVIDENCE / "pr_rig.py").resolve().relative_to(ROOT)).replace("\\", "/")) == current_tool_hashes["pr_rig.py"],
        },
        "groups": groups,
        "analysis_scope": audited["scope"],
    }
    if args.output:
        output = args.output.resolve()
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8", newline="\n")
    print(json.dumps({
        "outcome": receipt["outcome"], "profile": args.profile,
        "cohorts": receipt["cohorts"], "samples": receipt["samples"],
        "catalog_coverage": coverage,
        "strict_type_checked_cohorts": receipt["strict_type_checked_cohorts"],
        "strict_type_checks": strict_checks,
        "supplemental_mutation_cohorts": receipt["supplemental_mutation_cohorts"],
        "supplemental_mutations_rejected": receipt["supplemental_mutations_rejected"],
        "tool_hash_match": receipt["tool_hash_match"],
        "source_provenance": provenance,
        "p50_us_min_max": [min(x["interval_p50_us"] for x in groups), max(x["interval_p50_us"] for x in groups)],
        "max_us_max": max(x["interval_max_us"] for x in groups),
        "groups_passing_all_12fps": sum(x["passes_12fps"] == 96 for x in groups),
        "groups_native_match": sum(x["native_match"] for x in groups),
        "analysis_scope": audited["scope"],
    }, indent=2))


if __name__ == "__main__":
    main()
