"""Build native PR28/30-36 FX atlases and closed-campaign baseline reports.

This tool reads archived oracle PNGs and closed capture artifacts only. It never
opens a serial port, invokes the target, or changes firmware/runtime inputs.
"""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import math
import os
import re
from collections import defaultdict
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
PACKET = HERE.parent
ROOT = PACKET.parents[3]
CATALOG = PACKET / "catalog.json"
PR_PACKS = {28: "Atlas", 30: "Strata", 31: "Volume", 32: "Kinetic",
            33: "Aether", 34: "Hydrosphere", 35: "Nimbus", 36: "Radiance"}
PR_ORDER = tuple(PR_PACKS)
PHASES = ("sim_us", "raster_us", "prepare_us", "wait_us", "present_us")
PEER = PACKET.parents[1] / "research/pr-scenes-028-036/rig-peer-review-001"
INK = "#e7edf4"
MUTED = "#aebbc8"
BG = "#111923"
PANEL = "#1c2835"
RULE = "#324353"


def sha(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(block)
    return h.hexdigest()


def read_json(path: Path) -> dict:
    return json.loads(path.read_text(encoding="utf-8"))


def demand(test: bool, message: str) -> None:
    if not test:
        raise ValueError(message)


def rel_link(base: Path, target: Path) -> str:
    return os.path.relpath(target, base).replace("\\", "/")


def rank(values: list[int], fraction: float) -> int:
    return sorted(values)[max(0, math.ceil(len(values) * fraction) - 1)]


def load_catalog() -> list[dict]:
    rows = read_json(CATALOG)["presets"]
    demand(len(rows) == 72, "catalog must contain the complete 72-preset roster")
    demand({row["donor_pr"] for row in rows} == set(PR_ORDER), "unexpected PR roster")
    return rows


def font(size: int = 14, bold: bool = False):
    candidates = ["arialbd.ttf", "Arial Bold.ttf"] if bold else ["arial.ttf", "Arial.ttf"]
    for candidate in candidates:
        try:
            return ImageFont.truetype(candidate, size=size)
        except OSError:
            pass
    return ImageFont.load_default()


def put_text(draw: ImageDraw.ImageDraw, xy: tuple[int, int], text: str,
             fill: str = INK, size: int = 14, bold: bool = False) -> None:
    draw.text(xy, text, fill=fill, font=font(size, bold))


def oracle_records(manifest_path: Path, profile: str | None = None) -> tuple[dict, dict]:
    manifest_path = manifest_path.resolve()
    manifest = read_json(manifest_path)
    if profile:
        demand(manifest.get("profile") == profile,
               f"expected {profile} oracle manifest, got {manifest.get('profile')}")
    records = manifest.get("records", [])
    demand(len(records) == 72, "oracle manifest must hold 72 native endpoint frames")
    index = {(r["scene"], r["preset"]): r for r in records}
    demand(len(index) == 72, "oracle manifest contains duplicate/missing scene presets")
    return manifest, index


def draw_atlas(manifest_path: Path, dest: Path, tag: str,
               expected_profile: str | None = None) -> list[Path]:
    """Create eight 3x3 sheets and one full-size 72-cell index sheet.

    RGB images are placed pixel-for-pixel from the PNG files in the oracle
    manifest. All titles occupy bands outside the 320x240 image rectangles.
    """
    catalog = load_catalog()
    manifest_path = manifest_path.resolve()
    manifest, index = oracle_records(manifest_path, expected_profile)
    dest.mkdir(parents=True, exist_ok=True)
    by_pr: dict[int, list[dict]] = {pr: [] for pr in PR_ORDER}
    for row in catalog:
        rec = index[(row["scene"], row["preset"])]
        png = manifest_path.parent / rec["png"]
        demand(sha(png) == rec["png_sha256"], f"oracle PNG hash mismatch: {png.name}")
        with Image.open(png) as im:
            demand(im.size == (320, 240), f"native frame dimensions differ: {png.name}")
        by_pr[row["donor_pr"]].append(row)

    outputs: list[Path] = []
    # One scene per row; columns are the three presets. Human labels remain
    # outside each native image rectangle.
    for pr in PR_ORDER:
        rows = sorted(by_pr[pr], key=lambda r: (r["scene"], r["preset"]))
        scenes = sorted({r["scene"] for r in rows})
        demand(len(scenes) == 3 and len(rows) == 9, f"PR{pr} is not 3 scenes x 3 presets")
        left, top, col_w, title_h, col_h, cap_h, row_h = 176, 18, 320, 30, 28, 26, 266
        w, h = left + 3 * col_w + 18, top + title_h + col_h + 3 * row_h + 18
        im = Image.new("RGB", (w, h), BG)
        d = ImageDraw.Draw(im)
        put_text(d, (left, top), f"PR{pr}  {PR_PACKS[pr]}  |  {tag}", size=18, bold=True)
        put_text(d, (left, top + title_h), "P0", MUTED, 13, True)
        put_text(d, (left + col_w, top + title_h), "P1", MUTED, 13, True)
        put_text(d, (left + 2 * col_w, top + title_h), "P2", MUTED, 13, True)
        for scene_i, scene in enumerate(scenes):
            y = top + title_h + col_h + scene_i * row_h
            row_for_scene = [r for r in rows if r["scene"] == scene]
            put_text(d, (12, y + 98), scene, INK, 12, True)
            for row in row_for_scene:
                rec = index[(scene, row["preset"])]
                x = left + row["preset"] * col_w
                with Image.open(manifest_path.parent / rec["png"]) as source:
                    im.paste(source.convert("RGB"), (x, y))
                d.rectangle((x, y, x + 319, y + 239), outline=RULE, width=1)
                caption = f"{row['name']}  ·  palette {row['palette']}"
                put_text(d, (x + 4, y + 242), caption[:48], MUTED, 12)
        out = dest / f"pr-{pr:02d}-{PR_PACKS[pr].lower()}.png"
        im.save(out, optimize=True)
        outputs.append(out)

    # Full 72 sheet: eight PR bands, nine native cells across each band.
    # Each native frame is exactly 320x240; the 26px scene/preset caption sits
    # above its panel and is not baked into that frame.
    cols, cell_w, cap_h, cell_h, heading_h = 9, 320, 26, 240 + 26, 30
    gap = 12
    w = cols * cell_w
    h = 18 + len(PR_ORDER) * (heading_h + cell_h + gap) + 8
    sheet = Image.new("RGB", (w, h), BG)
    d = ImageDraw.Draw(sheet)
    y0 = 14
    for pr in PR_ORDER:
        put_text(d, (6, y0), f"PR{pr}  {PR_PACKS[pr]}", INK, 16, True)
        y0 += heading_h
        rows = sorted(by_pr[pr], key=lambda r: (r["scene"], r["preset"]))
        for row_i, row in enumerate(rows):
            rec = index[(row["scene"], row["preset"])]
            x = row_i * cell_w
            caption = f"{row['scene']}  P{row['preset']}  ·  {row['name']}"
            put_text(d, (x + 3, y0), caption[:54], MUTED, 11)
            with Image.open(manifest_path.parent / rec["png"]) as source:
                sheet.paste(source.convert("RGB"), (x, y0 + cap_h))
            d.rectangle((x, y0 + cap_h, x + 319, y0 + cap_h + 239), outline=RULE, width=1)
        y0 += cell_h + gap
    out = dest / "all-72-native.png"
    sheet.save(out, optimize=True)
    outputs.append(out)

    atlas_manifest = {
        "scope": "Native host software oracle atlas; RGB565 frames placed pixel-for-pixel; no LCD GRAM/optical claim",
        "tag": tag,
        "profile": manifest.get("profile"),
        "source_manifest": str(manifest_path),
        "source_manifest_sha256": sha(manifest_path),
        "source_commit": manifest.get("package_source_commit"),
        "source_tree_sha256": manifest.get("package_source_tree_sha256"),
        "firmware_sha256": manifest.get("package_image_sha256"),
        "generator": {"path": str(Path(__file__).resolve()), "sha256": sha(Path(__file__).resolve())},
        "record_count": len(index),
        "native_frame_size": [320, 240],
        "outputs": [{"path": p.name, "sha256": sha(p), "bytes": p.stat().st_size,
                     "size": list(Image.open(p).size)} for p in outputs],
    }
    atlas_path = dest / "atlas-manifest.json"
    atlas_path.write_text(json.dumps(atlas_manifest, indent=2) + "\n", encoding="utf-8")
    return outputs + [atlas_path]


def validate_closed(profile: str, capture_dir: Path, analysis_path: Path,
                    oracle_path: Path) -> tuple[dict, dict, dict, dict]:
    capture_dir = capture_dir.resolve()
    results_path, uart_path = capture_dir / "results.json", capture_dir / "uart.jsonl"
    analysis_path, oracle_path = analysis_path.resolve(), oracle_path.resolve()
    data, analysis = read_json(results_path), read_json(analysis_path)
    demand(data.get("profile") == profile, f"{profile}: capture profile mismatch")
    expected_outcome = "MEASURED" if profile == "fixed" else "CAPTURED_PENDING_NATIVE"
    demand(data.get("outcome") == expected_outcome and data.get("finished_utc"),
           f"{profile}: closed capture required; partial captures are refused")
    demand(analysis.get("outcome") == "TIMING_AND_NATIVE_EVIDENCE_VALID" and
           analysis.get("profile") == profile, f"{profile}: strict analysis is not closed PASS")
    demand(len(analysis.get("groups", [])) == 72 and
           analysis.get("cohorts") == 72 and analysis.get("samples") == 6912,
           f"{profile}: strict analysis must cover 72 x 96 measured samples")
    demand(len(data.get("cohorts", [])) == 72, f"{profile}: all 72 raw cohorts are required")
    result_hash, uart_hash = sha(results_path), sha(uart_path)
    demand(analysis.get("results_sha256") == result_hash, f"{profile}: analysis/raw results hash mismatch")
    demand(analysis.get("uart_sha256") == uart_hash and data.get("raw_uart_sha256") == uart_hash,
           f"{profile}: raw UART binding mismatch")
    package = data["rig_package"]
    demand(package.get("source_dirty") is False, f"{profile}: firmware package is dirty")
    initial = data.get("initial_status", {})
    status, ota = initial.get("status", {}), initial.get("ota_status", {})
    demand(status.get("board") == "ESP32-2432S028R-ILI9341" and
           status.get("chip") == "ESP32-D0WD-V3" and status.get("mac") == "b8:bb:11:82:b2:24" and
           status.get("cores") == 2 and status.get("cpu_mhz") == 240 and
           status.get("lcd_hz") == 40000000 and status.get("width") == 320 and
           status.get("height") == 240 and status.get("psram_bytes") == 0 and
           status.get("source_dirty") is False and
           status.get("source") == package.get("source_commit", "")[:12],
           f"{profile}: physical board/build identity does not match the pinned target")
    demand(ota.get("source_commit") == package.get("source_commit") and
           ota.get("source_tree_sha256") == package.get("source_tree_sha256") and
           ota.get("running_offset") == ota.get("selected_offset") == 0x190000 and
           ota.get("image_state") == 2 and ota.get("state_result") == 0 and
           ota.get("qualification_reject") is False,
           f"{profile}: installed VALID OTA identity/offset does not match the app image")
    demand(data.get("rig_installation", {}).get("self_test_pass") is True,
           f"{profile}: retained installation first-frame self-test is not PASS")
    manifest, oracle_index = oracle_records(oracle_path, profile)
    demand(manifest.get("package_image_sha256") == package.get("image_sha256") and
           manifest.get("package_source_tree_sha256") == package.get("source_tree_sha256"),
           f"{profile}: oracle/package identity mismatch")
    if profile == "trace":
        demand(manifest.get("capture_results_sha256") == result_hash and
               manifest.get("capture_uart_sha256") == uart_hash,
               "trace oracle manifest is not bound to this closed capture")
    return data, analysis, manifest, oracle_index


def extract_case_samples(data: dict, profile: str) -> tuple[dict, dict]:
    by_case: dict[tuple[str, int], list[dict]] = defaultdict(list)
    raw_cases: dict[tuple[str, int], list[dict]] = defaultdict(list)
    for cohort in data["cohorts"]:
        case = cohort["case"]
        key = (case["scene"], case["preset"])
        demand(len(cohort.get("samples", [])) == 96, f"{profile}: incomplete sample case {key}")
        by_case[key].extend(cohort["samples"])
        raw_cases[key].append(cohort)
    demand(len(by_case) == 72 and all(len(v) >= 96 for v in by_case.values()),
           f"{profile}: missing preset samples")
    return by_case, raw_cases


def validated_trace_counters(analysis: dict, data: dict) -> dict[tuple[str, int], dict]:
    rows = analysis.get("trace_counters", [])
    demand(len(rows) == 72, "trace analysis must have 72 per-preset accumulator counter rows")
    index = {(r["scene"], r["preset"]): r for r in rows}
    demand(len(index) == 72, "duplicate or missing trace counter keys")
    cohorts = {(c["case"]["scene"], c["case"]["preset"]): c for c in data["cohorts"]}
    demand(len(cohorts) == 72 and set(cohorts) == set(index), "trace counter/raw cohort roster mismatch")
    for key, row in index.items():
        cohort = cohorts[key]
        begin, end = cohort["begin"], cohort["end"]
        expected = {
            "measured_steps": end["app_step_end"] - end["app_step_collect_begin"],
            "measured_dropped_steps": end["dropped_steps_end"] - end["dropped_steps_collect_begin"],
            "measured_clamped_simulation_us": end["clamped_simulation_us_end"] - end["clamped_simulation_us_collect_begin"],
            "whole_trace_dropped_steps": end["dropped_steps_end"] - begin["dropped_steps_begin"],
            "whole_trace_clamped_simulation_us": end["clamped_simulation_us_end"] - begin["clamped_simulation_us_begin"],
        }
        for field, value in expected.items():
            demand(row.get(field) == value, f"trace counter/raw endpoint mismatch {key}: {field}")
    return index


def summarize_case(samples: list[dict]) -> dict:
    intervals = [s["interval_us"] for s in samples]
    return {
        "samples": len(samples),
        "avg_fps": 1_000_000 * len(intervals) / sum(intervals),
        "p95_us": rank(intervals, .95), "p99_us": rank(intervals, .99),
        "worst_us": max(intervals),
        "pass20": sum(v <= 1_000_000 / 20 for v in intervals),
        "pass24": sum(v <= 1_000_000 / 24 for v in intervals),
        "pass30": sum(v <= 1_000_000 / 30 for v in intervals),
        "min_heap": min(s["heap_free"] for s in samples),
        "min_largest": min(s["largest_block"] for s in samples),
    }


def phase_rows(data: dict, profile: str) -> dict[int, dict[str, list[int]]]:
    result: dict[int, dict[str, list[int]]] = {pr: defaultdict(list) for pr in PR_ORDER}
    for cohort in data["cohorts"]:
        pr = cohort["case"]["donor_pr"]
        for sample in cohort["samples"]:
            for phase in PHASES:
                result[pr][phase].append(sample[phase])
    return result


def overall_rows(data: dict, by_case: dict, raw_cases: dict) -> dict[int, dict]:
    catalog = load_catalog()
    by_pr: dict[int, list[dict]] = {pr: [] for pr in PR_ORDER}
    row_lookup = {(r["scene"], r["preset"]): r for r in catalog}
    for key, samples in by_case.items():
        by_pr[row_lookup[key]["donor_pr"]].append((key, samples))
    summaries = {}
    for pr in PR_ORDER:
        entries = by_pr[pr]
        intervals = [s["interval_us"] for _, samples in entries for s in samples]
        preset_fps = [summarize_case(samples)["avg_fps"] for _, samples in entries]
        cohorts = [c for key, _ in entries for c in raw_cases[key]]
        statuses = [c.get("post_status", {}).get("status", {}) for c in cohorts]
        fixed_arena = [s.get("arena_used") for s in statuses if type(s.get("arena_used")) is int]
        capacities = [s.get("arena_capacity") for s in statuses if type(s.get("arena_capacity")) is int]
        owners = [s.get("loop_stack_hwm_bytes") for s in statuses if type(s.get("loop_stack_hwm_bytes")) is int]
        workers = [s.get("worker_stack_hwm_bytes") for s in statuses if type(s.get("worker_stack_hwm_bytes")) is int]
        n = len(intervals)
        summaries[pr] = {
            "pooled_avg_fps": 1_000_000 * n / sum(intervals),
            "preset_avg_min": min(preset_fps), "preset_avg_max": max(preset_fps),
            "preset_count": len(entries), "samples": n,
            "p95_us": rank(intervals, .95), "p99_us": rank(intervals, .99),
            "worst_us": max(intervals), "min_fps": 1_000_000 / max(intervals),
            "pass20": sum(x <= 1_000_000 / 20 for x in intervals),
            "pass24": sum(x <= 1_000_000 / 24 for x in intervals),
            "pass30": sum(x <= 1_000_000 / 30 for x in intervals),
            "min_heap_free": min(s["heap_free"] for _, xs in entries for s in xs),
            "min_largest_block": min(s["largest_block"] for _, xs in entries for s in xs),
            "max_arena_used": max(fixed_arena) if fixed_arena else None,
            "arena_capacity": max(capacities) if capacities else None,
            "min_owner_stack_hwm": min(owners) if owners else None,
            "min_worker_stack_hwm": min(workers) if workers else None,
        }
    return summaries


def write_csv(path: Path, rows: list[dict]) -> None:
    demand(bool(rows), f"no rows for {path.name}")
    with path.open("w", newline="", encoding="utf-8-sig") as stream:
        writer = csv.DictWriter(stream, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)


def validate_markdown_links(path: Path) -> None:
    """Fail report generation if a local Markdown link is broken."""
    body = path.read_text(encoding="utf-8")
    for target in re.findall(r"\]\(([^)]+)\)", body):
        if target.startswith(("https://", "http://", "mailto:", "#")):
            continue
        local = target.split("#", 1)[0]
        if local:
            demand((path.parent / local).resolve().exists(),
                   f"broken report link in {path.name}: {target}")


def ms(value: int | float | None) -> str:
    return "—" if value is None else f"{value / 1000:.2f}"


def kb(value: int | None) -> str:
    return "—" if value is None else f"{value / 1024:.1f}"


def pct(n: int, total: int) -> str:
    return f"{100 * n / total:.1f}%"


def build_report(args: argparse.Namespace) -> list[Path]:
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    fixed_data, fixed_analysis, fixed_native, fixed_oracle_index = validate_closed(
        "fixed", args.fixed_capture, args.fixed_analysis, args.fixed_oracles)
    trace_data, trace_analysis, trace_native, trace_oracle_index = validate_closed(
        "trace", args.trace_capture, args.trace_analysis, args.trace_oracles)
    pkg = fixed_data["rig_package"]
    demand(pkg == trace_data["rig_package"], "fixed and trace package identities differ")
    fixed_peer_path = PEER / "fixed-replay-001.json"
    trace_peer_path = PEER / "trace-replay-001.json"
    freeze_peer_path = PEER / "trace-source-freeze-replay-001.json"
    fixed_peer, trace_peer, freeze_peer = (read_json(p) for p in (fixed_peer_path, trace_peer_path, freeze_peer_path))
    for profile, peer, capture_dir, oracle_path in (
            ("fixed", fixed_peer, args.fixed_capture.resolve(), args.fixed_oracles.resolve()),
            ("trace", trace_peer, args.trace_capture.resolve(), args.trace_oracles.resolve())):
        demand(peer.get("outcome") == "PASS" and peer.get("profile") == profile and
               peer.get("audit_outcome") == "TIMING_AND_NATIVE_EVIDENCE_VALID" and
               peer.get("cohorts") == 72 and peer.get("samples") == 6912,
               f"{profile}: independent offline peer replay is not a 72x96 PASS")
        demand(peer.get("capture_results_sha256") == sha(capture_dir / "results.json") and
               peer.get("capture_uart_sha256") == sha(capture_dir / "uart.jsonl") and
               peer.get("native_manifest", {}).get("sha256") == sha(oracle_path),
               f"{profile}: independent peer replay is not bound to these raw/native inputs")
    demand(freeze_peer.get("outcome") == "PASS" and
           freeze_peer.get("capture_profile") == "trace" and
           freeze_peer.get("wrapper_outcome") == "CAPTURE_AND_SOURCE_FREEZE_PASS" and
           freeze_peer.get("source_files") == 11 and
           freeze_peer.get("snapshot_file_set_matches") is True and
           freeze_peer.get("all_snapshot_and_mtime_checks_pass") is True and
           freeze_peer.get("changed_sources") == [] and
           freeze_peer.get("firmware_fingerprint_matches") is True,
           "trace: independent source-freeze receipt did not pass")
    wrapper_dir = args.trace_capture.resolve().parent / "trace-072-001-tools"
    wrapper_receipt = read_json(wrapper_dir / "receipt.json")
    freeze_child_log = wrapper_dir / "child-output.log"
    demand(wrapper_receipt.get("outcome") == "CAPTURE_AND_SOURCE_FREEZE_PASS" and
           sha(freeze_child_log) == freeze_peer.get("child_output_sha256"),
           "trace: frozen-launcher receipt/output binding differs from peer replay")

    fixed_case, fixed_raw = extract_case_samples(fixed_data, "fixed")
    trace_case, trace_raw = extract_case_samples(trace_data, "trace")
    trace_counter_index = validated_trace_counters(trace_analysis, trace_data)
    demand(set(fixed_case) == set(trace_case), "fixed and trace case rosters differ")
    fixed_summary = overall_rows(fixed_data, fixed_case, fixed_raw)
    trace_summary = overall_rows(trace_data, trace_case, trace_raw)
    fixed_phases, trace_phases = phase_rows(fixed_data, "fixed"), phase_rows(trace_data, "trace")

    # The trace oracle frame set is the actual post-window endpoint for each
    # preset. Keep the fixed 126-step reference atlas under its own tag.
    fixed_atlas = out / "atlas-fixed-n126"
    trace_atlas = out / "atlas-trace-endpoints"
    files = draw_atlas(args.fixed_oracles, fixed_atlas, "fixed N1 · 126 steps", "fixed")
    files += draw_atlas(args.trace_oracles, trace_atlas, "ordinary trace endpoint", "trace")
    outputs = list(files)

    detail_rows = []
    catalog = load_catalog()
    for row in catalog:
        key = (row["scene"], row["preset"])
        f = summarize_case(fixed_case[key]); t = summarize_case(trace_case[key])
        fixed_cohorts = fixed_raw[key]
        steps = [c.get("final_App_steps") for c in fixed_cohorts]
        fixed_ref, trace_ref = fixed_oracle_index[key], trace_oracle_index[key]
        trace_final_steps = [c.get("final_App_steps") for c in trace_raw[key]]
        demand(all(step == fixed_ref["steps"] for step in steps) and
               all(step == trace_ref["steps"] for step in trace_final_steps),
               f"native endpoint step/oracle mismatch for {key}")
        detail_rows.append({
            "donor_pr": row["donor_pr"], "pack": PR_PACKS[row["donor_pr"]],
            "scene": row["scene"], "preset": row["preset"], "title": row["name"],
            "palette": row["palette"], "seed": row["seed"],
            "fixed_steps": ";".join(map(str, steps)),
            "fixed_endpoint_frame_hash": fixed_ref["frame_hash"],
            "fixed_endpoint_state_hash": fixed_ref["state_hash"],
            "fixed_native_png": fixed_ref["png"],
            "fixed_avg_fps": f"{f['avg_fps']:.3f}",
            "fixed_p95_ms": f"{f['p95_us']/1000:.3f}", "fixed_p99_ms": f"{f['p99_us']/1000:.3f}",
            "trace_avg_fps": f"{t['avg_fps']:.3f}",
            "trace_p95_ms": f"{t['p95_us']/1000:.3f}", "trace_p99_ms": f"{t['p99_us']/1000:.3f}",
            "trace_worst_interval_ms": f"{t['worst_us']/1000:.3f}",
            "trace_samples_ge20_fps_interval_lte50ms": t["pass20"],
            "trace_samples_ge24_fps_interval_lte41_667ms": t["pass24"],
            "trace_samples_ge30_fps_interval_lte33_333ms": t["pass30"],
            "trace_samples": t["samples"], "trace_min_heap_free_bytes": t["min_heap"],
            "trace_min_largest_block_bytes": t["min_largest"],
            "trace_measured_steps": trace_counter_index[key]["measured_steps"],
            "trace_final_App_steps": trace_ref["steps"],
            "trace_endpoint_frame_hash": trace_ref["frame_hash"],
            "trace_endpoint_state_hash": trace_ref["state_hash"],
            "trace_native_png": trace_ref["png"],
            "trace_measured_dropped_steps": trace_counter_index[key]["measured_dropped_steps"],
            "trace_measured_clamped_simulation_us": trace_counter_index[key]["measured_clamped_simulation_us"],
            "trace_whole_trace_dropped_steps": trace_counter_index[key]["whole_trace_dropped_steps"],
            "trace_whole_trace_clamped_simulation_us": trace_counter_index[key]["whole_trace_clamped_simulation_us"],
        })
    detail_path = out / "preset-detail.csv"
    write_csv(detail_path, detail_rows)
    outputs.append(detail_path)

    pr_rows = []
    phase_out = []
    for pr in PR_ORDER:
        f, t = fixed_summary[pr], trace_summary[pr]
        pr_keys = [(r["scene"], r["preset"]) for r in catalog if r["donor_pr"] == pr]
        pr_rows.append({
            "donor_pr": pr, "pack": PR_PACKS[pr], "trace_samples": t["samples"],
            "trace_pooled_avg_fps": f"{t['pooled_avg_fps']:.3f}",
            "trace_preset_avg_fps_min": f"{t['preset_avg_min']:.3f}",
            "trace_preset_avg_fps_max": f"{t['preset_avg_max']:.3f}",
            "trace_worst_interval_ms": f"{t['worst_us']/1000:.3f}",
            "trace_worst_min_fps": f"{t['min_fps']:.3f}",
            "trace_p95_interval_ms": f"{t['p95_us']/1000:.3f}",
            "trace_p99_interval_ms": f"{t['p99_us']/1000:.3f}",
            "trace_samples_ge20_fps_interval_lte50ms": t["pass20"],
            "trace_samples_ge24_fps_interval_lte41_667ms": t["pass24"],
            "trace_samples_ge30_fps_interval_lte33_333ms": t["pass30"],
            "trace_measured_dropped_steps": sum(trace_counter_index[key]["measured_dropped_steps"] for key in pr_keys),
            "trace_measured_clamped_simulation_us": sum(trace_counter_index[key]["measured_clamped_simulation_us"] for key in pr_keys),
            "trace_measured_simulation_steps": sum(trace_counter_index[key]["measured_steps"] for key in pr_keys),
            "min_heap_free_bytes": t["min_heap_free"], "min_largest_block_bytes": t["min_largest_block"],
            "max_arena_used_bytes": t["max_arena_used"], "arena_capacity_bytes": t["arena_capacity"],
            "min_owner_stack_hwm_bytes": t["min_owner_stack_hwm"],
            "min_worker_stack_hwm_bytes": t["min_worker_stack_hwm"],
            "fixed_pooled_avg_fps": f"{f['pooled_avg_fps']:.3f}",
            "fixed_p95_interval_ms": f"{f['p95_us']/1000:.3f}",
            "fixed_p99_interval_ms": f"{f['p99_us']/1000:.3f}",
            "fixed_worst_interval_ms": f"{f['worst_us']/1000:.3f}",
        })
        for profile, summary, phase_map in (("fixed", f, fixed_phases), ("trace", t, trace_phases)):
            p = phase_map[pr]
            phase_row = {"profile": profile, "donor_pr": pr, "pack": PR_PACKS[pr], "samples": len(p["present_us"])}
            for phase in PHASES:
                phase_row[phase + "_p50_ms"] = f"{rank(p[phase], .50)/1000:.3f}"
                phase_row[phase + "_p95_ms"] = f"{rank(p[phase], .95)/1000:.3f}"
            phase_out.append(phase_row)
    pr_path = out / "pr-summary.csv"
    phase_path = out / "phase-budgets.csv"
    write_csv(pr_path, pr_rows); write_csv(phase_path, phase_out)
    outputs.extend([pr_path, phase_path])

    build_log = ROOT / "experiments/voxel-worlds-003/evidence/pr-scenes-028-036-physical001/target-build-001.log"
    target_log = build_log.read_text(encoding="utf-8", errors="replace")
    static_match = re.search(r"RAM:\s+\[[^\]]+\]\s+\d+(?:\.\d+)?%\s+\(used\s+(\d+)\s+bytes\s+from\s+(\d+)\s+bytes\)", target_log)
    static_note = (f"linked static RAM is {int(static_match.group(1)):,} / {int(static_match.group(2)):,} B"
                   if static_match else "linked static RAM is in target-build-001.log")
    image_bytes = int(pkg["image_bytes"]); slot_bytes = int(read_json(PACKET / "candidate-image-001/ota-app-only/manifest.json")["ota_slot_bytes"])
    total_thresholds = sum(trace_summary[pr]["samples"] for pr in PR_ORDER)
    trace_counter_rows = list(trace_counter_index.values())
    measured_dropped_steps = sum(r["measured_dropped_steps"] for r in trace_counter_rows)
    measured_clamped_us = sum(r["measured_clamped_simulation_us"] for r in trace_counter_rows)
    measured_sim_steps = sum(r["measured_steps"] for r in trace_counter_rows)
    whole_trace_dropped_steps = sum(r["whole_trace_dropped_steps"] for r in trace_counter_rows)
    whole_trace_clamped_us = sum(r["whole_trace_clamped_simulation_us"] for r in trace_counter_rows)

    md = []
    md += ["# PR28 / PR30–36 physical baseline", "",
           "## Scope and identity", "",
           f"The historical benchmark image was clean source `{pkg['source_commit']}`, firmware-input tree "
           f"`{pkg['source_tree_sha256']}`, app SHA-256 `{pkg['image_sha256']}` ({image_bytes:,} B; "
           f"{slot_bytes-image_bytes:,} B left in the {slot_bytes:,} B OTA app slot). Build evidence: "
           f"{static_note}; board status identifies ESP32-2432S028R-ILI9341 / ESP32-D0WD-V3, "
           "dual-core at 240 MHz, ILI9341 SPI at 40 MHz, 320×240 RGB565, no PSRAM. During capture, "
           "this app was running and selected VALID in OTA1 at 0x190000; its retained first-frame "
           "self-test had passed. The board now runs the later source-244 / image-a6 build, VALID in "
           "OTA0 at 0x10000. That current image is not measured here; every "
           "result below remains bound to the historical source-7d image above. "
           "The work measures all 24 added families and 72 presets, 96 measured "
           "samples per preset after a 30-frame warmup. Across the two separate profiles this is 144 "
           "cohorts and 13,824 timed samples; all 144 final software frame/state pairs match their "
           "exact native references.", "",
           "The fixed-work series runs one simulation step per present, cap disabled, batch updates off, "
           "and ends at step 126. The ordinary series uses the live accumulator, 30 FPS cap and batch "
           "updates off; its actual step counts and software endpoint references are retained per case. "
           "These are separate workloads: do not read their FPS delta as an optimisation comparison.", "",
           "## Ordinary playback by PR", "",
           "Pooled average FPS uses all measured intervals for the PR. Preset range is the minimum and "
           "maximum of each of its nine preset averages. P95/P99 and worst interval use pooled raw "
           "intervals. A sample meets a target when its interval is no longer than the corresponding "
           "frame time: 50.000 ms for ≥20 FPS, 41.667 ms for ≥24 FPS, and 33.333 ms for ≥30 FPS.", "",
           "| PR / pack | Samples | Pooled FPS | Preset avg range | Worst interval / min FPS | P95 / P99 | Min free heap | Min largest block | Max used / reserved arena | Min owner / worker stack HWM |",
           "|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|"]
    for pr in PR_ORDER:
        t = trace_summary[pr]
        md.append(f"| PR{pr} {PR_PACKS[pr]} | {t['samples']} | {t['pooled_avg_fps']:.2f} | "
                  f"{t['preset_avg_min']:.2f}–{t['preset_avg_max']:.2f} | {ms(t['worst_us'])} ms / "
                  f"{t['min_fps']:.2f} | {ms(t['p95_us'])} / {ms(t['p99_us'])} ms | "
                  f"{kb(t['min_heap_free'])} KiB | {kb(t['min_largest_block'])} KiB | "
                  f"{kb(t['max_arena_used'])} / {kb(t['arena_capacity'])} KiB | "
                  f"{kb(t['min_owner_stack_hwm'])} / {kb(t['min_worker_stack_hwm'])} KiB |")
    md += ["", "## Threshold observations and operating guidance", "",
           "| PR / pack | ≥20 FPS samples (interval ≤50.000 ms) | ≥24 FPS samples (interval ≤41.667 ms) | ≥30 FPS samples (interval ≤33.333 ms) |",
           "|---|---:|---:|---:|"]
    for pr in PR_ORDER:
        t = trace_summary[pr]
        md.append(f"| PR{pr} {PR_PACKS[pr]} | {t['pass20']}/{t['samples']} ({pct(t['pass20'], t['samples'])}) | "
                  f"{t['pass24']}/{t['samples']} ({pct(t['pass24'], t['samples'])}) | "
                  f"{t['pass30']}/{t['samples']} ({pct(t['pass30'], t['samples'])}) |")
    pass20_total = sum(trace_summary[pr]["pass20"] for pr in PR_ORDER)
    pass24_total = sum(trace_summary[pr]["pass24"] for pr in PR_ORDER)
    pass30_total = sum(trace_summary[pr]["pass30"] for pr in PR_ORDER)
    md += ["", f"Across all {total_thresholds:,} ordinary samples, the totals meeting ≥20, ≥24 and ≥30 FPS "
           f"are {pass20_total}, {pass24_total} and {pass30_total}. The quality-preserving next step is a "
           "matched physical comparison against the exact batched implementation that has already been "
           "host-tested, built and installed. Its physical performance relative to this baseline remains "
           "unmeasured, so no batching gain is claimed here. If that comparison still misses a target, "
           "consider lowering simulation update rate or render quality as explicit optional tradeoffs; "
           "lowering the display cap alone does not shorten render service. These 96-sample observations "
           "support per-preset choices, not a universal rating or long-duration guarantee. Across the "
           f"96-frame measured windows, the live accumulator supplied {measured_sim_steps:,} steps, dropped "
           f"{measured_dropped_steps:,} steps, and clamped {measured_clamped_us/1_000_000:.1f} s of simulation "
           f"time. Including warmup, whole-trace counters total {whole_trace_dropped_steps:,} dropped steps "
           f"and {whole_trace_clamped_us/1_000_000:.1f} s clamped. The 30 FPS display cap did not prevent "
           "accumulator drops in these workloads; verify motion coherence in any follow-up comparison.", "",
           "## Fixed-work and ordinary per-preset detail", "",
           "Fixed and ordinary measurements remain adjacent for lookup but are not directly comparable "
           "as equal-work timing. `fixed_steps` is the actual final App step. Ordinary actual endpoint "
           "step/hash proof is in the trace native oracle manifest.", "",
           "| PR | Preset | Fixed FPS | Ordinary FPS | Ordinary P95/P99/max interval ms | Samples ≥20/≥24/≥30 FPS (intervals ≤50.000/≤41.667/≤33.333 ms; of 96) | Min free heap / largest block KiB |",
           "|---:|---|---:|---:|---:|---:|---:|"]
    for row in detail_rows:
        md.append(f"| {row['donor_pr']} | `{row['scene']}` P{row['preset']} · {row['title']} | "
                  f"{row['fixed_avg_fps']} | {row['trace_avg_fps']} | "
                  f"{row['trace_p95_ms']}/{row['trace_p99_ms']}/{row['trace_worst_interval_ms']} | "
                  f"{row['trace_samples_ge20_fps_interval_lte50ms']}/"
                  f"{row['trace_samples_ge24_fps_interval_lte41_667ms']}/"
                  f"{row['trace_samples_ge30_fps_interval_lte33_333ms']} of {row['trace_samples']} | "
                  f"{kb(int(row['trace_min_heap_free_bytes']))}/{kb(int(row['trace_min_largest_block_bytes']))} |")
    md += ["", "## Phase budgets", "",
           "Times below are pooled sample percentiles in milliseconds. `present_us` is the full observed "
           "presentation service interval and includes raster/SPI overlap; raster, prepare, wait and "
           "present are overlapping or nested observations. Do not add phase columns to estimate frame "
           "time. Fixed and ordinary rows are reported separately.", "",
           "| Profile | PR / pack | Sim P50/P95 | Raster P50/P95 | Prepare P50/P95 | Wait P50/P95 | Present P50/P95 |",
           "|---|---|---:|---:|---:|---:|---:|"]
    for phase_row in phase_out:
        md.append(f"| {phase_row['profile']} | PR{phase_row['donor_pr']} {phase_row['pack']} | "
                  f"{phase_row['sim_us_p50_ms']}/{phase_row['sim_us_p95_ms']} | "
                  f"{phase_row['raster_us_p50_ms']}/{phase_row['raster_us_p95_ms']} | "
                  f"{phase_row['prepare_us_p50_ms']}/{phase_row['prepare_us_p95_ms']} | "
                  f"{phase_row['wait_us_p50_ms']}/{phase_row['wait_us_p95_ms']} | "
                  f"{phase_row['present_us_p50_ms']}/{phase_row['present_us_p95_ms']} |")
    md += ["", "## Atlas and evidence boundaries", "",
           "The native FX atlas has one full 320×240 RGB565-derived software image per cell. `atlas-fixed-n126` "
           "shows the standardized fixed-work references. `atlas-trace-endpoints` shows the exact final "
           "software raster for each ordinary trace endpoint. Both are native host references checked "
           "against the target software frame/state hashes; they are not LCD GRAM captures and say nothing "
           "about optical refresh, scanout, touch-to-photon latency, motion quality, or viewing-angle effects.", "",
           f"- [PR review/catalog and source lineage]({rel_link(out, PACKET.parents[1] / 'research/pr-scenes-028-036/README.md')}): exact PR heads, donor pack names and adopted-file review links.",
           f"- [Native qualification]({rel_link(out, PACKET / 'native-qualification-001.json')}): the initial legacy Amber roster assertion failed after the gated roster grew from 42 to 66; the two roster fixtures were corrected test-only and 64 distinct checks pass. Firmware source/image inputs were unchanged.",
           f"- [Packet notes]({rel_link(out, PACKET / 'README.md')}): build/install scope and baseline setup.",
           f"- [Source review caveats]({rel_link(out, PACKET.parents[1] / 'research/pr-scenes-028-036/agent-a/README.md')}), [PR32–34 review]({rel_link(out, PACKET.parents[1] / 'research/pr-scenes-028-036/agent-b/FINAL-REVIEW.md')}), and [PR35–36 import audit]({rel_link(out, PACKET.parents[1] / 'research/pr-scenes-028-036/agent-c/BASELINE-IMPORT-001.json')}).", "",
           f"The fixed process has an additional runtime-tool attribution limit. The peer replay concludes that the process-start timestamps support attribution to the recovered pre-edit modules as a strong inference, not a prelaunch snapshot. Completion-time tool hashes still identify later file bytes; raw UART, results and final-time hashes remain unchanged. See the [source-binding peer addendum]({rel_link(out, PEER / 'REVIEW.md')}), [independent fixed replay]({rel_link(out, PEER / 'fixed-replay-001.json')}), and [exact runtime-tool recovery]({rel_link(out, PACKET.parents[1] / 'research/pr-scenes-028-036/agent-c/smoke-runtime-recovery-001/README.md')}). The peer also identifies an analyzer integer-type hardening gap; its separate guard rejects ten synthetic mutations across every fixed cohort, while real MCU counters are integers and saved timings are unchanged.", "",
           f"The ordinary trace independently passed all 72 raw/native cohorts. Its frozen launcher snapshotted 11 Python/metadata inputs and verified source bytes, mtimes and the clean firmware fingerprint after exit. See the [trace peer replay]({rel_link(out, PEER / 'trace-replay-001.json')}), [source-freeze replay]({rel_link(out, PEER / 'trace-source-freeze-replay-001.json')}), [wrapper receipt]({rel_link(out, wrapper_dir / 'receipt.json')}), and [peer review]({rel_link(out, PEER / 'REVIEW.md')}).", "",
           "Software frame equality validates the pixel buffer after rasterization only. The physical samples "
           "do not prove how the LCD glass emits or when the viewer sees a pixel. This campaign does not "
           "cover long endurance, thermal stability, touch interaction, or other panel variants.", "",
           "## Reproduction and provenance", "",
           "Re-run the strict close analysis first. From the parent `report-baseline001` directory, reproduce this report with the archived closed artifacts:", "",
           "```powershell",
           "python report.py report `",
           "  --fixed-capture ..\\fixed-072-001 `",
           "  --fixed-analysis ..\\fixed-analysis001\\analysis.json `",
           "  --fixed-oracles ..\\fixed-oracles-001\\manifest.json `",
           "  --trace-capture ..\\trace-072-001 `",
           "  --trace-analysis ..\\trace-analysis001\\analysis.json `",
           "  --trace-oracles ..\\trace-oracles001\\manifest.json `",
           "  --output report-002",
           "```", "",
           "The generator refuses partial captures and checks the closed analysis/raw UART hashes, 72×96 "
           "cohort counts, package identity, native manifest identity, and trace-oracle capture binding. "
           f"See the [fixed N1 atlas]({rel_link(out, fixed_atlas / 'all-72-native.png')}) and [ordinary endpoint atlas]({rel_link(out, trace_atlas / 'all-72-native.png')}). Per-PR native sheets:", "",
           "| PR | Fixed N1 | Ordinary endpoint |", "|---|---|---|"]
    for pr in PR_ORDER:
        pack = PR_PACKS[pr].lower()
        md.append(f"| PR{pr} | [fixed]({rel_link(out, fixed_atlas / f'pr-{pr:02d}-{pack}.png')}) | [trace]({rel_link(out, trace_atlas / f'pr-{pr:02d}-{pack}.png')}) |")
    md += ["", "[Complete 72-row detail](preset-detail.csv), "
           "[PR summaries](pr-summary.csv), and [phase budgets](phase-budgets.csv) are machine-readable. "
           f"The standalone [report and atlas generator]({rel_link(out, HERE / 'report.py')}) refuses partial captures. Exact hashes for inputs, generator, and generated outputs are in `manifest.json`.", ""]
    report_path = out / "REPORT.md"
    report_path.write_text("\n".join(md), encoding="utf-8")
    validate_markdown_links(report_path)
    outputs.append(report_path)

    # Record all inputs (including the raw bytes, closed analyses, package and
    # exact endpoint references) and every generated deliverable. The manifest
    # intentionally does not self-hash.
    input_paths = [args.fixed_capture.resolve() / "results.json", args.fixed_capture.resolve() / "uart.jsonl",
                   args.trace_capture.resolve() / "results.json", args.trace_capture.resolve() / "uart.jsonl",
                   args.fixed_analysis.resolve(), args.trace_analysis.resolve(),
                   args.fixed_oracles.resolve(), args.trace_oracles.resolve(), CATALOG,
                   PACKET / "candidate-image-001/ota-app-only/manifest.json",
                   PACKET / "candidate-image-001/ota-app-only/firmware/firmware.bin",
                   PACKET / "install-candidate-001/receipt.json", build_log,
                   PACKET.parents[1] / "research/pr-scenes-028-036/README.md",
                   PACKET.parents[1] / "research/pr-scenes-028-036/integration-001.json",
                   PACKET / "native-qualification-001.json",
                   PACKET.parents[1] / "research/pr-scenes-028-036/agent-c/smoke-runtime-recovery-001/recovery.json",
                   PACKET.parents[1] / "research/pr-scenes-028-036/rig-peer-review-001/REVIEW.md",
                   PACKET.parents[1] / "research/pr-scenes-028-036/rig-peer-review-001/peer_audit.py",
                   PACKET.parents[1] / "research/pr-scenes-028-036/rig-peer-review-001/fixed-replay-001.json",
                   PACKET.parents[1] / "research/pr-scenes-028-036/rig-peer-review-001/trace-replay-001.json",
                   PACKET.parents[1] / "research/pr-scenes-028-036/rig-peer-review-001/trace-source-freeze-replay-001.json",
                   PACKET.parents[1] / "research/pr-scenes-028-036/rig-peer-review-001/trace_source_freeze_audit.py",
                   args.trace_capture.resolve().parent / "trace-072-001-tools/receipt.json",
                   args.trace_capture.resolve().parent / "trace-072-001-tools/child-output.log"]
    outputs += [out / "manifest.json"]
    manifest = {
        "scope": "Physical timing/resource report + native software FX atlas; no LCD GRAM/optical qualification",
        "source_commit": pkg["source_commit"], "source_tree_sha256": pkg["source_tree_sha256"],
        "firmware_image_sha256": pkg["image_sha256"], "firmware_image_bytes": image_bytes,
        "ota_slot_bytes": slot_bytes, "fixed_profile": "N1 fixed step, cap0, 96 measured samples, 30 warmup",
        "ordinary_profile": "interactive accumulator, cap30, batch0, 96 measured samples, 30 warmup",
        "inputs": [{"path": str(p), "sha256": sha(p), "bytes": p.stat().st_size} for p in input_paths],
        "native_oracle_manifests": {
            "fixed": {"path": str(args.fixed_oracles.resolve()), "sha256": sha(args.fixed_oracles.resolve()),
                      "native_executable": fixed_native.get("native_executable"),
                      "native_executable_sha256": fixed_native.get("native_executable_sha256"),
                      "generator_sha256": fixed_native.get("generator_sha256"),
                      "native_commands_sha256": fixed_native.get("native_commands_sha256")},
            "trace": {"path": str(args.trace_oracles.resolve()), "sha256": sha(args.trace_oracles.resolve()),
                      "native_executable": trace_native.get("native_executable"),
                      "native_executable_sha256": trace_native.get("native_executable_sha256"),
                      "generator_sha256": trace_native.get("generator_sha256"),
                      "native_commands_sha256": trace_native.get("native_commands_sha256"),
                      "capture_results_sha256": trace_native.get("capture_results_sha256"),
                      "capture_uart_sha256": trace_native.get("capture_uart_sha256")},
        },
        "independent_peer_receipts": {
            "fixed_replay": {"path": str(fixed_peer_path.resolve()), "sha256": sha(fixed_peer_path),
                              "outcome": fixed_peer.get("outcome"), "cohorts": fixed_peer.get("cohorts"),
                              "samples": fixed_peer.get("samples")},
            "trace_replay": {"path": str(trace_peer_path.resolve()), "sha256": sha(trace_peer_path),
                             "outcome": trace_peer.get("outcome"), "cohorts": trace_peer.get("cohorts"),
                             "samples": trace_peer.get("samples"),
                             "capture_results_sha256": trace_peer.get("capture_results_sha256"),
                             "capture_uart_sha256": trace_peer.get("capture_uart_sha256"),
                             "native_manifest_sha256": trace_peer.get("native_manifest", {}).get("sha256")},
            "trace_source_freeze": {"path": str(freeze_peer_path.resolve()), "sha256": sha(freeze_peer_path),
                                    "outcome": freeze_peer.get("outcome"),
                                    "source_files": freeze_peer.get("source_files"),
                                    "snapshot_file_set_matches": freeze_peer.get("snapshot_file_set_matches"),
                                    "firmware_fingerprint_matches": freeze_peer.get("firmware_fingerprint_matches"),
                                    "child_output_sha256": freeze_peer.get("child_output_sha256")},
            "trace_wrapper_receipt": {"path": str((wrapper_dir / "receipt.json").resolve()),
                                      "sha256": sha(wrapper_dir / "receipt.json"),
                                      "outcome": wrapper_receipt.get("outcome")},
        },
        "generator": {"path": str(Path(__file__).resolve()), "sha256": sha(Path(__file__).resolve())},
        "outputs": [{"path": str(p.resolve()), "sha256": sha(p), "bytes": p.stat().st_size,
                     "size": list(Image.open(p).size) if p.suffix.lower() == ".png" else None}
                    for p in outputs if p.name != "manifest.json"],
    }
    (out / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    return outputs


def draw_fixed_plot(summary: dict[int, dict], output: Path) -> None:
    width, height = 1420, 470
    left, top, chart_w, row_h = 210, 84, 620, 41
    im = Image.new("RGB", (width, height), BG)
    d = ImageDraw.Draw(im)
    put_text(d, (28, 22), "Fixed-work cadence by PR", INK, 23, True)
    put_text(d, (28, 51), "Pooled average FPS; right columns show pooled interval tails", MUTED, 14)
    max_fps = max(v["pooled_avg_fps"] for v in summary.values())
    scale = chart_w / (max_fps * 1.08)
    for i, pr in enumerate(PR_ORDER):
        y = top + i * row_h
        row = summary[pr]
        label = f"PR{pr}  {PR_PACKS[pr]}"
        put_text(d, (28, y + 7), label, INK, 15, True)
        d.rectangle((left, y + 5, left + chart_w, y + 30), fill=PANEL)
        bar_w = max(1, int(row["pooled_avg_fps"] * scale))
        d.rectangle((left, y + 5, left + bar_w, y + 30), fill="#51c3aa")
        put_text(d, (left + bar_w + 9, y + 7), f"{row['pooled_avg_fps']:.2f} FPS", INK, 14, True)
        put_text(d, (940, y + 7),
                 f"P95 {row['p95_us']/1000:.1f} ms   P99 {row['p99_us']/1000:.1f} ms   "
                 f"worst {row['worst_us']/1000:.1f} ms", MUTED, 14)
        d.line((28, y + row_h - 3, width - 28, y + row_h - 3), fill=RULE)
    d.line((left, top + 8 * row_h - 5, left, top - 7), fill=RULE, width=2)
    for fps in (0, 10, 20, 30, 40):
        x = left + int(fps * scale)
        if x <= left + chart_w:
            d.line((x, top - 8, x, top + 8 * row_h - 8), fill="#263442")
            put_text(d, (x - 10, top - 27), str(fps), MUTED, 11)
    im.save(output, optimize=True)


def build_fixed_report(args: argparse.Namespace) -> list[Path]:
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    data, analysis, native, _ = validate_closed("fixed", args.capture, args.analysis, args.oracles)
    by_case, raw_cases = extract_case_samples(data, "fixed")
    summary = overall_rows(data, by_case, raw_cases)
    phases = phase_rows(data, "fixed")
    for cohort in data["cohorts"]:
        case = cohort["case"]
        demand(case["cap_fps"] == 0 and case["bench_steps"] == 1 and
               case["batch_updates"] is False and cohort.get("final_App_steps") == 126,
               "fixed report requires exact N1, cap0, batch0 final-step-126 cases")

    summary_rows, phase_out = [], []
    for pr in PR_ORDER:
        row = summary[pr]
        summary_rows.append({
            "donor_pr": pr, "pack": PR_PACKS[pr], "samples": row["samples"],
            "pooled_avg_fps": f"{row['pooled_avg_fps']:.3f}",
            "p95_interval_ms": f"{row['p95_us']/1000:.3f}",
            "p99_interval_ms": f"{row['p99_us']/1000:.3f}",
            "worst_interval_ms": f"{row['worst_us']/1000:.3f}",
            "worst_min_fps": f"{row['min_fps']:.3f}",
            "min_heap_free_bytes": row["min_heap_free"],
            "min_largest_block_bytes": row["min_largest_block"],
            "max_arena_used_bytes": row["max_arena_used"],
            "arena_capacity_bytes": row["arena_capacity"],
            "min_owner_stack_hwm_bytes": row["min_owner_stack_hwm"],
            "min_worker_stack_hwm_bytes": row["min_worker_stack_hwm"],
            "samples_ge20_fps_interval_lte50ms": row["pass20"],
            "samples_ge24_fps_interval_lte41_667ms": row["pass24"],
            "samples_ge30_fps_interval_lte33_333ms": row["pass30"],
        })
        p = phases[pr]
        phase_row = {"donor_pr": pr, "pack": PR_PACKS[pr], "samples": len(p["present_us"])}
        for phase in PHASES:
            phase_row[phase + "_p50_ms"] = f"{rank(p[phase], .50)/1000:.3f}"
            phase_row[phase + "_p95_ms"] = f"{rank(p[phase], .95)/1000:.3f}"
        phase_out.append(phase_row)
    summary_path, phase_path = out / "fixed-pr-summary.csv", out / "fixed-phase-budgets.csv"
    write_csv(summary_path, summary_rows); write_csv(phase_path, phase_out)
    plot_path = out / "fixed-pr-cadence.png"
    draw_fixed_plot(summary, plot_path)

    md = [
        "# Fixed-work baseline (interim section)", "",
        "This section uses only the closed fixed-72 campaign: 72 presets, one fixed simulation "
        "step per present, cap disabled, batch updates off, 30 warmup frames and 96 measured "
        "samples per preset. Every case ends at App step 126 and has a complete native endpoint "
        "pair. It is a separate result from ordinary accumulator playback.", "",
        f"Firmware: `{data['rig_package']['source_commit']}` / image `{data['rig_package']['image_sha256']}`. "
        "The measured interval distribution and memory minima are summarized by PR below. The "
        "fixed references are software images, not LCD GRAM or optical observations.", "",
        "![Pooled fixed-work cadence by PR](fixed-pr-cadence.png)", "",
           "| PR / pack | Samples | Pooled FPS | P95 / P99 | Worst interval / min FPS | Min free heap | Min largest block | Max used / reserved arena |",
        "|---|---:|---:|---:|---:|---:|---:|---:|"]
    for pr in PR_ORDER:
        row = summary[pr]
        md.append(f"| PR{pr} {PR_PACKS[pr]} | {row['samples']} | {row['pooled_avg_fps']:.2f} | "
                  f"{row['p95_us']/1000:.2f} / {row['p99_us']/1000:.2f} ms | "
                  f"{row['worst_us']/1000:.2f} ms / {row['min_fps']:.2f} | "
                  f"{row['min_heap_free']/1024:.1f} KiB | {row['min_largest_block']/1024:.1f} KiB | "
                  f"{row['max_arena_used']/1024:.1f}/{row['arena_capacity']/1024:.1f} KiB |")
    md += ["", "Phase percentiles (ms): simulation is separate from presentation; `present_us` "
           "includes raster/SPI overlap. These are nested/overlapping durations and must not be "
           "summed into an estimated frame duration.", "",
           "| PR / pack | Sim P50/P95 | Raster P50/P95 | Prepare P50/P95 | Wait P50/P95 | Present P50/P95 |",
           "|---|---:|---:|---:|---:|---:|"]
    for row in phase_out:
        md.append(f"| PR{row['donor_pr']} {row['pack']} | {row['sim_us_p50_ms']}/{row['sim_us_p95_ms']} | "
                  f"{row['raster_us_p50_ms']}/{row['raster_us_p95_ms']} | "
                  f"{row['prepare_us_p50_ms']}/{row['prepare_us_p95_ms']} | "
                  f"{row['wait_us_p50_ms']}/{row['wait_us_p95_ms']} | "
                  f"{row['present_us_p50_ms']}/{row['present_us_p95_ms']} |")
    md += ["", "## Source-attribution and review notes", "",
           "The exact earlier `capture.py` and `pr_rig.py` were recovered, independently replayed, and "
           "match the smoke run hashes. The fixed run's recorded start at 11:35:12.650Z precedes their "
           "11:35:34.411Z/11:35:34.413Z republish, and these modules load before `started_utc` is recorded. "
           "This makes attribution to the recovered pre-edit modules a strong process-start timestamp "
           "inference, not a prelaunch snapshot. The runner's `finally` hashes identify completion-time "
           "file bytes and do not alone prove loaded bytes. Raw UART, results, and those recorded final-time "
           "hashes remain untouched; see the [source-binding addendum](../../../../research/pr-scenes-028-036/rig-peer-review-001/REVIEW.md) "
           "and [independent replay](../../../../research/pr-scenes-028-036/rig-peer-review-001/fixed-replay-001.json).", "",
           "The peer replay independently passed all 72 cases. It also found that the shared analyzer "
           "accepts certain float/bool values that compare equal to integer timing/counter values; an "
           "independent supplemental guard rejects all ten synthetic mutations across all 72 fixed cohorts. "
           "MCU-emitted counters are integers, and this validator-hardening finding does not change saved "
           "timings. See the [peer review](../../../../research/pr-scenes-028-036/rig-peer-review-001/REVIEW.md).", "",
           "See the [exact runtime-tool recovery archive](../../../../research/pr-scenes-028-036/agent-c/smoke-runtime-recovery-001/README.md), "
           "[native qualification and roster correction](../../native-qualification-001.json), and "
           "[physical packet notes](../../README.md). Native sheet links: "
           "[PR28](../atlas-fixed-n126/pr-28-atlas.png), [PR30](../atlas-fixed-n126/pr-30-strata.png), "
           "[PR31](../atlas-fixed-n126/pr-31-volume.png), [PR32](../atlas-fixed-n126/pr-32-kinetic.png), "
           "[PR33](../atlas-fixed-n126/pr-33-aether.png), [PR34](../atlas-fixed-n126/pr-34-hydrosphere.png), "
           "[PR35](../atlas-fixed-n126/pr-35-nimbus.png), [PR36](../atlas-fixed-n126/pr-36-radiance.png), "
           "[full 72-cell sheet](../atlas-fixed-n126/all-72-native.png).", "",
           "The separate ordinary trace remains required before combined recommendations. This fixed-only "
           "section must not be read as the final cross-mode report.", ""]
    report_path = out / "FIXED-RESULTS.md"
    report_path.write_text("\n".join(md), encoding="utf-8")
    validate_markdown_links(report_path)
    atlas_dir = HERE / "atlas-fixed-n126"
    atlas_outputs = sorted(atlas_dir.glob("*.png")) + [atlas_dir / "atlas-manifest.json"]
    outputs = [summary_path, phase_path, plot_path, report_path, *atlas_outputs]
    recovery = PACKET.parents[1] / "research/pr-scenes-028-036/agent-c/smoke-runtime-recovery-001/recovery.json"
    input_paths = [args.capture.resolve() / "results.json", args.capture.resolve() / "uart.jsonl",
                   args.analysis.resolve(), args.oracles.resolve(), CATALOG, recovery,
                   PACKET / "candidate-image-001/ota-app-only/manifest.json",
                   PACKET / "candidate-image-001/ota-app-only/firmware/firmware.bin",
                   PACKET / "target-build-001.log", PACKET / "native-qualification-001.json",
                   PACKET.parents[1] / "research/pr-scenes-028-036/rig-peer-review-001/REVIEW.md",
                   PACKET.parents[1] / "research/pr-scenes-028-036/rig-peer-review-001/fixed-replay-001.json"]
    manifest = {
        "scope": "Closed fixed N1 baseline only; ordinary trace is not included",
        "profile": "fixed", "source_commit": data["rig_package"]["source_commit"],
        "source_tree_sha256": data["rig_package"]["source_tree_sha256"],
        "firmware_image_sha256": data["rig_package"]["image_sha256"],
        "capture_results_sha256": sha(args.capture.resolve() / "results.json"),
        "capture_uart_sha256": sha(args.capture.resolve() / "uart.jsonl"),
        "analysis_sha256": sha(args.analysis.resolve()), "oracle_manifest_sha256": sha(args.oracles.resolve()),
        "known_caveat": "Recovered pre-edit scripts are attributable by process-start timing, a strong inference but not a prelaunch snapshot; completion finally hashes describe later current files. Peer offline replay passed all72; independent supplemental type guard rejects ten float/bool mutations per cohort, while the shared analyzer still has equality-only checks on those fields.",
        "runtime_recovery_sha256": sha(recovery),
        "generator": {"path": str(Path(__file__).resolve()), "sha256": sha(Path(__file__).resolve())},
        "inputs": [{"path": str(p), "sha256": sha(p), "bytes": p.stat().st_size} for p in input_paths],
        "outputs": [{"path": str(p.resolve()), "sha256": sha(p), "bytes": p.stat().st_size,
                     "size": list(Image.open(p).size) if p.suffix.lower() == ".png" else None}
                    for p in outputs],
    }
    manifest_path = out / "fixed-manifest.json"
    manifest_path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    return outputs + [manifest_path]


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    atlas = sub.add_parser("atlas", help="build a labeled atlas from a 72-frame native manifest")
    atlas.add_argument("--oracle-manifest", type=Path, required=True)
    atlas.add_argument("--tag", default="native host oracle")
    atlas.add_argument("--profile", choices=("fixed", "trace"))
    atlas.add_argument("--output", type=Path, required=True,
                       help="directory for this atlas set; it must be inside report-baseline001")
    fixed = sub.add_parser("fixed", help="write a closed fixed-work report section")
    fixed.add_argument("--capture", type=Path, required=True)
    fixed.add_argument("--analysis", type=Path, required=True)
    fixed.add_argument("--oracles", type=Path, required=True)
    fixed.add_argument("--output", type=Path, required=True)
    report = sub.add_parser("report", help="report two closed fixed/ordinary campaigns")
    report.add_argument("--fixed-capture", type=Path, required=True)
    report.add_argument("--fixed-analysis", type=Path, required=True)
    report.add_argument("--fixed-oracles", type=Path, required=True)
    report.add_argument("--trace-capture", type=Path, required=True)
    report.add_argument("--trace-analysis", type=Path, required=True)
    report.add_argument("--trace-oracles", type=Path, required=True)
    report.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    if args.command == "atlas":
        output = args.output.resolve()
        demand(output == HERE or HERE in output.parents,
               "output must remain inside the assigned report-baseline001 scope")
        paths = draw_atlas(args.oracle_manifest, output, args.tag, args.profile)
        print(f"Wrote {len(paths)-1} native framesheets + provenance manifest")
    elif args.command == "fixed":
        output = args.output.resolve()
        demand(output == HERE or HERE in output.parents,
               "output must remain inside the assigned report-baseline001 scope")
        paths = build_fixed_report(args)
        print(f"Wrote fixed-only closed report and {len(paths)-1} artifacts")
    else:
        output = args.output.resolve()
        demand(output == HERE or HERE in output.parents,
               "output must remain inside the assigned report-baseline001 scope")
        paths = build_report(args)
        print(f"Wrote closed baseline report and {len(paths)-2} atlas/data artifacts")


if __name__ == "__main__":
    main()
