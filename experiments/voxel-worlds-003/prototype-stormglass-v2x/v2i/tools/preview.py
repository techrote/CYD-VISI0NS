#!/usr/bin/env python3
"""Rebuild deterministic native previews and a compact contact sheet."""
from __future__ import annotations

import json
import re
import subprocess
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
EXE = ROOT / "build" / "stormglass_v2i_preview.exe"
BUILD = ROOT / "build"
PREVIEWS = ROOT / "evidence" / "previews"
PRESET_NAMES = ("black-basalt", "cleft-flash", "ember-squall")
ROUTE_FRAMES = (0, 48, 96, 144)
PANEL = (160, 120)


def audition(exe: Path, preset: int, frames: int, horizon: int,
             pace: float, eye: float, output_stem: str) -> tuple[dict[str, object], Image.Image]:
    ppm = BUILD / f"{output_stem}.ppm"
    png = PREVIEWS / f"{output_stem}.png"
    result = subprocess.run(
        [str(exe), str(preset), str(frames), str(ppm), str(horizon), str(pace), str(eye)],
        check=True, capture_output=True, text=True,
    )
    line = result.stderr.strip().splitlines()[-1]
    if "replay=PASS" not in line:
        raise RuntimeError(f"Deterministic replay was not confirmed: {line}")
    fields = dict(re.findall(r"([a-z0-9_]+)=([^ ]+)", line))
    if fields.get("arena") != "101376":
        raise RuntimeError(f"Unexpected arena use in {line}")
    with Image.open(ppm) as frame:
        frame = frame.convert("RGB")
        if frame.size != (320, 240):
            raise RuntimeError(f"Non-native preview size: {frame.size}")
        frame.save(png, optimize=True)
        preview = frame.copy()
    record = {
        "preset": PRESET_NAMES[preset],
        "frames": frames,
        "horizon": horizon,
        "pace": pace,
        "eye": eye,
        "preview": str(png.relative_to(ROOT)).replace("\\", "/"),
        "arena_bytes": int(fields["arena"]),
        "state_hash": fields["state_hash"],
        "rgb565_hash": fields["rgb565_hash"],
        "replay": "PASS",
    }
    print(line)
    return record, preview


def main() -> None:
    if not EXE.exists():
        raise SystemExit(f"Build the host renderer first: {EXE}")
    BUILD.mkdir(parents=True, exist_ok=True)
    PREVIEWS.mkdir(parents=True, exist_ok=True)
    records: list[dict[str, object]] = []
    thumbnails: dict[tuple[int, int], Image.Image] = {}

    for preset, preset_name in enumerate(PRESET_NAMES):
        for frames in ROUTE_FRAMES:
            stem = f"{preset_name}-f{frames:03}"
            record, image = audition(EXE, preset, frames, -1, 0.43, 0.38, stem)
            thumbnails[(preset, frames)] = image.resize(PANEL, Image.Resampling.NEAREST)
            records.append(record)

    # Exercise the supported horizon extremes together with opposite parameter
    # endpoints. These are diagnostic previews and stay out of the montage.
    controls = (
        (0, 48, 32, 0.0, 0.0, "control-low-horizon"),
        (0, 48, 144, 1.0, 1.0, "control-high-horizon"),
        (1, 96, 32, 1.0, 0.0, "control-fast-low-eye"),
        (2, 96, 144, 0.0, 1.0, "control-slow-high-eye"),
        (0, 180, -1, 0.43, 0.38, "black-basalt-f180"),
        (0, 360, -1, 0.43, 0.38, "black-basalt-f360"),
        (0, 540, -1, 0.43, 0.38, "black-basalt-f540"),
    )
    for preset, frames, horizon, pace, eye, stem in controls:
        record, _ = audition(EXE, preset, frames, horizon, pace, eye, stem)
        records.append(record)

    if len(records) != 19 or any(record["replay"] != "PASS" or
                                 record["arena_bytes"] != 101376
                                 for record in records):
        raise RuntimeError(f"Expected 19 deterministic, full-arena runs; got {len(records)}")

    left, top, label = 44, 24, 19
    sheet = Image.new("RGB", (left + 3 * PANEL[0], top + 4 * (PANEL[1] + label)), (13, 20, 29))
    draw = ImageDraw.Draw(sheet)
    for preset, name in enumerate(PRESET_NAMES):
        draw.text((left + preset * PANEL[0] + 3, 5), name.upper(), fill=(204, 222, 231))
    for row, frames in enumerate(ROUTE_FRAMES):
        y = top + row * (PANEL[1] + label)
        draw.text((4, y + 5), f"F{frames:03}", fill=(204, 222, 231))
        for preset in range(3):
            x = left + preset * PANEL[0]
            sheet.paste(thumbnails[(preset, frames)], (x, y))
            draw.rectangle((x, y, x + PANEL[0] - 1, y + PANEL[1] - 1), outline=(75, 93, 108))
    sheet.save(PREVIEWS / "stormglass-v2i-contact-sheet.png", optimize=True)
    (PREVIEWS / "preview-manifest.json").write_text(
        json.dumps({"render": "native 320x240, Tidal palette, host-only",
                    "case_count": len(records), "all_replays_pass": True,
                    "frames": records}, indent=2) + "\n",
        encoding="utf-8",
    )
    print(f"summary: cases={len(records)} arena=101376 replay=PASS native=320x240")
    print(f"contact sheet: {PREVIEWS / 'stormglass-v2i-contact-sheet.png'}")


if __name__ == "__main__":
    main()
