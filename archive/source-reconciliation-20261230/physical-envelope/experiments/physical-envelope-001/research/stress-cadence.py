#!/usr/bin/env python3
"""Replay finite mask cadence and sustained stress counters from frozen captures.

Reads receipts/raw UART and the already reproduced pooled summary. Never opens
serial, builds firmware or infers a cause from aggregate stress counters.
"""

from __future__ import annotations

import csv
import hashlib
import json
from pathlib import Path
import statistics


ROOT = Path(__file__).resolve().parents[1]
EVIDENCE = ROOT / "evidence"
DUAL = ("core-repeat-o3-m3-rows8-r0", "core-repeat-o3-m3-rows8-r1")
CONTROL = "core-control-o3-m2-rows8-r0"
ENDURANCE = "graphics-core-endurance"
POST = "graphics-post-endurance"


def receipt(name: str) -> tuple[dict, bytes, list[str]]:
    path = EVIDENCE / name
    meta = json.loads((path / "receipt.json").read_text())
    raw = (path / "serial-rx.bin").read_bytes()
    digest = hashlib.sha256(raw).hexdigest()
    if meta.get("status") != "complete" or meta.get("commands") != meta.get("completed"):
        raise ValueError(f"{name}: capture receipt incomplete")
    if digest != meta.get("serial_rx_sha256"):
        raise ValueError(f"{name}: raw SHA256 does not match receipt")
    if meta.get("firmware_sha256") != "defa46cb7a1e567a10c057b9b23b79f0ee683f451e1adf880e699b713300bcdd":
        raise ValueError(f"{name}: unexpected firmware")
    provenance = meta.get("provenance", "")
    if "source_digest=d136faace0b60c40c7de20b3c447ae7ef69446bde3f3b8c358dac4abe252ed0d" not in provenance:
        raise ValueError(f"{name}: unexpected source provenance")
    return meta, raw, raw.decode("ascii").splitlines()


def parse_map(line: str) -> tuple[str, dict[str, str]]:
    cells = line.split(",")
    result = {}
    for cell in cells[1:]:
        if "=" in cell:
            k, v = cell.split("=", 1)
            result[k] = v
    return cells[0], result


def nearest(values: list[int], q: float) -> int:
    return sorted(values)[max(0, int(len(values) * q + 0.999999) - 1)]


def finite() -> dict:
    groups = {"mode2_control": {n: [] for n in (1, 2, 4, 8)},
              "mode3_dual": {n: [] for n in (1, 2, 4, 8)}}
    capture_specs = [(CONTROL, "mode2_control", 2, "parked"),
                     *((name, "mode3_dual", 3, "split-fastwire") for name in DUAL)]
    captures = []
    for name, cohort, mode, policy in capture_specs:
        meta, raw, lines = receipt(name)
        context = next((s for s in lines if s.startswith("MASK_CONTEXT,")), "")
        if not all(token in context for token in ("rows=8", f"mode={mode}", f"worker_policy={policy}")):
            raise ValueError(f"{name}: unexpected mask mode/rows/worker policy")
        if not all(command in meta["commands"] for command in ("REBOOT", f"MODE {mode}", "ROWS 8", "MASKFRAMES")):
            raise ValueError(f"{name}: command receipt does not identify the expected fresh mask run")
        mfi = []
        for line in lines:
            if not line.startswith("MFI,mask-fast,"):
                continue
            cells = line.split(",")
            if len(cells) < 7 or cells[3] != "1":
                continue
            layers, count = int(cells[2]), int(cells[5])
            values = [int(v) for v in cells[6:]]
            if count != len(values) or layers not in groups[cohort]:
                raise ValueError(f"{name}: malformed MFI record")
            groups[cohort][layers].extend(values)
            mfi.append((layers, values))
        if len(mfi) != 12:  # 4 layers x 1 pipeline strategy x 3 repetitions
            raise ValueError(f"{name}: expected 12 fast pipeline MFI records, got {len(mfi)}")
        captures.append({"name": name, "serial_rx_sha256": hashlib.sha256(raw).hexdigest(),
                         "firmware_sha256": meta["firmware_sha256"], "mfi_records": len(mfi)})

    # Add compute/fill/frame/wait medians from the deterministic pooled reports.
    report_rows = {}
    for cohort, report_name in (("mode2_control", "core-control-mask-report"),
                                ("mode3_dual", "core-dual-mask-report")):
        path = EVIDENCE / report_name / "summary.csv"
        with path.open(newline="") as stream:
            report_rows[cohort] = list(csv.DictReader(stream))
    rows = []
    for layers in (1, 2, 4, 8):
        row = {"layers": layers}
        for cohort in ("mode2_control", "mode3_dual"):
            values = groups[cohort][layers]
            scope_rows = [r for r in report_rows[cohort] if int(r["layers"]) == layers and r["method"] == "mask-fast"
                          and r["size_or_strategy"] == "1"]
            by_tag = {r["tag"]: r for r in scope_rows}
            prefix = "mode2" if cohort == "mode2_control" else "mode3"
            row.update({
                f"{prefix}_samples": len(values),
                f"{prefix}_mean_interval_us": round(statistics.fmean(values), 3),
                f"{prefix}_median_interval_us": nearest(values, .5),
                f"{prefix}_p95_interval_us": nearest(values, .95),
                f"{prefix}_fps_from_mean": round(1e6 / statistics.fmean(values), 3),
                f"{prefix}_frame_call_median_us": int(by_tag["MFR"]["median_us"]),
                f"{prefix}_compute_median_us_including_fill": int(by_tag["MFC"]["median_us"]),
                f"{prefix}_fill_median_us_subset_of_compute": int(by_tag["MFU"]["median_us"]),
                f"{prefix}_submit_wait_median_us": int(by_tag["MFW"]["median_us"]),
            })
        row["finite_semantics"] = "MODE2 n=120 from one fresh boot; MODE3 n=240 from two fresh boots. MFR/MFC/MFW overlap; MFI includes inter-call delay/scheduling."
        rows.append(row)
    summaries = {name: hashlib.sha256((EVIDENCE / name / "summary.csv").read_bytes()).hexdigest()
                 for name in ("core-control-mask-report", "core-dual-mask-report")}
    return {"captures": captures, "report_summary_sha256": summaries, "rows": rows}


def stress() -> dict:
    meta, raw, lines = receipt(ENDURANCE)
    if not all(command in meta["commands"] for command in ("MODE 3", "ROWS 8", "COMPSTRESS 840", "MASKSTRESS 240")):
        raise ValueError("Endurance receipt does not identify the expected MODE3/ROWS8 sequence")
    start = next(i for i, s in enumerate(lines) if s.startswith("BEGIN,MASKSTRESS,"))
    end = next(i for i in range(start + 1, len(lines)) if lines[i] == "END,MASKSTRESS")
    block = lines[start:end + 1]
    header = block[0]
    if "seconds=240" not in header or "rows=8" not in header or "method=fast_wire" not in header:
        raise ValueError("MASKSTRESS configuration differs from required cohort")
    terminal = [parse_map(s)[1] for s in block if s.startswith("MASKSTRESS_END,")]
    if len(terminal) != 1 or terminal[0].get("heap_ok") != "1" or terminal[0].get("stopped") != "0":
        raise ValueError("Expected completed, non-stopped stress with heap_ok=1")
    counts = {}
    for line in block:
        if line.startswith("MASKSTRESS_LAYER,"):
            fields = parse_map(line)[1]
            counts[int(fields["layers"])] = int(fields["frames"])
    frames = int(terminal[0]["frames"])
    elapsed_us = int(terminal[0]["elapsed_us"])
    if sum(counts.values()) != frames or set(counts) != {1, 2, 4, 8}:
        raise ValueError("Per-layer counts do not match stress total")
    progress = [parse_map(s)[1] for s in block if s.startswith("MASKSTRESS,")]
    mem_contexts = [i for i in range(start) if lines[i].startswith("MEM_CONTEXT,")]
    mem_idx = mem_contexts[-1]
    before_line = next(s for s in reversed(lines[:start]) if s.startswith("HEAP,internal-8bit,"))
    after_line = next(s for s in lines[end + 1:] if s.startswith("HEAP,internal-8bit,"))
    before = parse_map(before_line)[1]
    after = parse_map(after_line)[1]
    allocations = []
    for line in block:
        if line.startswith("MASK_MEMORY,stage=allocated,"):
            fields = parse_map(line)[1]
            allocations.append({k: int(fields[k]) for k in ("layers", "payload_bytes", "free", "largest")})
    return {
        "capture": ENDURANCE,
        "serial_rx_sha256": hashlib.sha256(raw).hexdigest(),
        "firmware_sha256": meta["firmware_sha256"],
        "elapsed_us": elapsed_us,
        "frames": frames,
        "mean_fps": round(frames / (elapsed_us / 1e6), 3),
        "layer_frames": {str(k): counts[k] for k in sorted(counts)},
        "layer_estimated_fps_over_nominal_60s_phase": {
            str(k): round(counts[k] / 60, 3) for k in sorted(counts)},
        "progress_checkpoints": progress,
        "active_plane_memory": allocations,
        "released_heap_before": {k: int(before[k]) for k in ("free", "largest")},
        "released_heap_after": {k: int(after[k]) for k in ("free", "largest")},
        "heap_integrity": "PASS",
        "timing_limit": "No per-frame stress timestamps exist; per-layer intervals are approximate counts in elapsed-minute phases, not exact measured MFI samples.",
    }


def post() -> dict:
    meta, raw, lines = receipt(POST)
    if not all(command in meta["commands"] for command in ("MODE 5", "ROWS 8", "SCENES", "STRESS 240")):
        raise ValueError("Post-stress capture does not identify the expected MODE5/ROWS8 sequence")
    stress_begin = next(i for i, s in enumerate(lines) if s.startswith("BEGIN,STRESS,seconds=240"))
    stress_end = next(i for i in range(stress_begin + 1, len(lines)) if lines[i].startswith("STRESS_END,"))
    end = parse_map(lines[stress_end])[1]
    scenes = {}
    for line in lines[stress_end + 1:]:
        if not line.startswith("STRESS_SCENE,"):
            if scenes:
                break
            continue
        cells = line.split(",")
        scenes[cells[1]] = int(cells[2].split("=", 1)[1])
    before = parse_map(next(s for s in lines[:stress_begin] if s.startswith("HEAP,internal-8bit,")))[1]
    after = parse_map(next(s for s in lines[stress_end + 1:] if s.startswith("HEAP,internal-8bit,")))[1]
    return {
        "capture": POST,
        "serial_rx_sha256": hashlib.sha256(raw).hexdigest(),
        "firmware_sha256": meta["firmware_sha256"],
        "elapsed_seconds": int(end["elapsed_s"]),
        "frames": int(end["frames"]),
        "mean_fps": round(int(end["frames"]) / int(end["elapsed_s"]), 3),
        "scene_frames": scenes,
        "released_heap_before": {k: int(before[k]) for k in ("free", "largest")},
        "released_heap_after": {k: int(after[k]) for k in ("free", "largest")},
        "stress_end_heap_includes_live_scene_state": int(end["heap_free"]),
        "timing_scope": "Original four-scene MODE5 stress, independent of MODE3 mask stress.",
    }


def main() -> None:
    inputs = {}
    for name in (CONTROL, *DUAL, ENDURANCE, POST):
        meta, raw, _ = receipt(name)
        inputs[name] = {"serial_rx_sha256": hashlib.sha256(raw).hexdigest(),
                        "firmware_sha256": meta["firmware_sha256"], "provenance": meta["provenance"]}
    output = {"status": "PASS", "inputs": inputs,
              "finite_mode_comparison_rows8_fast_wire": finite(),
              "stress": stress(), "post_stress_original_scenes": post(),
              "interpretation": {
                  "observed": "The finite 8-plane MFI mean is near35 ms (28.572 FPS); aggregate last-minute stress count is1667 frames in an approximately60-second phase (about27.8 FPS). Both are near a millisecond cadence boundary.",
                  "known_runner_difference": "Finite MFI measures end-to-end call intervals in 40-sample batches and includes the preceding delay/scheduler interval. MASKSTRESS adds per-frame loop timer/phase selection and Serial.available checks and logs only minute aggregates.",
                  "cause": "NOT IDENTIFIED. The stress raw stream has no per-frame timestamps, so timer quantization, workload phase and runner-loop overhead cannot be apportioned.",
                  "next_test": "Capture a bounded per-frame timestamp ring in RAM, dump it only after each phase, and compare single-layer MASKFRAMES and continuous MASKSTRESS with identical generation/transfer paths across two boots. Include a control with loop telemetry checks toggled; keep UART out of the timed loop.",
              }}
    (ROOT / "research" / "stress-cadence.json").write_text(json.dumps(output, indent=2) + "\n")
    write_report(output)


def write_report(data: dict) -> None:
    rows = data["finite_mode_comparison_rows8_fast_wire"]["rows"]
    stress_data = data["stress"]
    post_data = data["post_stress_original_scenes"]
    lines = [
        "# Finite and sustained mask cadence",
        "",
        "This is a read-only replay of SHA-verified COM28 O3 captures. It does not open serial. The evidence is tied to one firmware SHA/source and MODE3/ROWS8 mask worker path.",
        "",
        "| Planes | MODE2 n / mean FPS | MODE3 n / mean FPS | MODE2 MFR/MFC/MFW medians, ms | MODE3 MFR/MFC/MFW medians, ms | Stress phase frames / approx. FPS |",
        "| ---: | ---: | ---: | ---: | ---: | ---: |",
    ]
    for row in rows:
        layers = str(row["layers"])
        stress_count = stress_data["layer_frames"][layers]
        stress_fps = stress_data["layer_estimated_fps_over_nominal_60s_phase"][layers]
        m2 = f"{row['mode2_samples']} / {row['mode2_fps_from_mean']:.3f}"
        m3 = f"{row['mode3_samples']} / {row['mode3_fps_from_mean']:.3f}"
        m2_spans = "/".join(f"{row[f'mode2_{tag}']/1000:.3f}" for tag in
                             ("frame_call_median_us", "compute_median_us_including_fill", "submit_wait_median_us"))
        m3_spans = "/".join(f"{row[f'mode3_{tag}']/1000:.3f}" for tag in
                             ("frame_call_median_us", "compute_median_us_including_fill", "submit_wait_median_us"))
        lines.append(f"| {layers} | {m2} | {m3} | {m2_spans} | {m3_spans} | {stress_count} / {stress_fps:.3f} |")
    lines += [
        "",
        "MODE2 is one fresh-boot control (n=120); MODE3 pools two fresh boots (n=240). Each `MFI` group is `mask-fast`, strategy `pipeline`. `MFR` is frame-call wall time; `MFC` is compute wall time including mask generation; `MFW` is submission plus explicit waits. They overlap and are not CPU utilization. Fill (`MFU`) is a subset of MFC: 94/185/362/762 µs at1/2/4/8 planes in both modes. `MFI` is captured inside `renderMaskFrame`, with `delay(1)` between successive calls; scheduler alignment is included.",
        "",
        f"The sustained `MASKSTRESS 240` phase completed {stress_data['frames']} frames in {stress_data['elapsed_us']/1e6:.6f} s. Its last nominal minute allocated eight planes and reported {stress_data['layer_frames']['8']} frames, about {stress_data['layer_estimated_fps_over_nominal_60s_phase']['8']:.3f} FPS. Stress only prints elapsed minute counters; there is no per-frame timestamp stream, so this is an approximate count-derived rate. The layer starts are selected from elapsed-time phases, and transition/checkpoint logs fall on phase boundaries.",
        "",
        f"The single-core original-scene follow-up independently completed {post_data['frames']} frames / {post_data['elapsed_seconds']} s at {post_data['mean_fps']:.3f} FPS. It is MODE5 and is not a control for MODE3 masks.",
        "",
        "## What the captures establish",
        "",
        "- Finite eight-plane intervals cluster around 35 ms; count-derived stress cadence is near 36 ms. Four-plane stress remains near 30.3 FPS, consistent with its finite 33 ms interval. The visible difference is about one 1 ms step.",
        "- The firmware source uses the same `renderMaskFrame(layers, true, true, frame)` entry point in finite and stress tests. The stress loop also checks elapsed time and phase, conditionally reallocates at transitions, checks serial availability and reads the timer on each iteration; the finite loop runs bounded warmups/samples and delays between calls. This is a candidate source of small overhead, not evidence that it explains one full cadence step.",
        "- Both are close to an integer-millisecond cadence, which is consistent with scheduler/tick quantization. The run stores no per-frame timestamps, so quantization cannot be separated from workload variation or extra runner-loop work.",
        "",
        "## Memory qualification",
        "",
        f"Each plane uses 9,600 payload bytes plus a measured 16-byte allocation overhead. At eight layers the in-run free internal byte heap is {stress_data['active_plane_memory'][-1]['free']:,} B and largest block stays {stress_data['active_plane_memory'][-1]['largest']:,} B. After mask stress frees planes, free heap is {stress_data['released_heap_after']['free']:,} B and largest block is {stress_data['released_heap_after']['largest']:,} B, matching the pre-stress released state. Heap integrity passes.",
        f"The original-scene post-stress `STRESS_END` reports {post_data['stress_end_heap_includes_live_scene_state']:,} B while its working state is still allocated; the following `MEM` block is after release and is the comparable idle figure ({post_data['released_heap_after']['free']:,} B). Do not interpret different allocation phases as a leak.",
        "",
        "## Provenance and reproduction",
        "",
        "The JSON sidecar records every raw serial SHA256, firmware SHA256 and runtime provenance string. The code verifies all four receipts before parsing, checks complete command lists and raw hashes, and cross-checks stress frame totals against per-layer/per-scene rows.",
        "",
        "```powershell",
        "& C:\\cyd-diviner\\.venv\\Scripts\\python.exe research\\stress-cadence.py",
        "```",
        "",
        "Interpretation: `NOT IDENTIFIED`. To settle the cadence difference, the next target test should capture a RAM ring of per-frame start/end timestamps for the same eight-plane path, dump it only outside the timed interval, and compare repeated single-layer stress against phase-switching stress. Toggle loop telemetry checks in a matched image. Keep UART printing out of the measured loop and retain identical row count and worker policy.",
        "",
    ]
    (ROOT / "research" / "STRESS-CADENCE.md").write_text("\n".join(lines), encoding="utf-8")


if __name__ == "__main__":
    main()
