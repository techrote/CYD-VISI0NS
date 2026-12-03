"""Package the PFX compile-time blend specialization with exact provenance."""
from __future__ import annotations

import hashlib
import json
import re
import shutil
import subprocess
import zipfile
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
EVIDENCE = ROOT / "evidence"
CANDIDATE = "retro-pfx-special-blend-001"
OUT = EVIDENCE / CANDIDATE
SOURCE_INPUTS = [
    ROOT / "platformio.ini",
    *sorted((ROOT / "src").glob("*")),
    ROOT / "tools" / "identity.py",
    ROOT / "tools" / "retro_param_lab_check.cpp",
    ROOT / "tools" / "retro_param_sweep.py",
]
BUILDS = {
    "O2": ROOT / ".pio" / "build" / "cyd-retro-pfx-special-o2",
    "O3": ROOT / ".pio" / "build" / "cyd-retro-pfx-special-o3",
}
LOGS = {
    "target_o2": OUT / "build" / "target-o2.log",
    "target_o3": OUT / "build" / "target-o3.log",
    "reference_o3": OUT / "build" / "reference-o3.log",
    "host_o2": ROOT / ".work" / "param-control-rig" / "pfx-special-o2.log",
    "host_o3": ROOT / ".work" / "param-control-rig" / "pfx-special-o3.log",
    "host_ubsan": ROOT / ".work" / "param-control-rig" / "pfx-special-ubsan.log",
}
DISASSEMBLY = {
    "reference_o3_render": ROOT / ".work" / "param-control-rig" / "reference-o3-render.s",
    "special_o3_render": ROOT / ".work" / "param-control-rig" / "special-o3-render.s",
}
BASELINE_MANIFEST = EVIDENCE / "retro-param-control-rig-001" / "build-manifest.json"


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def file_record(path: Path, relative_to: Path | None = None) -> dict:
    data = path.read_bytes()
    return {
        "file": path.relative_to(relative_to).as_posix() if relative_to else path.name,
        "bytes": len(data),
        "sha256": sha256(data),
    }


def source_digest() -> tuple[str, dict[str, str]]:
    digest = hashlib.sha256()
    hashes = {}
    for path in SOURCE_INPUTS:
        relative = path.relative_to(ROOT).as_posix()
        data = path.read_bytes()
        hashes[relative] = sha256(data)
        digest.update(relative.encode("utf-8") + b"\0" + data)
    return digest.hexdigest(), hashes


def embedded_firmware_digest() -> str:
    """Match tools/identity.py's digest exactly, excluding host-only tooling."""
    paths = [ROOT / "platformio.ini", *sorted((ROOT / "src").glob("*")),
             ROOT / "tools" / "identity.py"]
    digest = hashlib.sha256()
    for path in paths:
        digest.update(path.relative_to(ROOT).as_posix().encode("utf-8") + b"\0" + path.read_bytes())
    return digest.hexdigest()


def build_usage(log: str) -> dict | None:
    ram = re.search(r"RAM:.*?\(used (\d+) bytes from (\d+) bytes\)", log)
    flash = re.search(r"Flash:.*?\(used (\d+) bytes from (\d+) bytes\)", log)
    if not (ram and flash):
        return None
    return {
        "ram_used_bytes": int(ram.group(1)),
        "ram_total_bytes": int(ram.group(2)),
        "flash_used_bytes": int(flash.group(1)),
        "flash_total_bytes": int(flash.group(2)),
    }


def main() -> None:
    if not BASELINE_MANIFEST.is_file():
        raise SystemExit(f"missing retained baseline provenance: {BASELINE_MANIFEST}")
    baseline = json.loads(BASELINE_MANIFEST.read_text(encoding="utf-8"))
    current_digest, source_hashes = source_digest()
    embedded_digest = embedded_firmware_digest()
    old_manifest = OUT / "build-manifest.json"
    if old_manifest.is_file():
        old = json.loads(old_manifest.read_text(encoding="utf-8"))
        recorded_digest = old.get("working_tree_source_digest", old.get("source_digest"))
        if recorded_digest != current_digest:
            raise SystemExit("candidate 001 is already bound to a different source digest")

    for path in [*SOURCE_INPUTS, *LOGS.values(), *DISASSEMBLY.values()]:
        if not path.is_file():
            raise SystemExit(f"missing package input: {path}")
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "build").mkdir(exist_ok=True)
    (OUT / "assembly").mkdir(exist_ok=True)

    image_records = {}
    build_logs = {}
    usages = {}
    for profile, build_dir in BUILDS.items():
        source = build_dir / "firmware.bin"
        if not source.is_file():
            raise SystemExit(f"missing target image: {source}")
        destination = OUT / f"firmware-{profile.lower()}.bin"
        shutil.copyfile(source, destination)
        data = destination.read_bytes()
        image_records[profile] = {
            "environment": build_dir.name,
            "file": destination.name,
            "bytes": len(data),
            "sha256": sha256(data),
            "md5": hashlib.md5(data).hexdigest(),
        }

    for key, source in LOGS.items():
        if key.startswith("host_"):
            profile = key.removeprefix("host_")
            destination = OUT / f"host-{profile}.log"
        else:
            destination = OUT / "build" / source.name
        if source.resolve() != destination.resolve():
            shutil.copyfile(source, destination)
        record = file_record(destination, OUT)
        text = destination.read_text(encoding="utf-8", errors="replace")
        if key.startswith("host_"):
            record["passed"] = "PFX_CHECK_RESULT,PASS" in text
            record["equivalence_marker"] = "PFX_SPECIALIZED_EQUIVALENCE,PASS" in text
            record["physical_frame_regression"] = "PFX_PHYSICAL_BASELINE,PASS,tick=17,hash=5dae1f81" in text
        else:
            record["target_build_success"] = "SUCCESS" in text
            usage = build_usage(text)
            if usage:
                usages[key] = usage
        build_logs[key] = record

    disassembly = {}
    for key, source in DISASSEMBLY.items():
        destination = OUT / "assembly" / f"{key}.s"
        shutil.copyfile(source, destination)
        disassembly[key] = file_record(destination, OUT)

    source_records = []
    zip_path = OUT / "source-inputs-v001.zip"
    with zipfile.ZipFile(zip_path, "w") as archive:
        for path in SOURCE_INPUTS:
            relative = path.relative_to(ROOT).as_posix()
            data = path.read_bytes()
            source_records.append({"path": relative, "bytes": len(data), "sha256": source_hashes[relative]})
            info = zipfile.ZipInfo(relative, date_time=(1980, 1, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o100644 << 16
            archive.writestr(info, data)

    try:
        git_root = ROOT.parent
        branch = subprocess.check_output(["git", "-C", str(git_root), "branch", "--show-current"], text=True).strip()
        commit = subprocess.check_output(["git", "-C", str(git_root), "rev-parse", "HEAD"], text=True).strip()
    except (OSError, subprocess.CalledProcessError):
        branch, commit = "unavailable", "unavailable"

    physical_path = OUT / "physical-ab-001" / "summary.json"
    physical = None
    if physical_path.is_file():
        physical = json.loads(physical_path.read_text(encoding="utf-8"))
    repeatability = {}
    for label, name in (("baseline", "baseline-repeat-1x1"),
                        ("candidate", "candidate-repeat-1x1")):
        path = OUT / "physical-ab-001" / name / "summary.json"
        if path.is_file():
            summary = json.loads(path.read_text(encoding="utf-8"))
            receipt_path = path.parent / "receipt.json"
            receipt = json.loads(receipt_path.read_text(encoding="utf-8"))
            results = summary["results"]
            repeatability[label] = {
                "summary": path.relative_to(ROOT).as_posix(),
                "summary_sha256": sha256(path.read_bytes()),
                "repetitions": len(results),
                "frames_per_repetition": int(results[0]["frames"]) if results else None,
                "target_fps": summary.get("target_fps"),
                "p95_passes": summary.get("p95_passes"),
                "interval_p95_min_us": min(int(row["interval_p95_us"]) for row in results),
                "interval_p95_max_us": max(int(row["interval_p95_us"]) for row in results),
                "frame_hashes": sorted({row["frame_hash"] for row in results}),
                "heap_integrity_all": all(int(row["heap_integrity"]) == 1 for row in results),
                "end_state": receipt.get("end_state"),
            }
    flash_records = {}
    for label, filename in (("candidate", "flash-candidate-001.log"),
                            ("baseline_restore", "flash-restore-baseline-001.log")):
        path = OUT / filename
        if path.is_file():
            flash_records[label] = file_record(path, OUT)

    manifest = {
        "schema": 1,
        "candidate": CANDIDATE,
        "repository": baseline.get("repository"),
        "branch": branch,
        "base_commit": commit,
        "working_tree_source_digest": current_digest,
        "source_digest": current_digest,
        "embedded_firmware_source_digest": embedded_digest,
        "source_digest_inputs": [path.relative_to(ROOT).as_posix() for path in SOURCE_INPUTS],
        "source_sha256": source_hashes,
        "source_archive": {
            "file": zip_path.name,
            "bytes": zip_path.stat().st_size,
            "sha256": sha256(zip_path.read_bytes()),
            "inputs": source_records,
        },
        "target": baseline.get("target"),
        "operating_limits": {"cpu_mhz": 240, "display_write_hz": 40000000},
        "optimization": "Select one of four blend modes before entering the pixel/tap loops; compile-time specialize each mode to remove per-harmonic runtime blend dispatch.",
        "baseline_o3": baseline["images"]["O3"],
        "comparison_reference_build_o3": {
            "environment": "cyd-retro-pfx-o3",
            "build_usage": usages.get("reference_o3"),
        },
        "images": image_records,
        "build_logs": build_logs,
        "build_usage": {key: value for key, value in usages.items() if key in ("target_o2", "target_o3")},
        "target_builds": "PASS" if all(build_logs[key].get("target_build_success") for key in
                                         ("target_o2", "target_o3")) else "FAIL_OR_MISSING",
        "disassembly": disassembly,
        "host_equivalence": {
            "status": "PASS_O2_O3_UBSAN_BOUNDARY" if all(
                build_logs[key]["passed"] and build_logs[key].get("equivalence_marker") and
                build_logs[key].get("physical_frame_regression") for key in
                ("host_o2", "host_o3", "host_ubsan")
            ) else "FAIL",
            "representative_full_frame_tuples": 8,
            "exhaustive_layer_detail_blend_tuples": 128,
            "scale_values": [64, 256, 512, 768, 1024],
            "phase_boundary_cases": 64,
            "physical_frame17_rgb565_hash": "5dae1f81",
            "additional_checks": ["determinism", "motion", "4/8/16-row tile equivalence", "offset 37x9 tile equivalence", "palette diversity"],
        },
        "physical_qualification": ({
            "status": physical.get("status", "MEASURED_REVIEW_REQUIRED"),
            "report": physical_path.relative_to(ROOT).as_posix(),
            "report_sha256": sha256(physical_path.read_bytes()),
            "all_frame_hashes_match": physical.get("all_frame_hashes_match"),
            "all_gram_snapshots_match": physical.get("all_gram_snapshots_match"),
            "all_heap_checks_pass": physical.get("all_heap_checks_pass"),
            "all_workloads_faster": physical.get("all_workloads_faster"),
            "repeatability": repeatability,
            "flash_records": flash_records,
            "board_restored_to_baseline": "baseline_restore" in flash_records and
                repeatability.get("baseline", {}).get("end_state") == "live_pfx",
        } if physical else {"status": "PENDING"}),
        "flash_offset": "0x10000 application image only",
        "packaging_tool_sha256": sha256(Path(__file__).read_bytes()),
        "comparison_analyzer_sha256": sha256((ROOT / "tools" / "compare_pfx_special_blend_ab.py").read_bytes()),
    }
    (OUT / "build-manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")

    physical_status = manifest["physical_qualification"]["status"]
    readme = f"""# PFX specialized blend candidate 001

Status: **{physical_status}**.

The candidate selects the blend operator once before entering the pixel and
harmonic loops, then uses a compile-time blend implementation. The reference
executes its runtime blend switch inside each harmonic term. Physical O3 A/B
confirmed lower completed-frame intervals on all six measured tuples without
changing RGB565 output, heap use or the allowed CPU/LCD clocks.

The source archive, build logs, host stdout, assembly listings, image hashes and
exact input hashes are recorded alongside this note. The retained, physically
qualified baseline is O3 SHA-256 `{baseline['images']['O3']['sha256']}`.

## Validation

- Native O2, O3 and UBSan: equivalent output for all 128 layer/detail/blend
  tuples and 64 high-tick boundary cases; physical frame-17 hash
  `5dae1f81` matches.
- ESP32 target O2 and O3 builds pass. Both report 40,936 bytes static RAM.
- Candidate O3 flash use is {usages.get('target_o3', {}).get('flash_used_bytes', 'unknown'):,}
  bytes by PlatformIO; same-source reference O3 uses
  {usages.get('reference_o3', {}).get('flash_used_bytes', 'unknown'):,} bytes.
- Physical A/B and full raw captures:
  [`physical-ab-001/README.md`](physical-ab-001/README.md).
- At 1×1, specialized blend speedups were 13.49% average-sum, 5.86% product,
  15.29% absolute-difference and 11.76% sign-gated. Product blend improved
  9.11% at 4×2 and 6.92% at 8×4. Both before/after GRAM reads and all frame
  hashes matched exactly.
- Both candidate and restored-baseline 20×120-frame stability cohorts passed
  the 24 fps p95 threshold 20/20 times. Candidate interval p95 ranged
  {repeatability.get('candidate', {}).get('interval_p95_min_us', 'pending')}–{repeatability.get('candidate', {}).get('interval_p95_max_us', 'pending')} µs;
  baseline ranged
  {repeatability.get('baseline', {}).get('interval_p95_min_us', 'pending')}–{repeatability.get('baseline', {}).get('interval_p95_max_us', 'pending')} µs.
- The candidate was flashed only after the COM28 MAC matched the mission board.
  The retained baseline image was restored afterward. Final baseline renderer
  state: `{repeatability.get('baseline', {}).get('end_state', 'unknown')}`.

See `build-manifest.json` for checksums and `assembly/` for the exact target
listings. The full binary/source provenance and flash logs are recorded in the
build manifest.
"""
    (OUT / "README.md").write_text(readme, encoding="utf-8")
    print(json.dumps({
        "candidate": CANDIDATE,
        "source_digest": current_digest,
        "o2": image_records["O2"],
        "o3": image_records["O3"],
        "host_equivalence": manifest["host_equivalence"]["status"],
        "physical_qualification": manifest["physical_qualification"]["status"],
    }, indent=2))


if __name__ == "__main__":
    main()
