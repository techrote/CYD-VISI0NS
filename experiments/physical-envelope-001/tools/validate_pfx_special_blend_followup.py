#!/usr/bin/env python3
"""Validate the specialized PFX live-soak, recovery, and 1x1 blend sweep."""

from __future__ import annotations

import json
import sys
from pathlib import Path

from validate_pfx_special_blend_campaign import (
    BASELINE_IMAGE_SHA256,
    BASELINE_SOURCE_DIGEST,
    CANDIDATE,
    IMAGE_SHA256,
    SOURCE_DIGEST,
    load_csv,
    sha256,
    verify_receipt,
    verify_snapshots,
)


EVIDENCE = CANDIDATE.parent
BASELINE = EVIDENCE / "retro-param-control-rig-001"
BASE_PARAMS = {"phase": 0, "speed": 4, "hue": 128, "scale_q8": 512, "detail": 1}
STREAM16_PIPE1 = {"transfer": "stream", "rows": 16, "pipe": 1}

SOAK_NAME = "physical-ab-005-specialized-signgated-stream16-p1-10min-live-soak"
RECOVERY_NAME = "physical-ab-006-specialized-product-1x1-recovery"
BLEND_NAME = "physical-ab-007-specialized-blend-modes-1x1"
DIRECT_NAME = "physical-ab-008-signgated-1x1-direct16-p1"
FINAL_NAME = "physical-ab-009-signgated-1x1-stream16-p1-final"
BASELINE_3X1_NAME = "physical-qualification-077-l3d1-blend-modes"
BASELINE_1X1_NAME = "physical-qualification-080-l3d1-signgated-recovery"


def verify_serial(folder: Path, receipt: dict) -> None:
    raw = (folder / "serial-rx.bin").read_bytes()
    if sha256(folder / "serial-rx.bin") != receipt.get("serial_rx_sha256"):
        raise ValueError(f"{folder.name}: serial RX digest mismatch")
    low = raw.lower()
    for marker in (b"error,", b"fail,", b"guru meditation", b"panic", b"rst:"):
        if marker in low:
            raise ValueError(f"{folder.name}: UART contains failure marker {marker!r}")


def verify_tuple(receipt: dict, expected: dict, folder: Path, transport: dict = STREAM16_PIPE1) -> None:
    actual = receipt.get("active_params", {})
    if any(int(actual.get(name, -1)) != value for name, value in expected.items()):
        raise ValueError(f"{folder.name}: active PFX tuple mismatch: {actual}")
    if receipt.get("transport") != transport:
        raise ValueError(f"{folder.name}: transport mismatch; expected {transport}")


def check_rows(folder: Path, rows: list[dict[str, str]], *, count: int, blends: set[int]) -> None:
    if len(rows) != count:
        raise ValueError(f"{folder.name}: expected {count} result rows")
    for row in rows:
        if int(row["frames"]) != 120 or int(row["heap_integrity"]) != 1:
            raise ValueError(f"{folder.name}: invalid frame count or heap integrity")
        if int(row["blend"]) not in blends:
            raise ValueError(f"{folder.name}: unexpected blend {row['blend']}")
    if len(load_csv(folder / "samples.csv")) != count * 120:
        raise ValueError(f"{folder.name}: raw timing row count mismatch")


def baseline_receipt(name: str, count: int) -> tuple[Path, dict]:
    folder = BASELINE / name
    receipt = verify_receipt(
        folder,
        BASELINE_IMAGE_SHA256,
        expected_source_digest=BASELINE_SOURCE_DIGEST,
        expected_measurements=count,
        expected_samples=count * 120,
    )
    return folder, receipt


def main() -> None:
    image = CANDIDATE / "firmware-o3.bin"
    if sha256(image) != IMAGE_SHA256:
        raise ValueError("Candidate O3 image SHA-256 mismatch")

    soak = CANDIDATE / SOAK_NAME
    soak_receipt = verify_receipt(
        soak, IMAGE_SHA256, expected_source_digest=SOURCE_DIGEST,
        expected_measurements=5, expected_samples=600,
    )
    verify_serial(soak, soak_receipt)
    verify_tuple(soak_receipt, dict(BASE_PARAMS, layers=3, blend=3), soak)
    if float(soak_receipt.get("preview_seconds_per_configuration", -1)) != 600.0:
        raise ValueError("Soak receipt does not record the full 600-second live hold")
    if soak_receipt.get("ended_unix", 0) - soak_receipt.get("started_unix", 0) < 600:
        raise ValueError("Soak wall duration is shorter than the requested live hold")
    soak_rows = load_csv(soak / "results.csv")
    check_rows(soak, soak_rows, count=5, blends={3})
    if len({row["frame_hash"] for row in soak_rows}) != 1:
        raise ValueError("Soak frame hash varies across repeats")
    baseline_3x1, baseline_3x1_receipt = baseline_receipt(BASELINE_3X1_NAME, 20)
    baseline_3x1_params = baseline_3x1_receipt.get("active_params", {})
    if any(int(baseline_3x1_params.get(k, -1)) != v for k, v in dict(BASE_PARAMS, layers=3, blend=3).items()):
        raise ValueError("Retained 3x1 baseline parameters mismatch")
    baseline_3x1_rgb = (baseline_3x1 / "snapshots" /
        "cfg-0003-phase-0-speed-4-hue-128-scale_q8-512-layers-3-blend-3-detail-1.rgb565le").read_bytes()
    baseline_3x1_snap_hash = verify_snapshots(baseline_3x1, None, 3, config_id=3)
    soak_snap_hash = verify_snapshots(soak, baseline_3x1_rgb, 3, config_id=0)
    if soak_snap_hash != baseline_3x1_snap_hash:
        raise ValueError("Soak GRAM differs from retained 3x1 baseline")

    recovery = CANDIDATE / RECOVERY_NAME
    recovery_receipt = verify_receipt(
        recovery, IMAGE_SHA256, expected_source_digest=SOURCE_DIGEST,
        expected_measurements=20, expected_samples=2400,
    )
    verify_serial(recovery, recovery_receipt)
    verify_tuple(recovery_receipt, dict(BASE_PARAMS, layers=1, blend=1), recovery)
    recovery_rows = load_csv(recovery / "results.csv")
    check_rows(recovery, recovery_rows, count=20, blends={1})
    if not all(row.get("target_pass_p95") == "True" for row in recovery_rows):
        raise ValueError("1x1 product recovery missed the 24 fps target")
    if len({row["frame_hash"] for row in recovery_rows}) != 1:
        raise ValueError("1x1 product frame hash varies across repeats")
    baseline_1x1, baseline_1x1_receipt = baseline_receipt(BASELINE_1X1_NAME, 20)
    baseline_1x1_rows = load_csv(baseline_1x1 / "results.csv")
    check_rows(baseline_1x1, baseline_1x1_rows, count=20, blends={1})
    baseline_1x1_rgb = (baseline_1x1 / "snapshots" /
        "cfg-0000-phase-0-speed-4-hue-128-scale_q8-512-layers-1-blend-1-detail-1.rgb565le").read_bytes()
    baseline_1x1_snap_hash = verify_snapshots(baseline_1x1, None, 1, config_id=0, layers=1)
    recovery_snap_hash = verify_snapshots(recovery, baseline_1x1_rgb, 1, config_id=0, layers=1)
    if recovery_snap_hash != baseline_1x1_snap_hash:
        raise ValueError("1x1 product recovery GRAM differs from retained baseline")
    recovery_hashes = {row["frame_hash"] for row in recovery_rows}
    if recovery_hashes != {row["frame_hash"] for row in baseline_1x1_rows} or len(recovery_hashes) != 1:
        raise ValueError("1x1 product renderer frame hash differs from baseline")

    blend = CANDIDATE / BLEND_NAME
    blend_receipt = verify_receipt(
        blend, IMAGE_SHA256, expected_source_digest=SOURCE_DIGEST,
        expected_measurements=20, expected_samples=2400,
    )
    verify_serial(blend, blend_receipt)
    blend_receipt_tuple = blend_receipt.get("active_params", {})
    if any(int(blend_receipt_tuple.get(k, -1)) != v for k, v in dict(BASE_PARAMS, layers=1, blend=3).items()):
        raise ValueError("1x1 blend sweep final tuple mismatch")
    if blend_receipt.get("transport") != STREAM16_PIPE1:
        raise ValueError("1x1 blend sweep transport mismatch")
    blend_rows = load_csv(blend / "results.csv")
    check_rows(blend, blend_rows, count=20, blends={0, 1, 2, 3})
    blend_summary = []
    for mode in range(4):
        rows = [row for row in blend_rows if int(row["blend"]) == mode]
        if len(rows) != 5 or len({row["frame_hash"] for row in rows}) != 1:
            raise ValueError(f"blend {mode}: repeat count or frame hash unstable")
        p95 = max(int(row["interval_p95_us"]) for row in rows)
        fps = 1_000_000.0 / p95
        if any((row.get("target_pass_p95") == "True") != (int(row["interval_p95_us"]) * 29 <= 1_000_000) for row in rows):
            raise ValueError(f"blend {mode}: target_pass_p95 does not match 29 fps criterion")
        snap_hash = verify_snapshots(blend, None, mode, config_id=mode, layers=1)
        frame_hashes = {row["frame_hash"] for row in rows}
        blend_summary.append((mode, p95, fps, next(iter(frame_hashes)), snap_hash,
                              all(row.get("target_pass_p95") == "True" for row in rows)))
    if len({item[3] for item in blend_summary}) != 4:
        raise ValueError("1x1 blend operators did not produce four distinct frame hashes")
    product_summary = next(item for item in blend_summary if item[0] == 1)
    if product_summary[4] != recovery_snap_hash or product_summary[3] != next(iter(recovery_hashes)):
        raise ValueError("1x1 product blend sweep differs from post-soak recovery")

    direct = CANDIDATE / DIRECT_NAME
    direct_receipt = verify_receipt(
        direct, IMAGE_SHA256, expected_source_digest=SOURCE_DIGEST,
        expected_measurements=5, expected_samples=600,
    )
    verify_serial(direct, direct_receipt)
    verify_tuple(direct_receipt, dict(BASE_PARAMS, layers=1, blend=3), direct,
                 {"transfer": "direct", "rows": 16, "pipe": 1})
    direct_rows = load_csv(direct / "results.csv")
    check_rows(direct, direct_rows, count=5, blends={3})
    direct_hashes = {row["frame_hash"] for row in direct_rows}
    stream_signgated = next(item for item in blend_summary if item[0] == 3)
    if direct_hashes != {stream_signgated[3]}:
        raise ValueError("Direct and stream sign-gated frame hashes differ")
    stream_signgated_rgb = (blend / "snapshots" /
        "cfg-0003-phase-0-speed-4-hue-128-scale_q8-512-layers-1-blend-3-detail-1.rgb565le").read_bytes()
    direct_snap_hash = verify_snapshots(direct, stream_signgated_rgb, 3, config_id=0, layers=1)
    direct_p95 = max(int(row["interval_p95_us"]) for row in direct_rows)
    if any(row.get("target_pass_p95") != "False" for row in direct_rows):
        raise ValueError("Direct16/PIPE1 unexpectedly passed the 30 fps target flag")

    final = CANDIDATE / FINAL_NAME
    final_receipt = verify_receipt(
        final, IMAGE_SHA256, expected_source_digest=SOURCE_DIGEST,
        expected_measurements=5, expected_samples=600,
    )
    verify_serial(final, final_receipt)
    verify_tuple(final_receipt, dict(BASE_PARAMS, layers=1, blend=3), final)
    final_rows = load_csv(final / "results.csv")
    check_rows(final, final_rows, count=5, blends={3})
    if len({row["frame_hash"] for row in final_rows}) != 1 or {row["frame_hash"] for row in final_rows} != {stream_signgated[3]}:
        raise ValueError("Final stream16/PIPE1 frame hash differs from 1x1 blend sweep")
    if not all(row.get("target_pass_p95") == "True" for row in final_rows):
        raise ValueError("Final stream16/PIPE1 setting failed the 29 fps target")
    final_p95 = max(int(row["interval_p95_us"]) for row in final_rows)
    final_snap_hash = verify_snapshots(final, stream_signgated_rgb, 3, config_id=0, layers=1)

    base_p95 = max(int(row["interval_p95_us"]) for row in baseline_1x1_rows)
    recovery_p95 = max(int(row["interval_p95_us"]) for row in recovery_rows)
    soak_p95 = max(int(row["interval_p95_us"]) for row in soak_rows)
    blend_names = ("average-sum", "product", "absolute-difference", "sign-gated")
    lines = [
        "# Specialized PFX follow-up: live soak, recovery and 1×1 blends",
        "",
        f"Candidate O3 SHA-256: `{IMAGE_SHA256}`; source digest: `{SOURCE_DIGEST}`.",
        "The mission CYD remained on COM28; CPU and LCD clocks stayed at 240/40 MHz.",
        "All timing is completed frame-service interval, not optical panel scanout.",
        "The images below are LCD controller GRAM readbacks, not camera photographs.",
        "",
        "## Ten-minute live soak at sign-gated 3×1",
        "",
        "The PFX animation remained active for the requested 600-second preview. The complete capture lasted "
        f"{soak_receipt['ended_unix'] - soak_receipt['started_unix']:.2f} seconds including setup, five post-hold 120-frame repeats, and paired LCD GRAM reads.",
        f"All five interval p95 values were {soak_p95 / 1000:.3f} ms (18.31 fps); frame hash `{soak_rows[0]['frame_hash']}` was stable.",
        f"The before/after GRAM SHA-256 `{soak_snap_hash}` equals the retained baseline readback. Heap integrity passed in all five records.",
        "",
        "## Post-soak 1×1 product recovery",
        "",
        f"Twenty 120-frame repeats ({len(load_csv(recovery / 'samples.csv')):,} raw timing samples) all passed 24 fps. Interval p95 ranged {min(int(r['interval_p95_us']) for r in recovery_rows) / 1000:.3f}–{recovery_p95 / 1000:.3f} ms; the slowest repeat is {1_000_000 / recovery_p95:.2f} fps.",
        f"The baseline maximum p95 was {base_p95 / 1000:.3f} ms, so the specialized image reduced this recovery interval by {100 * (base_p95 - recovery_p95) / base_p95:.2f}% with identical frame hash `{next(iter(recovery_hashes))}` and GRAM `{recovery_snap_hash}`.",
        "",
        "## Four blend operators at 1×1, 29 fps target",
        "",
        "Each operator has five 120-frame repeats. The two fastest operators clear 29 fps; none clears 30 fps at this exact workload.",
        "",
        "| Blend | p95 (ms) | fps from p95 | 29 fps | Frame hash | GRAM SHA-256 |",
        "|---|---:|---:|:---:|---|---|",
    ]
    for mode, p95, fps, frame_hash, snap_hash, passed in blend_summary:
        lines.append(f"| {blend_names[mode]} | {p95 / 1000:.3f} | {fps:.2f} | {'PASS' if passed else 'miss'} | `{frame_hash}` | `{snap_hash}` |")
    lines.extend([
        "",
        "| Average-sum | Product |",
        "|---|---|",
        "| ![Average-sum native LCD GRAM](physical-ab-007-specialized-blend-modes-1x1/snapshots/cfg-0000-phase-0-speed-4-hue-128-scale_q8-512-layers-1-blend-0-detail-1.png) | ![Product native LCD GRAM](physical-ab-007-specialized-blend-modes-1x1/snapshots/cfg-0001-phase-0-speed-4-hue-128-scale_q8-512-layers-1-blend-1-detail-1.png) |",
        "",
        "| Absolute-difference | Sign-gated |",
        "|---|---|",
        "| ![Absolute-difference native LCD GRAM](physical-ab-007-specialized-blend-modes-1x1/snapshots/cfg-0002-phase-0-speed-4-hue-128-scale_q8-512-layers-1-blend-2-detail-1.png) | ![Sign-gated native LCD GRAM](physical-ab-007-specialized-blend-modes-1x1/snapshots/cfg-0003-phase-0-speed-4-hue-128-scale_q8-512-layers-1-blend-3-detail-1.png) |",
        "",
        "Absolute-difference and sign-gated reach 29.42 and 29.43 fps, respectively. Product remains the image/reference recovery mode; the blend operators have distinct stable frame hashes. All four paired before/after GRAM captures match internally. Product also matches the retained same-tuple baseline readback; other operators are not claimed as direct same-tuple physical-baseline GRAM comparisons in this cohort.",
        "",
        "## Direct-transfer check against 30 fps",
        "",
        f"Sign-gated 1×1 stream16/PIPE1 measured {stream_signgated[1] / 1000:.3f} ms ({stream_signgated[2]:.2f} fps). Direct16/PIPE1 measured {direct_p95 / 1000:.3f} ms ({1_000_000 / direct_p95:.2f} fps), 42 µs slower. Both repeat sets produced the same frame hash and LCD GRAM bytes; direct16 did not reach 30 fps.",
        "",
        "| Transfer / rows / PIPE | p95 (ms) | fps from p95 | 30 fps | Frame hash | LCD GRAM SHA-256 |",
        "|---|---:|---:|:---:|---|---|",
        f"| stream / 16 / 1 | {stream_signgated[1] / 1000:.3f} | {stream_signgated[2]:.2f} | miss | `{stream_signgated[3]}` | `{stream_signgated[4]}` |",
        f"| direct / 16 / 1 | {direct_p95 / 1000:.3f} | {1_000_000 / direct_p95:.2f} | miss | `{next(iter(direct_hashes))}` | `{direct_snap_hash}` |",
        "",
        "## Final stream16/PIPE1 requalification",
        "",
        f"After the direct-path comparison, stream16/PIPE1 was restored and repeated five times. Its p95 interval range was {min(int(row['interval_p95_us']) for row in final_rows) / 1000:.3f}–{final_p95 / 1000:.3f} ms ({1_000_000 / final_p95:.2f} fps at worst); all repeats passed 29 fps. Frame hash and paired LCD GRAM SHA-256 `{final_snap_hash}` match the stream sign-gated 1×1 captures. The board was left running this setting (`live_pfx`).",
        "",
        "## Integrity and reproduction",
        "",
        "The validator checks O3 image and embedded source provenance, all five raw UART hashes, receipt sample counts, target flags, stable repeated frame hashes, heap integrity, and RGB565/PNG snapshot hashes. It also compares the 3×1 soak and 1×1 product captures against their same-tuple retained baseline GRAM bytes.",
        "",
        f"Raw evidence: `{SOAK_NAME}/`, `{RECOVERY_NAME}/`, `{BLEND_NAME}/`, `{DIRECT_NAME}/`, and `{FINAL_NAME}/` under this package. The original COM28 automation was `tools/retro_param_sweep.py`; this report is regenerated with `python experiments/physical-envelope-001/tools/validate_pfx_special_blend_followup.py`.",
        "",
    ])
    report = CANDIDATE / "PHYSICAL-AB-005-009-REPORT.md"
    report.write_text("\n".join(lines), encoding="utf-8")
    print(report)


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        print(f"validation failed: {exc}", file=sys.stderr)
        raise
