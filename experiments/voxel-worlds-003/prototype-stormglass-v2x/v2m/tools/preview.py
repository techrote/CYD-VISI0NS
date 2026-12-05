#!/usr/bin/env python3
"""Build deterministic Amber Shear route, control, parity and work evidence."""
from __future__ import annotations

import json
import re
import subprocess
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
EXE = ROOT / "build" / "stormglass_v2m_preview.exe"
BUILD = ROOT / "build"
PREVIEWS = ROOT / "evidence" / "previews"
PRESET_NAMES = ("saffron-divide", "copper-haze", "obsidian-glass")
ROUTE_FRAMES = (0, 32, 64, 96)
PANEL = (160, 120)
PACES = ("control-pace-000", "control-pace-100")
EYES = ("control-eye-000", "control-eye-100")
HORIZONS = ("control-horizon-032", "control-horizon-144")


def audition(preset: int, frames: int, horizon: int, pace: float, eye: float,
             stem: str) -> tuple[dict[str, object], Image.Image]:
    ppm = BUILD / f"{stem}.ppm"
    png = PREVIEWS / f"{stem}.png"
    run = subprocess.run(
        [str(EXE), str(preset), str(frames), str(ppm), str(horizon), str(pace), str(eye)],
        check=True, capture_output=True, text=True,
    )
    line = run.stderr.strip().splitlines()[-1]
    fields = dict(re.findall(r"([a-z0-9_]+)=([^ ]+)", line))
    if fields.get("replay") != "PASS" or fields.get("reference_parity") != "PASS":
        raise RuntimeError(f"Repeat or reference parity failed: {line}")
    if fields.get("arena") != "101376":
        raise RuntimeError(f"Unexpected arena use: {line}")
    if int(fields.get("projection_visits", "999999")) > 15360:
        raise RuntimeError(f"Projection visit ceiling exceeded: {line}")
    with Image.open(ppm) as source:
        image = source.convert("RGB")
        if image.size != (320, 240):
            raise RuntimeError(f"Non-native frame dimensions: {image.size}")
        image.save(png, optimize=True)
        panel = image.copy()
    record = {
        "preset": PRESET_NAMES[preset], "frames": frames, "horizon": horizon,
        "pace": pace, "eye": eye,
        "preview": str(png.relative_to(ROOT)).replace("\\", "/"),
        "arena_bytes": int(fields["arena"]),
        "state_hash": fields["state_hash"], "rgb565_hash": fields["rgb565_hash"],
        "projection_visits": int(fields["projection_visits"]),
        "accepted_spans": int(fields["accepted_spans"]),
        "optimized_stepper_spans": int(fields["optimized_stepper_spans"]),
        "reference_row_divisions": int(fields["reference_row_divisions"]),
        "optimized_fog_calls": int(fields["optimized_fog_calls"]),
        "reference_fog_calls": int(fields["reference_fog_calls"]),
        "optimized_host_ns": int(fields["optimized_host_ns"]),
        "reference_host_ns": int(fields["reference_host_ns"]),
        "replay": "PASS", "reference_parity": "PASS",
    }
    print(line)
    return record, panel


def main() -> None:
    if not EXE.exists():
        raise SystemExit(f"Build the native renderer first: {EXE}")
    BUILD.mkdir(parents=True, exist_ok=True)
    PREVIEWS.mkdir(parents=True, exist_ok=True)
    records: list[dict[str, object]] = []
    panels: dict[tuple[int, int], Image.Image] = {}
    for preset, name in enumerate(PRESET_NAMES):
        for frame in ROUTE_FRAMES:
            record, image = audition(preset, frame, -1, 0.5, 0.5,
                                     f"{name}-f{frame:03}")
            records.append(record)
            panels[(preset, frame)] = image.resize(PANEL, Image.Resampling.NEAREST)

    controls = (
        (0, 90, 32, 0.5, 0.5, HORIZONS[0]),
        (0, 90, 144, 0.5, 0.5, HORIZONS[1]),
        (1, 180, 80, 0.0, 0.5, PACES[0]),
        (1, 180, 80, 1.0, 0.5, PACES[1]),
        (2, 180, 80, 0.5, 0.0, EYES[0]),
        (2, 180, 80, 0.5, 1.0, EYES[1]),
        (0, 480, -1, 0.5, 0.5, "saffron-divide-f480"),
        (1, 600, -1, 0.5, 0.5, "copper-haze-f600"),
    )
    for preset, frame, horizon, pace, eye, stem in controls:
        record, _ = audition(preset, frame, horizon, pace, eye, stem)
        records.append(record)

    route_hashes = [str(r["rgb565_hash"]) for r in records[:len(PRESET_NAMES) * len(ROUTE_FRAMES)]]
    for preset in range(3):
        images = route_hashes[preset * 4:(preset + 1) * 4]
        if len(set(images)) != 4:
            raise RuntimeError(f"{PRESET_NAMES[preset]} route did not visibly animate")
    mid_index = ROUTE_FRAMES.index(64)
    if len({route_hashes[p * 4 + mid_index] for p in range(3)}) != 3:
        raise RuntimeError("The three presets did not produce distinct images")

    by_stem = {Path(str(r["preview"])).stem: r for r in records}
    for low, high in ((HORIZONS[0], HORIZONS[1]), (PACES[0], PACES[1]), (EYES[0], EYES[1])):
        if by_stem[low]["rgb565_hash"] == by_stem[high]["rgb565_hash"]:
            raise RuntimeError(f"Control endpoint did not change pixels: {low} / {high}")

    sample = by_stem["saffron-divide-f064"]
    if sample["reference_row_divisions"] <= sample["optimized_stepper_spans"]:
        raise RuntimeError("Signed quotient stepper did not reduce source-level row-division count")
    if sample["reference_fog_calls"] <= sample["optimized_fog_calls"]:
        raise RuntimeError("Hoisted fog table did not reduce fog evaluations")

    left, top, label = 40, 24, 19
    sheet = Image.new("RGB", (left + 4 * PANEL[0], top + 3 * (PANEL[1] + label)),
                      (11, 11, 18))
    draw = ImageDraw.Draw(sheet)
    for col, frame in enumerate(ROUTE_FRAMES):
        draw.text((left + col * PANEL[0] + 4, 5), f"FRAME {frame:03}", fill=(231, 220, 189))
    for row, name in enumerate(PRESET_NAMES):
        y = top + row * (PANEL[1] + label)
        draw.text((3, y + 4), name.upper().replace("-", "\n"), fill=(231, 220, 189))
        for col, frame in enumerate(ROUTE_FRAMES):
            x = left + col * PANEL[0]
            sheet.paste(panels[(row, frame)], (x, y))
            draw.rectangle((x, y, x + PANEL[0] - 1, y + PANEL[1] - 1), outline=(100, 74, 43))
    sheet.save(PREVIEWS / "stormglass-v2m-contact-sheet.png", optimize=True)
    (PREVIEWS / "preview-manifest.json").write_text(
        json.dumps({"render": "native 320x240 RGB565, Ember palette; host-only", "frames": records}, indent=2) + "\n",
        encoding="utf-8",
    )
    print(f"contact sheet: {PREVIEWS / 'stormglass-v2m-contact-sheet.png'}")
    print("animation=PASS preset-differences=PASS endpoint-auditions=PASS")
    print("reference-parity=PASS quotient-stepper-count=PASS hoisted-fog-count=PASS")


if __name__ == "__main__":
    main()
