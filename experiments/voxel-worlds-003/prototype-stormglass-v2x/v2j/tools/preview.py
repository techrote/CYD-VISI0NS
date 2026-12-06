#!/usr/bin/env python3
"""Run checked native-resolution previews for Stormglass v2j."""
from __future__ import annotations

import json
import re
import subprocess
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
EXE = ROOT / "build" / "stormglass_v2j_preview.exe"
BUILD = ROOT / "build"
OUT = ROOT / "evidence" / "previews"
PRESETS = ("deep-blue", "meltglass", "polar-glow")
ROUTE_FRAMES = (0, 32, 64, 96)
PANEL = (160, 120)


def render(preset: int, frames: int, horizon: int, pace: float, eye: float, stem: str):
    ppm = BUILD / f"{stem}.ppm"
    png = OUT / f"{stem}.png"
    run = subprocess.run(
        [str(EXE), str(preset), str(frames), str(ppm), str(horizon), str(pace), str(eye)],
        check=True, capture_output=True, text=True,
    )
    line = run.stderr.strip().splitlines()[-1]
    fields = dict(re.findall(r"([a-z0-9_]+)=([^ ]+)", line))
    if (fields.get("replay") != "PASS" or fields.get("arena") != "101376" or
            int(fields.get("object_bytes", "999999")) >= 4096):
        raise RuntimeError(f"replay or arena check failed: {line}")
    with Image.open(ppm) as source:
        frame = source.convert("RGB")
        if frame.size != (320, 240):
            raise RuntimeError(f"non-native frame size: {frame.size}")
        frame.save(png, optimize=True)
        thumb = frame.resize(PANEL, Image.Resampling.NEAREST)
    record = {
        "preset": PRESETS[preset], "frames": frames, "horizon": horizon,
        "pace": pace, "eye": eye, "arena_bytes": int(fields["arena"]),
        "object_bytes": int(fields["object_bytes"]),
        "state_hash": fields["state_hash"], "rgb565_hash": fields["rgb565_hash"],
        "replay": "PASS", "preview": png.relative_to(ROOT).as_posix(),
    }
    print(line)
    return record, thumb


def main() -> None:
    if not EXE.exists():
        raise SystemExit(f"Build first: {EXE}")
    OUT.mkdir(parents=True, exist_ok=True)
    BUILD.mkdir(parents=True, exist_ok=True)
    records = []
    thumbs = {}
    route_hashes = {preset: set() for preset in range(3)}
    for preset, name in enumerate(PRESETS):
        for frames in ROUTE_FRAMES:
            record, thumb = render(preset, frames, -1, 0.40, 0.34, f"{name}-f{frames:03}")
            records.append(record)
            thumbs[(preset, frames)] = thumb
            route_hashes[preset].add(record["rgb565_hash"])
    if any(len(route_hashes[preset]) != len(ROUTE_FRAMES) for preset in range(3)):
        raise RuntimeError("one or more route-time previews did not change")
    if len({records[preset * len(ROUTE_FRAMES)]["rgb565_hash"] for preset in range(3)}) != 3:
        raise RuntimeError("preset renders are not visually distinct")

    # Change one live control at a time against a common baseline.
    controls = (
        (0, 48, -1, 0.40, 0.34, "control-baseline"),
        (0, 48, -1, 0.0, 0.34, "control-pace-min"),
        (0, 48, -1, 1.0, 0.34, "control-pace-max"),
        (0, 48, -1, 0.40, 0.0, "control-eye-min"),
        (0, 48, -1, 0.40, 1.0, "control-eye-max"),
        (0, 48, 32, 0.40, 0.34, "control-h32"),
        (0, 48, 144, 0.40, 0.34, "control-h144"),
    )
    control_hashes = {}
    for preset, frames, horizon, pace, eye, stem in controls:
        record, _ = render(preset, frames, horizon, pace, eye, stem)
        control_hashes[stem] = record["rgb565_hash"]
        records.append(record)
    baseline = control_hashes["control-baseline"]
    for stem in ("control-pace-min", "control-pace-max", "control-eye-min",
                 "control-eye-max", "control-h32", "control-h144"):
        if control_hashes[stem] == baseline:
            raise RuntimeError(f"control endpoint had no visible effect: {stem}")

    margin, top, label = 44, 24, 17
    sheet = Image.new("RGB", (margin + 3 * PANEL[0], top + 4 * (PANEL[1] + label)), (8, 16, 28))
    draw = ImageDraw.Draw(sheet)
    for preset, name in enumerate(PRESETS):
        draw.text((margin + preset * PANEL[0] + 3, 5), name.upper(), fill=(205, 230, 244))
    for row, frames in enumerate(ROUTE_FRAMES):
        y = top + row * (PANEL[1] + label)
        draw.text((4, y + 4), f"F{frames:03}", fill=(205, 230, 244))
        for preset in range(3):
            x = margin + preset * PANEL[0]
            sheet.paste(thumbs[(preset, frames)], (x, y))
            draw.rectangle((x, y, x + PANEL[0] - 1, y + PANEL[1] - 1), outline=(61, 94, 119))
    sheet.save(OUT / "stormglass-v2j-contact-sheet.png", optimize=True)
    (OUT / "preview-manifest.json").write_text(
        json.dumps({"renderer": "host-only native 320x240 RGB565, Tidal palette",
                    "route_previews": 12, "controls": "pace/eye 0..1; horizon 32..144",
                    "projection_visit_bound_per_frame": 15360,
                    "distinct_route_times": "PASS", "distinct_presets": "PASS",
                    "individual_control_endpoints": "PASS",
                    "frames": records}, indent=2) + "\n", encoding="utf-8")
    print(f"contact sheet: {OUT / 'stormglass-v2j-contact-sheet.png'}")


if __name__ == "__main__":
    main()
