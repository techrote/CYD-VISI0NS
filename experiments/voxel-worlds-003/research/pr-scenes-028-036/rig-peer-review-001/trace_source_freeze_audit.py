"""Independently replay frozen-source bindings for the closed PR scene trace."""
from __future__ import annotations

from datetime import datetime, timezone
import hashlib
import importlib.util
import json
from pathlib import Path

REPO = Path(__file__).resolve().parents[5]
EVIDENCE = REPO / "experiments/voxel-worlds-003/evidence/pr-scenes-028-036-physical001"
TOOLS = EVIDENCE / "trace-072-001-tools"
RECEIPT_PATH = TOOLS / "receipt.json"


def sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def main() -> None:
    receipt = json.loads(RECEIPT_PATH.read_text(encoding="utf-8"))
    if receipt.get("outcome") != "CAPTURE_AND_SOURCE_FREEZE_PASS":
        raise ValueError("trace wrapper did not report source-freeze pass")
    if receipt.get("offline_plan_only") is not False:
        raise ValueError("expected a physical trace invocation, not plan-only")
    if receipt.get("child_exit_code") != 0 or receipt.get("changed_sources") != []:
        raise ValueError("child exit/source stability gate failed")
    if receipt.get("firmware_fingerprint_before") != receipt.get("firmware_fingerprint_after"):
        raise ValueError("firmware fingerprint changed during capture")

    recorded = receipt["files"]
    snapshot_root = TOOLS / "sources"
    actual_snapshot_names = {
        path.relative_to(snapshot_root).as_posix()
        for path in snapshot_root.rglob("*")
        if path.is_file()
    }
    if actual_snapshot_names != set(recorded):
        raise ValueError("snapshot file set differs from receipt inventory")

    file_checks = []
    for name, expected in sorted(recorded.items()):
        current_path = REPO / Path(name)
        snapshot_path = snapshot_root / Path(name)
        current_bytes = current_path.read_bytes()
        snapshot_bytes = snapshot_path.read_bytes()
        stat = current_path.stat()
        check = {
            "path": name,
            "bytes_recorded": expected["bytes"],
            "bytes_current": len(current_bytes),
            "sha256_recorded": expected["sha256"],
            "sha256_current": sha(current_bytes),
            "sha256_snapshot": sha(snapshot_bytes),
            "mtime_ns_recorded": expected["mtime_ns"],
            "mtime_ns_current": stat.st_mtime_ns,
            "matches_snapshot_and_receipt": (
                len(current_bytes) == expected["bytes"]
                and sha(current_bytes) == expected["sha256"]
                and sha(snapshot_bytes) == expected["sha256"]
                and stat.st_mtime_ns == expected["mtime_ns"]
            ),
        }
        if not check["matches_snapshot_and_receipt"]:
            raise ValueError(f"source freeze mismatch: {name}")
        file_checks.append(check)

    child_log = TOOLS / "child-output.log"
    child_bytes = child_log.read_bytes()
    child_text = child_bytes.decode("utf-8")
    if sha(child_bytes) != receipt.get("child_output_sha256"):
        raise ValueError("child log hash mismatch")
    completed = [line for line in child_text.splitlines() if line.startswith("[") and "/72]" in line]
    if len(completed) != 72 or "[72/72]" not in completed[-1]:
        raise ValueError("child transcript does not show all 72 trace cases")

    sys_path = REPO / "tools/source_tree_fingerprint.py"
    spec = importlib.util.spec_from_file_location("source_tree_fingerprint", sys_path)
    if spec is None or spec.loader is None:
        raise RuntimeError("cannot load source tree fingerprint helper")
    fingerprint = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(fingerprint)
    current_firmware_fingerprint = [
        fingerprint.source_tree_sha256(REPO), fingerprint.source_tree_dirty(REPO)
    ]
    if current_firmware_fingerprint != receipt["firmware_fingerprint_after"]:
        raise ValueError("independent current firmware fingerprint differs from wrapper")

    result = {
        "outcome": "PASS",
        "scope": "Independent offline replay of the closed trace source snapshot, postexit host-file stability, child transcript and firmware-input fingerprint; no serial access.",
        "capture_profile": "trace",
        "wrapper_outcome": receipt["outcome"],
        "wrapper_started_utc": receipt["started_utc"],
        "wrapper_finished_utc": receipt["finished_utc"],
        "source_files": len(file_checks),
        "snapshot_file_set_matches": True,
        "all_snapshot_and_mtime_checks_pass": True,
        "file_checks": file_checks,
        "child_exit_code": receipt["child_exit_code"],
        "child_output_sha256": sha(child_bytes),
        "child_cases_reported": len(completed),
        "child_last_case": completed[-1],
        "changed_sources": receipt["changed_sources"],
        "firmware_fingerprint_recorded": receipt["firmware_fingerprint_after"],
        "firmware_fingerprint_independent_current": current_firmware_fingerprint,
        "firmware_fingerprint_matches": True,
        "snapshot_source_identity_scope": "The wrapper snapshots 11 exact Python/metadata inputs before child startup and verifies their bytes and mtimes after child exit. This receipt supports host-source freeze/stability; it is not a hardware optical or LCD GRAM measurement.",
    }
    out = Path(__file__).with_name("trace-source-freeze-replay-001.json")
    out.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8", newline="\n")
    print(json.dumps({k: v for k, v in result.items() if k != "file_checks"}, indent=2))


if __name__ == "__main__":
    main()
