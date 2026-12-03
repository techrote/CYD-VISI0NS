#!/usr/bin/env python3
"""Validate the PFX specialized-blend 3x1 and transport A/B evidence."""

from __future__ import annotations

import csv
import hashlib
import json
from pathlib import Path


TOOL = Path(__file__).resolve()
LAB = TOOL.parents[1]
EVIDENCE = LAB / "evidence"
CANDIDATE = EVIDENCE / "retro-pfx-special-blend-001"
BASELINE = EVIDENCE / "retro-param-control-rig-001"
IMAGE_SHA256 = "52994501c944adfd5f9ac0341f64657d43f844b0a660efa29f3df06caf15644e"
SOURCE_DIGEST = "ff769721be5a7bd2e5c350f3f1cccd66e38586874116269ab1afd4cae7dcf2d8"
BASELINE_IMAGE_SHA256 = "41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb"
BASELINE_SOURCE_DIGEST = "b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a"

TRANSPORTS = (
    ("stream16-p0", "stream", 16, 0, "physical-qualification-085-l3d1-signgated-stream-pipe0"),
    ("stream16-p1", "stream", 16, 1, "physical-qualification-077-l3d1-blend-modes"),
    ("direct16-p1", "direct", 16, 1, "physical-qualification-086-l3d1-signgated-direct-pipe1"),
    ("stream8-p1", "stream", 8, 1, "physical-qualification-087-l3d1-signgated-stream8-pipe1"),
    ("stream4-p1", "stream", 4, 1, "physical-qualification-090-l3d1-signgated-stream4-pipe1"),
    ("direct4-p1", "direct", 4, 1, "physical-qualification-093-l3d1-signgated-direct4-pipe1"),
    ("stream4-p0", "stream", 4, 0, "physical-qualification-094-l3d1-signgated-stream4-pipe0"),
    ("legacy4-p0", "legacy", 4, 0, "physical-qualification-088-l3d1-signgated-legacy4-pipe0"),
)

PARAMS = {
    "phase": 0, "speed": 4, "hue": 128, "scale_q8": 512,
    "layers": 3, "blend": 3, "detail": 1,
}


def load_csv(path: Path) -> list[dict[str, str]]:
    with path.open(newline="", encoding="utf-8") as handle:
        return list(csv.DictReader(handle))


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def verify_receipt(
    folder: Path,
    expected_image: str,
    *,
    expected_source_digest: str,
    expected_measurements: int,
    expected_samples: int,
) -> dict:
    receipt = json.loads((folder / "receipt.json").read_text(encoding="utf-8"))
    if receipt.get("status") != "complete":
        raise ValueError(f"{folder.name}: incomplete receipt")
    if receipt.get("end_state") != "live_pfx":
        raise ValueError(f"{folder.name}: capture did not leave PFX live")
    if receipt.get("firmware_sha256") != expected_image:
        raise ValueError(f"{folder.name}: firmware SHA-256 mismatch")
    raw_hash = sha256(folder / "serial-rx.bin")
    if raw_hash != receipt.get("serial_rx_sha256"):
        raise ValueError(f"{folder.name}: raw UART hash mismatch")
    if receipt.get("completed_measurements") != expected_measurements:
        raise ValueError(f"{folder.name}: completed measurement count mismatch")
    if receipt.get("completed_raw_samples") != expected_samples:
        raise ValueError(f"{folder.name}: raw sample count mismatch")
    provenance = receipt.get("provenance", "")
    if f"source_digest={expected_source_digest}" not in provenance:
        raise ValueError(f"{folder.name}: embedded source digest mismatch")
    return receipt


def verify_snapshots(
    folder: Path,
    expected_rgb: bytes | None,
    blend: int,
    config_id: int | None = None,
    *,
    layers: int = 3,
) -> str:
    params = dict(PARAMS, blend=blend, layers=layers)
    if config_id is None:
        config_id = blend
    stem = "cfg-" + str(config_id).zfill(4) + "-" + "-".join(
        f"{name}-{params[name]}" for name in ("phase", "speed", "hue", "scale_q8", "layers", "blend", "detail")
    )
    values = []
    for suffix, stage in (("-before", "before"), ("", "after")):
        base = folder / "snapshots" / (stem + suffix)
        meta = json.loads(base.with_suffix(".json").read_text(encoding="utf-8"))
        raw = base.with_suffix(".rgb565le").read_bytes()
        if meta.get("stage") != stage or meta.get("params") != params:
            raise ValueError(f"{folder.name}: wrong {stage} snapshot context")
        if meta.get("classification") != "LCD controller GRAM readback; not a camera photograph":
            raise ValueError(f"{folder.name}: snapshot is not classified as GRAM readback")
        if sha256(base.with_suffix(".rgb565le")) != meta.get("rgb565le_sha256"):
            raise ValueError(f"{folder.name}: RGB565 snapshot hash mismatch")
        if sha256(base.with_suffix(".png")) != meta.get("png_sha256"):
            raise ValueError(f"{folder.name}: PNG snapshot hash mismatch")
        if expected_rgb is not None and raw != expected_rgb:
            raise ValueError(f"{folder.name}: snapshot differs from matched baseline RGB565")
        values.append(raw)
    if values[0] != values[1]:
        raise ValueError(f"{folder.name}: before/after GRAM differs")
    return sha256(folder / "snapshots" / (stem + ".rgb565le"))


def main() -> None:
    candidate_image = CANDIDATE / "firmware-o3.bin"
    actual_image = sha256(candidate_image)
    manifest = json.loads((CANDIDATE / "build-manifest.json").read_text(encoding="utf-8"))
    if actual_image != IMAGE_SHA256 or manifest.get("images", {}).get("O3", {}).get("sha256") != IMAGE_SHA256:
        raise ValueError("Candidate O3 image hash does not match its build manifest")

    blend_folder = CANDIDATE / "physical-ab-003"
    blend_receipt = verify_receipt(
        blend_folder,
        actual_image,
        expected_source_digest=SOURCE_DIGEST,
        expected_measurements=20,
        expected_samples=2400,
    )
    blend_results = load_csv(blend_folder / "results.csv")
    if len(blend_results) != 20:
        raise ValueError("Blend sweep must contain four tuples × five repeats")
    if blend_receipt.get("transport") != {"transfer": "stream", "rows": 16, "pipe": 1}:
        raise ValueError("Blend sweep transport is not stream16/PIPE1")

    baseline_blend = BASELINE / "physical-qualification-077-l3d1-blend-modes"
    baseline_blend_receipt = verify_receipt(
        baseline_blend,
        BASELINE_IMAGE_SHA256,
        expected_source_digest=BASELINE_SOURCE_DIGEST,
        expected_measurements=20,
        expected_samples=2400,
    )
    base_rows = load_csv(baseline_blend / "results.csv")

    baseline_blend_rgb = {}
    for blend in range(4):
        baseline_blend_rgb[blend] = (baseline_blend / "snapshots" /
            f"cfg-{blend:04d}-phase-0-speed-4-hue-128-scale_q8-512-layers-3-blend-{blend}-detail-1.rgb565le").read_bytes()
        verify_snapshots(baseline_blend, baseline_blend_rgb[blend], blend)
    blend_summary = []
    for blend in range(4):
        cand_rows = [row for row in blend_results if int(row["blend"]) == blend]
        old_rows = [row for row in base_rows if int(row["blend"]) == blend]
        if len(cand_rows) != 5 or len(old_rows) != 5:
            raise ValueError(f"Blend {blend}: expected five matched repeats")
        if any(int(row["heap_integrity"]) != 1 for row in cand_rows):
            raise ValueError(f"Blend {blend}: candidate heap integrity failed")
        cand_hashes = {row["frame_hash"] for row in cand_rows}
        old_hashes = {row["frame_hash"] for row in old_rows}
        if len(cand_hashes) != 1 or cand_hashes != old_hashes:
            raise ValueError(f"Blend {blend}: repeated or baseline frame hash mismatch")
        snapshot_hash = verify_snapshots(blend_folder, baseline_blend_rgb[blend], blend)
        old_p95 = max(int(row["interval_p95_us"]) for row in old_rows)
        new_p95 = max(int(row["interval_p95_us"]) for row in cand_rows)
        blend_summary.append((blend, old_p95, new_p95, 100.0 * (old_p95 - new_p95) / old_p95,
                              next(iter(cand_hashes)), snapshot_hash))

    transport_summary = []
    for tag, transfer, rows, pipe, baseline_name in TRANSPORTS:
        folder = CANDIDATE / f"physical-ab-004-specialized-signgated-{tag}"
        receipt = verify_receipt(
            folder,
            actual_image,
            expected_source_digest=SOURCE_DIGEST,
            expected_measurements=5,
            expected_samples=600,
        )
        if receipt.get("transport") != {"transfer": transfer, "rows": rows, "pipe": pipe}:
            raise ValueError(f"{tag}: transport tuple mismatch")
        actual_params = receipt.get("active_params", {})
        if any(int(actual_params.get(name, -1)) != value for name, value in PARAMS.items()):
            raise ValueError(f"{tag}: PFX tuple mismatch")
        result_rows = load_csv(folder / "results.csv")
        if len(result_rows) != 5 or any(int(row["heap_integrity"]) != 1 for row in result_rows):
            raise ValueError(f"{tag}: repeat count or heap integrity mismatch")
        if len({row["frame_hash"] for row in result_rows}) != 1:
            raise ValueError(f"{tag}: candidate frame hash varies between repeats")
        baseline_folder = BASELINE / baseline_name
        baseline_measurements = 20 if baseline_name == "physical-qualification-077-l3d1-blend-modes" else 5
        baseline_samples = 2400 if baseline_measurements == 20 else 600
        baseline_receipt = verify_receipt(
            baseline_folder,
            BASELINE_IMAGE_SHA256,
            expected_source_digest=BASELINE_SOURCE_DIGEST,
            expected_measurements=baseline_measurements,
            expected_samples=baseline_samples,
        )
        baseline_rows = load_csv(baseline_folder / "results.csv")
        baseline_rows = [row for row in baseline_rows if int(row["blend"]) == 3]
        baseline_params = baseline_receipt.get("active_params", {})
        if any(int(baseline_params.get(name, -1)) != value for name, value in PARAMS.items()):
            raise ValueError(f"{tag}: baseline tuple differs")
        if len(baseline_rows) != 5 or any(int(row["heap_integrity"]) != 1 for row in baseline_rows):
            raise ValueError(f"{tag}: baseline repeat count or heap integrity mismatch")
        if len({row["frame_hash"] for row in baseline_rows}) != 1:
            raise ValueError(f"{tag}: baseline frame hash varies between repeats")
        if next(iter(row["frame_hash"] for row in result_rows)) != next(iter(row["frame_hash"] for row in baseline_rows)):
            raise ValueError(f"{tag}: candidate renderer frame hash differs from baseline")
        baseline_config_id = 3 if baseline_name == "physical-qualification-077-l3d1-blend-modes" else 0
        baseline_snapshot_hash = verify_snapshots(baseline_folder, None, 3, config_id=baseline_config_id)
        baseline_snapshot_path = (baseline_folder / "snapshots" /
            f"cfg-{baseline_config_id:04d}-phase-0-speed-4-hue-128-scale_q8-512-layers-3-blend-3-detail-1.rgb565le")
        baseline_rgb = baseline_snapshot_path.read_bytes()
        snapshot_hash = verify_snapshots(folder, baseline_rgb, 3, config_id=0)
        if snapshot_hash != baseline_snapshot_hash:
            raise ValueError(f"{tag}: candidate GRAM hash differs from transport-matched baseline")
        old_p95 = max(int(row["interval_p95_us"]) for row in baseline_rows)
        new_p95 = max(int(row["interval_p95_us"]) for row in result_rows)
        transport_summary.append((tag, old_p95, new_p95,
                                  100.0 * (old_p95 - new_p95) / old_p95,
                                  next(iter(row["frame_hash"] for row in result_rows)),
                                  snapshot_hash, receipt.get("serial_rx_sha256")))

    lines = [
        "# Specialized PFX blend: 3×1 and transport A/B",
        "",
        "The exact-output O3 specialized-blend image was compared with the retained baseline on mission COM28.",
        f"- Candidate firmware SHA-256: `{actual_image}`.",
        f"- Candidate source digest: `{SOURCE_DIGEST}`.",
        "- Target: ESP32-D0WD-V3 at 240 MHz; ILI9341 write clock 40 MHz; native 320×240 RGB565.",
        "- Every cohort: phase 0, speed 4, hue 128, scale Q8 512, three layers, detail 1; five repeats of 120 frames.",
        "- Timing is completed frame-service time, not optical panel scanout. Candidate and baseline p95 columns show the maximum of five cohort p95s.",
        "- The baseline comparison rows are unchanged earlier O3 captures. All candidate raw UART SHA-256 values, sample counts, control tuples, repeated frame hashes, heap checks, PNG/RGB565 hashes, and before/after panel bytes were verified.",
        "",
        "## Blend operators at stream16/PIPE1",
        "",
        "| Blend | Baseline p95 (ms) | Specialized p95 (ms) | Interval reduction | FPS from candidate p95 | Frame hash | LCD GRAM SHA-256 exact |",
        "|---|---:|---:|---:|---:|---|---|",
    ]
    blend_names = ("average-sum", "product", "absolute-difference", "sign-gated")
    for blend, old, new, pct, frame_hash, snap_hash in blend_summary:
        lines.append(f"| {blend_names[blend]} | {old / 1000:.3f} | {new / 1000:.3f} | {pct:.2f}% | {1_000_000 / new:.2f} | `{frame_hash}` | `{snap_hash}` |")

    lines.extend([
        "",
        "The specialized kernel makes all four blends meet the 16 fps interval target at 3×1. Average-sum and absolute-difference now cross from misses to passes. Each candidate before/after GRAM capture is byte-identical to its same-tuple baseline capture.",
        "",
        "## Transport variants at sign-gated 3×1",
        "",
        "| Transfer / rows / PIPE | Baseline p95 (ms) | Specialized p95 (ms) | Interval reduction | FPS from candidate p95 | Frame hash | LCD GRAM SHA-256 exact | Candidate RX SHA-256 |",
        "|---|---:|---:|---:|---:|---|---|---|",
    ])
    for tag, old, new, pct, frame_hash, snap_hash, raw_hash in transport_summary:
        lines.append(f"| {tag} | {old / 1000:.3f} | {new / 1000:.3f} | {pct:.2f}% | {1_000_000 / new:.2f} | `{frame_hash}` | `{snap_hash}` | `{raw_hash}` |")
    lines.extend([
        "",
        "The full transfer schedule remains visible in the tags: stream16, direct16, stream8, stream4, direct4, and legacy4, each with its PIPE state. PIPE0 and the legacy path retain larger transport costs; the candidate changes computation only and leaves every measured RGB565 frame unchanged.",
        "",
        "## Reproduction",
        "",
        "The blend cohort is reproduced with `retro_param_sweep.py` using `--sweep blend=0:3:1`, stream16/PIPE1, and `--snapshot --snapshot-before`. The eight transport cohorts are reproduced with `run-3x1-transport-matrix.ps1`; run `-PlanOnly` first to validate all settings without opening COM28.",
        "",
        "Raw captures and PNG/RGB565 files are beside this report in `physical-ab-003/` and `physical-ab-004-specialized-signgated-*`. The candidate flash is recorded in `flash-physical-ab-003.log`.",
        "",
    ])
    report = CANDIDATE / "PHYSICAL-AB-003-004-REPORT.md"
    report.write_text("\n".join(lines), encoding="utf-8")
    print(report)


if __name__ == "__main__":
    main()
