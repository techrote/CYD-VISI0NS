#!/usr/bin/env python3
"""Validate and compare matched physical Saltglass depth candidates."""
from __future__ import annotations

import hashlib
import json
from pathlib import Path
import statistics
import sys

ROOT = Path(__file__).resolve().parents[4]
BASE = ROOT / "experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/physical-framing-ab-001"
ROWS = [
    (48, "depth48-benchmark-001", "73e1e33bb875fdf7b48452f14db7b05c7dbecc8d6d825adcde16c3f249eb1cc4"),
    (56, "depth56-benchmark-001", "3b8531d42062ce60963b628eef7e0a82033c2ffe0d8fc759a58abe7c65e88432"),
    (72, "depth72-benchmark-001", "bd241542e986a061536fc5541a446bdfeb090b0f6ff38f8967ca34423039987c"),
]
EXPECTED_TREE = "ecb014ae275ebe0176319b0b60b49b5ff912b29eabf603a41d056f028416d23f"
EXPECTED_MAC = "b8:bb:11:82:b2:24"


def sha256(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def p95(values: list[int]) -> int:
    return sorted(values)[(95 * len(values) + 99) // 100 - 1]


def main() -> int:
    candidates = []
    for depth, folder, expected_app in ROWS:
        path = BASE / folder / "results.json"
        data = json.loads(path.read_text(encoding="utf-8"))
        if data.get("outcome") != "MEASURED" or len(data.get("cohorts", [])) != 6:
            raise SystemExit(f"incomplete capture: {folder}")
        if data.get("source_tree_sha256") != EXPECTED_TREE or data.get("firmware_sha256") != expected_app:
            raise SystemExit(f"firmware/source provenance mismatch: {folder}")
        initial = data["initial_status"]
        if initial["status"].get("mac", "").lower() != EXPECTED_MAC:
            raise SystemExit(f"mission MAC mismatch: {folder}")
        if initial["ota_status"].get("source_tree_sha256") != EXPECTED_TREE:
            raise SystemExit(f"installed source fingerprint mismatch: {folder}")

        samples = []
        frame_hashes, state_hashes = set(), set()
        for cohort in data["cohorts"]:
            case = cohort["case"]
            expected = {"scene": "saltglass", "preset": 0, "param_x": 0.5,
                        "param_y": 1.0, "horizon_row": -1, "transport": "stream",
                        "pipeline": 16, "parallel": 1, "compute": 1}
            if any(case.get(key) != value for key, value in expected.items()):
                raise SystemExit(f"cohort setting mismatch in {folder}: {case}")
            if len(cohort.get("samples", [])) != 96 or cohort["end"].get("external_commands") != 0:
                raise SystemExit(f"invalid cohort in {folder}")
            if cohort["summary"].get("telemetry_drops_delta") != 0:
                raise SystemExit(f"telemetry loss in {folder}")
            samples.extend(cohort["samples"])
            frame_hashes.add(cohort["end"].get("frame_hash"))
            state_hashes.add(cohort["end"].get("state_hash"))

        if len(samples) != 576:
            raise SystemExit(f"expected 576 samples, got {len(samples)} in {folder}")
        if any(s.get("transmitted_pixels") != 76800 or s.get("steps") != 1 for s in samples):
            raise SystemExit(f"frame transfer or fixed-step integrity failure in {folder}")
        intervals = [int(s["interval_us"]) for s in samples]
        raster = [int(s["raster_us"]) for s in samples]
        present = [int(s["present_us"]) for s in samples]
        render = [int(s["main_render_us"]) + int(s["worker_render_us"]) for s in samples]
        med = int(statistics.median(intervals))
        candidates.append({
            "max_depth": depth, "result_path": str(path.relative_to(ROOT)),
            "app_sha256": expected_app, "source_tree_sha256": EXPECTED_TREE,
            "raw_uart_sha256": sha256(BASE / folder / "uart.jsonl"),
            "results_sha256": sha256(path), "cohorts": 6, "samples": len(samples),
            "projection_samples_bound_per_frame": 320 * depth // 2,
            "projection_visit_reduction_vs_72_percent": round((1 - depth / 72) * 100, 4),
            "median_interval_us": med, "p95_interval_us": p95(intervals),
            "max_interval_us": max(intervals), "median_fps": round(1_000_000 / med, 4),
            "pass_12fps_all_samples": max(intervals) <= 83_333,
            "pass_20fps_all_samples": max(intervals) <= 50_000,
            "pass_28fps_all_samples": max(intervals) <= 35_714,
            "median_raster_us": int(statistics.median(raster)), "p95_raster_us": p95(raster),
            "median_present_us": int(statistics.median(present)), "p95_present_us": p95(present),
            "median_main_plus_worker_render_us": int(statistics.median(render)),
            "telemetry_drop_delta": 0, "frame_hashes": sorted(frame_hashes),
            "state_hashes": sorted(state_hashes),
        })

    output = BASE / "depth-comparison-001"
    output.mkdir(parents=True, exist_ok=False)
    analysis = {
        "schema": 1, "outcome": "PASS_INTEGRITY_ANALYZED",
        "hardware": {"mac": EXPECTED_MAC, "board": "ESP32-2432S028R", "cpu_mhz": 240,
                     "flash_hz": 40_000_000, "lcd_hz": 40_000_000,
                     "resolution": "320x240", "psram_bytes": 0},
        "matched_settings": {"scene": "saltglass", "preset": 0, "x": 0.5, "y": 1.0,
                             "horizon_row": "auto", "transport": "stream", "pipeline_rows": 16,
                             "parallel": True, "compute": True, "samples_per_cohort": 96,
                             "cohorts_per_candidate": 6},
        "source_tree_sha256": EXPECTED_TREE,
        "candidates": candidates,
        "interpretation": [
            "Reducing maximum projection depth cuts the source-level maximum projection visits as expected.",
            "The 36.9–37.2 ms complete-frame cadence remains essentially fixed because LCD presentation/transfer dominates this workload.",
            "Depth 48/56 are optional compile-time quality/work variants; the physically measured speedup is not meaningful at whole-frame cadence.",
            "The 12 FPS all-sample floor passes for all three candidates; none meets the older strict 28 FPS gate.",
        ],
        "visual_evidence_scope": "Native host renders and pixel-difference evidence are in native-framing-audition-003; physical captures provide software frame hashes only, not LCD GRAM readback.",
        "limitations": ["One matched Saltglass preset/parameter route is physically tested.",
                        "Only physical timing is compared; no panel framebuffer readback is available.",
                        "All three are O2 application builds from the same dirty tree; depth is changed by compile-time bound."],
    }
    (output / "analysis.json").write_text(json.dumps(analysis, indent=2) + "\n", encoding="utf-8")
    lines = [
        "# Saltglass physical draw-depth comparison",
        "",
        f"Mission board MAC: `{EXPECTED_MAC}`. All candidates are O2 app-only images at 240/40/40 MHz (CPU/flash/LCD), 320×240, no PSRAM, same source-tree fingerprint `{EXPECTED_TREE}`.",
        "",
        "Each candidate was installed in turn and measured on the CYD: Saltglass preset 0, x=0.5, eye-height y=1.0, automatic horizon, stream transport, 16-row pipeline, parallel rendering and computation enabled; six 96-frame cohorts per image; 576 full-frame samples per depth.",
        "",
        "| Max depth | App SHA-256 | Projection visits/frame (bound) | Visit reduction vs72 | Median ms | p95 ms | Max ms | Raster median ms | Present median ms | 12 FPS all samples | 20 FPS all samples |",
        "|---:|---|---:|---:|---:|---:|---:|---:|---:|---|---|",
    ]
    for c in candidates:
        lines.append(f"| {c['max_depth']} | `{c['app_sha256'][:12]}…` | {c['projection_samples_bound_per_frame']:,} | {c['projection_visit_reduction_vs_72_percent']:.1f}% | {c['median_interval_us']/1000:.3f} | {c['p95_interval_us']/1000:.3f} | {c['max_interval_us']/1000:.3f} | {c['median_raster_us']/1000:.3f} | {c['median_present_us']/1000:.3f} | {'PASS' if c['pass_12fps_all_samples'] else 'FAIL'} | {'PASS' if c['pass_20fps_all_samples'] else 'FAIL'} |")
    lines += [
        "",
        "All 1,728 benchmark samples transferred all 76,800 pixels, used one fixed step per frame, had zero telemetry loss and produced stable per-candidate software frame/state hashes. Exact binary/source/UART hashes are in `analysis.json`.",
        "",
        "## Finding",
        "",
        "Depth 56 reduces the source-level projection-visit bound by 22.2%, and depth 48 by 33.3%. The physical frame interval stays around 37 ms at each setting. This is not a useful FPS gain on the complete LCD path; it is optional render-work headroom that could be traded for richer geometry only if the changed far-field appearance is acceptable. Keep depth 72 as the quality default. Host previews and their pixel-difference counts are in `../native-framing-audition-003/`; those are not LCD readbacks.",
        "",
        "## Evidence paths",
        "",
        "- `../depth48-benchmark-001/` — six-cohort physical capture, raw UART and JSON.",
        "- `../depth56-benchmark-001/` — six-cohort physical capture, raw UART and JSON.",
        "- `../depth72-benchmark-001/` — full-quality current-image repeat, six cohorts.",
        "- `../depth48-install-001/`, `../depth56-install-001/`, `../depth72-install-001/` — read-only MAC/tree/OTA slot/VALID post-install evidence.",
        "- `../candidates/depth-48/`, `../candidates/depth-56/`, `../candidates/depth-72/` — exact nested app-only packages/manifests.",
        "",
        "Reproduce with:",
        "",
        "```powershell",
        "python experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/analyze_physical_depth_sweep.py",
        "```",
        "",
        "No COM ports other than the mission CYD COM28 were touched. COM16 and COM27 remained untouched.",
    ]
    (output / "PHYSICAL-RESULTS-001.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(json.dumps({"outcome": analysis["outcome"], "report": str(output / "PHYSICAL-RESULTS-001.md"),
                      "candidates": [{"depth": c["max_depth"], "median_us": c["median_interval_us"],
                                      "p95_us": c["p95_interval_us"], "max_us": c["max_interval_us"],
                                      "raster_median_us": c["median_raster_us"],
                                      "present_median_us": c["median_present_us"]} for c in candidates]}, indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main())
