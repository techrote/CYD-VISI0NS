"""Create an immutable timestamped analysis snapshot with pinned inputs."""
from __future__ import annotations

import argparse
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import shutil

HERE = Path(__file__).resolve().parent
EVIDENCE = HERE.parents[1]
ROOT = EVIDENCE.parents[3]


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def load(path: Path) -> dict:
    return json.loads(path.read_text(encoding="utf-8"))


def record(path: Path) -> dict:
    path = path.resolve()
    stat = path.stat()
    return dict(path=str(path), sha256=sha256(path), bytes=stat.st_size, mtime_ns=stat.st_mtime_ns)


def saved_path(name: str) -> Path:
    path = Path(name)
    return path.resolve() if path.is_absolute() else (ROOT / path).resolve()


def create(snapshot_label: str) -> Path:
    manifest_path = HERE / "runs.json"
    aggregate_path = HERE / "aggregate-current.json"
    manifest = load(manifest_path)
    report = load(aggregate_path)
    now = datetime.now(timezone.utc)
    stamp = now.strftime("%Y%m%dT%H%M%SZ")
    snapshots = HERE / "snapshots"
    snapshots.mkdir(exist_ok=True)
    destination = snapshots / f"{snapshot_label}-{stamp}"
    destination.mkdir(exist_ok=False)

    frozen_by_run = {}
    run_files = {}
    for entry in manifest["runs"]:
        run_dir = (HERE / entry["path"]).resolve()
        result_path = run_dir / "results.json"
        uart_path = run_dir / "uart.jsonl"
        result = load(result_path)
        frozen = result["prelaunch_host_freeze"]
        actual_frozen = {}
        for key, expected in frozen.items():
            path = saved_path(key)
            current = record(path)
            observed = dict(sha256=current["sha256"], mtime_ns=current["mtime_ns"], bytes=current["bytes"])
            if observed != expected:
                raise ValueError(f"capture input changed since {entry['run_id']}: {key}")
            actual_frozen[key] = observed
        frozen_by_run[entry["run_id"]] = actual_frozen
        run_files[entry["run_id"]] = dict(
            phase=entry["phase"], profile=result["profile"]["profile"], mode=result["mode"],
            results=record(result_path), uart=record(uart_path),
            prelaunch_freeze_path_count=len(frozen),
            prelaunch_freeze_sha256=hashlib.sha256(
                json.dumps(frozen, sort_keys=True, separators=(",", ":")).encode("utf-8")).hexdigest(),
        )

    analysis_files = {
        "aggregation_script": HERE / "aggregate.py",
        "report_renderer": HERE / "render_report.py",
        "independent_replay": HERE / "aggregate-replay-final.json",
        "run_manifest": manifest_path,
        "analysis_readme": HERE / "README.md",
        "final_report": HERE / "final-report.md",
        "cohort_csv": HERE / "cohort-summary.csv",
        "matrix_chart_png": HERE / "paired-intervals.png",
        "matrix_chart_svg": HERE / "paired-intervals.svg",
        "capture_validator": EVIDENCE / "capture.py",
        "source_publication_record": EVIDENCE / "source-publication-001.json",
        "native_oracle_manifest": EVIDENCE / "native-oracles-001/manifest.json",
        "native_commands": EVIDENCE / "native-oracles-001/native-commands.jsonl",
        "native_executable": Path(r"C:\cyd-diviner\_radiance-exact-hotpath-20261208-001\out\radiance-exact-hotpath-001\native-final-fingerprint\Release\visions.exe"),
        "baseline_package_manifest": EVIDENCE / "packages/baseline/manifest.json",
        "baseline_package_image": EVIDENCE / "packages/baseline/firmware/firmware.bin",
        "combined_package_manifest": EVIDENCE / "packages/combined/manifest.json",
        "combined_package_image": EVIDENCE / "packages/combined/firmware/firmware.bin",
        "source_archive": EVIDENCE / "candidate-source/source-0b630a1f5b36.zip",
        "source_patch": EVIDENCE / "candidate-source/patch-244194ff-to-0b630a1f5b36.patch",
        "build_capsule": EVIDENCE / "candidate-source/build-capsule.json",
        "native_generation_script": EVIDENCE / "generate_oracles.py",
        "a1_receipt_fixture": EVIDENCE / "installer-return-001/receipts/baseline-a1-001/receipt.json",
    }
    for run_id, frozen in frozen_by_run.items():
        for key, item in frozen.items():
            analysis_files.setdefault("capture_input:" + run_id + ":" + key, saved_path(key))
    for row in load(analysis_files["native_oracle_manifest"])["records"]:
        analysis_files["native_preview:" + row["png"]] = EVIDENCE / "native-oracles-001" / row["png"]
        analysis_files["native_rgb565:" + row["rgb565le"]] = EVIDENCE / "native-oracles-001" / row["rgb565le"]
    analysis_hashes = {label: record(path) for label, path in analysis_files.items()}

    artifacts = destination / "artifacts"
    artifacts.mkdir()
    copies = {}
    for copy_name, source in (
            ("aggregate-current.json", aggregate_path),
            ("aggregate-replay-final.json", HERE / "aggregate-replay-final.json"),
            ("runs.json", manifest_path),
            ("aggregate.py", HERE / "aggregate.py"),
            ("render_report.py", HERE / "render_report.py"),
            ("snapshot_aggregate.py", Path(__file__).resolve()),
            ("README.md", HERE / "README.md"),
            ("final-report.md", HERE / "final-report.md"),
            ("cohort-summary.csv", HERE / "cohort-summary.csv"),
            ("paired-intervals.png", HERE / "paired-intervals.png"),
            ("paired-intervals.svg", HERE / "paired-intervals.svg"),
            ("capture.py", EVIDENCE / "capture.py")):
        target = artifacts / copy_name
        shutil.copyfile(source, target)
        copies[copy_name] = record(target)

    snapshot = dict(
        schema=1, outcome="PASS_IMMUTABLE_ANALYSIS_SNAPSHOT", label=snapshot_label,
        created_utc=now.isoformat(),
        scope="Pinned final A1/B1/B2/A2 ABBA analysis, paired report, CSV, charts, closed run inputs and exact capture-time frozen input maps; no hardware access",
        aggregate_outcome=report["outcome"], observed_abba_phases=report["observed_abba_phases"],
        abba_complete=report["abba_complete"], deadline_budgets=report["deadline_budgets"],
        deadline_summary=report["deadline_summary"],
        run_count=len(run_files), cohort_count=len(report["per_cohort"]),
        analysis_input_hashes=analysis_hashes, run_evidence=run_files,
        complete_prelaunch_host_freezes=frozen_by_run, snapshot_copies=copies,
        aggregate_report_sha256=sha256(aggregate_path), run_manifest_sha256=sha256(manifest_path),
        aggregation_script_sha256=sha256(HERE / "aggregate.py"),
    )
    manifest_out = destination / "snapshot-manifest.json"
    manifest_out.write_text(json.dumps(snapshot, indent=2) + "\n", encoding="utf-8", newline="\n")
    return destination


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--label", required=True, help="snapshot label, e.g. a1-b1-partial")
    args = parser.parse_args()
    if not args.label or any(char not in "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_" for char in args.label):
        raise ValueError("label may contain only letters, numbers, dash and underscore")
    path = create(args.label)
    print(path)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
