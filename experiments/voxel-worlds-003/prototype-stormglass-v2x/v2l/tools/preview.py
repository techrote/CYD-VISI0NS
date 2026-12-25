#!/usr/bin/env python3
"""Build native route auditions and PR #27 exact-output/work-count evidence."""
from __future__ import annotations

import json
import re
import subprocess
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
EXE = ROOT / "build" / "stormglass_v2l_preview.exe"
BUILD = ROOT / "build"
PREVIEWS = ROOT / "evidence" / "previews"
PRESET_NAMES = ("blue-hour", "seep-lanterns", "ember-strata")
ROUTE_FRAMES = (0, 48, 144, 288)
PANEL = (160, 120)
MAX_VISITS_PER_FRAME = 15360


def audition(preset: int, frames: int, horizon: int, pace: float,
             eye: float, stem: str) -> tuple[dict[str, object], Image.Image]:
    ppm = BUILD / f"{stem}.ppm"
    png = PREVIEWS / f"{stem}.png"
    result = subprocess.run(
        [str(EXE), str(preset), str(frames), str(ppm), str(horizon), str(pace), str(eye)],
        check=True, capture_output=True, text=True,
    )
    line = result.stdout.strip().splitlines()[-1]
    fields = dict(re.findall(r"([a-z0-9_]+)=([^ ]+)", line))
    if fields.get("replay") != "PASS" or fields.get("arena") != "101376":
        raise RuntimeError(f"Replay/arena check failed: {line}")
    visit_keys = ("reference_visits", "visibility_only_visits", "bounded_visits")
    visits = {key: int(fields[key]) for key in visit_keys}
    if any(value > MAX_VISITS_PER_FRAME * frames for value in visits.values()):
        raise RuntimeError(f"Projection-work ceiling exceeded: {line}")
    if visits["visibility_only_visits"] != visits["reference_visits"]:
        raise RuntimeError(f"Visibility pretest changed sampled depths: {line}")
    if int(fields["visibility_only_divides"]) > int(fields["reference_divides"]):
        raise RuntimeError(f"Visibility-only quotient count increased: {line}")
    if int(fields["bounded_visits"]) > int(fields["reference_visits"]):
        raise RuntimeError(f"Depth bound increased projection visits: {line}")
    with Image.open(ppm) as source:
        image = source.convert("RGB")
        if image.size != (320, 240):
            raise RuntimeError(f"Non-native frame dimensions: {image.size}")
        image.save(png, optimize=True)
        preview = image.copy()
    record = {
        "scene": "stormglass-v2l",
        "preset": PRESET_NAMES[preset], "frames": frames, "horizon": horizon,
        "pace": pace, "eye": eye,
        "preview": str(png.relative_to(ROOT)).replace("\\", "/"),
        "arena_bytes": int(fields["arena"]),
        "state_hash": fields["state_hash"], "rgb565_hash": fields["rgb565_hash"],
        "replay": fields["replay"],
        "reference_visits": visits["reference_visits"],
        "visibility_only_visits": visits["visibility_only_visits"],
        "bounded_visits": visits["bounded_visits"],
        "visibility_rejects": int(fields["visibility_rejects"]),
        "depth_bound_evaluations": int(fields["depth_bound_evaluations"]),
        "reference_divides": int(fields["reference_divides"]),
        "visibility_only_divides": int(fields["visibility_only_divides"]),
        "bounded_divides": int(fields["bounded_divides"]),
        "reference_material_reads": int(fields["reference_material_reads"]),
        "visibility_only_material_reads": int(fields["visibility_only_material_reads"]),
        "bounded_material_reads": int(fields["bounded_material_reads"]),
        "sample_reduction_pct": float(fields["sample_reduction_pct"]),
        "visibility_divide_reduction_pct": float(fields["visibility_divide_reduction_pct"]),
        "bounded_divide_reduction_pct": float(fields["bounded_divide_reduction_pct"]),
    }
    print(line)
    return record, preview


def main() -> None:
    if not EXE.exists():
        raise SystemExit(f"Build the native renderer first: {EXE}")
    BUILD.mkdir(parents=True, exist_ok=True)
    PREVIEWS.mkdir(parents=True, exist_ok=True)
    records: list[dict[str, object]] = []
    route: dict[tuple[int, int], Image.Image] = {}

    for preset, name in enumerate(PRESET_NAMES):
        for frame in ROUTE_FRAMES:
            record, image = audition(preset, frame, -1, 0.52, 0.30,
                                     f"{name}-f{frame:03}")
            records.append(record)
            route[(preset, frame)] = image.resize(PANEL, Image.Resampling.NEAREST)

    controls = (
        (0, 90, 32, 0.52, 0.30, "control-horizon-032"),
        (0, 90, 144, 0.52, 0.30, "control-horizon-144"),
        (1, 180, 118, 0.0, 0.30, "control-pace-000"),
        (1, 180, 118, 1.0, 0.30, "control-pace-100"),
        (2, 180, 118, 0.52, 0.0, "control-eye-000"),
        (2, 180, 118, 0.52, 1.0, "control-eye-100"),
        (0, 540, -1, 0.52, 0.30, "blue-hour-f540"),
        (1, 720, -1, 0.52, 0.70, "seep-lanterns-f720"),
    )
    for preset, frames, horizon, pace, eye, stem in controls:
        record, _ = audition(preset, frames, horizon, pace, eye, stem)
        records.append(record)

    route_records = records[:12]
    by_preset = {
        preset: [str(r["rgb565_hash"]) for r in route_records
                 if r["preset"] == PRESET_NAMES[preset]]
        for preset in range(3)
    }
    if any(len(set(hashes)) != len(ROUTE_FRAMES) for hashes in by_preset.values()):
        raise RuntimeError("Route did not produce four distinct sampled images in each preset")
    frame144 = [str(r["rgb565_hash"]) for r in route_records if r["frames"] == 144]
    if len(set(frame144)) != 3:
        raise RuntimeError("Lighting presets did not produce distinct native output")

    by_stem = {Path(str(r["preview"])).stem: str(r["rgb565_hash"]) for r in records}
    for low, high in (("control-horizon-032", "control-horizon-144"),
                      ("control-pace-000", "control-pace-100"),
                      ("control-eye-000", "control-eye-100")):
        if by_stem[low] == by_stem[high]:
            raise RuntimeError(f"Control endpoint did not change pixels: {low} / {high}")

    # Compare identical route/preset snapshots across the exact division oracle,
    # PR #27 visibility-only path, and visibility + conservative depth bound.
    measured = [r for r in route_records if int(r["frames"]) > 0]
    ref_visits = sum(int(r["reference_visits"]) for r in measured)
    vis_visits = sum(int(r["visibility_only_visits"]) for r in measured)
    bound_visits = sum(int(r["bounded_visits"]) for r in measured)
    ref_divides = sum(int(r["reference_divides"]) for r in measured)
    vis_divides = sum(int(r["visibility_only_divides"]) for r in measured)
    bound_divides = sum(int(r["bounded_divides"]) for r in measured)
    if vis_visits != ref_visits:
        raise RuntimeError("Visibility-only variant should examine the same samples")
    if not (vis_divides < ref_divides and bound_visits < ref_visits and
            bound_divides <= vis_divides):
        raise RuntimeError("PR #27 path did not reduce expected work counters")

    left, top, label = 38, 24, 19
    sheet = Image.new("RGB", (left + 4 * PANEL[0], top + 3 * (PANEL[1] + label)), (10, 17, 27))
    draw = ImageDraw.Draw(sheet)
    for col, frame in enumerate(ROUTE_FRAMES):
        draw.text((left + col * PANEL[0] + 4, 5), f"FRAME {frame:03}", fill=(205, 219, 226))
    for row, name in enumerate(PRESET_NAMES):
        y = top + row * (PANEL[1] + label)
        draw.text((3, y + 4), name.upper().replace("-", "\n"), fill=(205, 219, 226))
        for col, frame in enumerate(ROUTE_FRAMES):
            x = left + col * PANEL[0]
            sheet.paste(route[(row, frame)], (x, y))
            draw.rectangle((x, y, x + PANEL[0] - 1, y + PANEL[1] - 1), outline=(66, 84, 100))
    sheet.save(PREVIEWS / "stormglass-v2l-contact-sheet.png", optimize=True)
    manifest = {
        "render": "native 320x240; host-only; preset 3 uses Ember palette, presets 1-2 use Tidal",
        "oracle": "PR #27 reference path using signed divide/full depth; pixel- and state-compared on every update",
        "visibility_only_path": "voxelVisible + reciprocal one-correction divide, full depth",
        "bounded_path": "voxelVisible + reciprocal one-correction divide + voxelLastDepth",
        "pr27_merge_commit": "8a5cab55e814993361ba0aa3724746eacaa110a4",
        "route_a_b_summary": {
            "reference_visits": ref_visits,
            "visibility_only_visits": vis_visits,
            "bounded_visits": bound_visits,
            "reference_quotient_calls": ref_divides,
            "visibility_only_quotient_calls": vis_divides,
            "bounded_quotient_calls": bound_divides,
            "sample_visit_reduction_pct": round(100 * (ref_visits - bound_visits) / ref_visits, 4),
            "visibility_quotient_reduction_pct": round(100 * (ref_divides - vis_divides) / ref_divides, 4),
            "bounded_quotient_reduction_pct": round(100 * (ref_divides - bound_divides) / ref_divides, 4),
            "exact_output_parity": "PASS",
        },
        "frames": records,
    }
    (PREVIEWS / "preview-manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(f"contact sheet: {PREVIEWS / 'stormglass-v2l-contact-sheet.png'}")
    print(f"route work visits: {ref_visits} -> {vis_visits} -> {bound_visits}; exact RGB565/state parity=PASS")
    print(f"quotient calls: {ref_divides} -> {vis_divides} -> {bound_divides}")
    print("preset-hash-check=PASS control-endpoints=PASS")


if __name__ == "__main__":
    main()
