#!/usr/bin/env python3
"""Produce deterministic native frames, controls and a 12-view route sheet."""
from __future__ import annotations

import json
import re
import subprocess
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
EXE = ROOT / "build" / "stormglass_v2k_preview.exe"
BUILD = ROOT / "build"
PREVIEWS = ROOT / "evidence" / "previews"
PRESET_NAMES = ("slate-deluge", "cold-lightning", "silt-glow")
ROUTE_FRAMES = (0, 84, 240, 324)
PANEL = (160, 120)


def audition(preset: int, frames: int, horizon: int, pace: float,
             eye: float, stem: str) -> tuple[dict[str, object], Image.Image]:
    ppm = BUILD / f"{stem}.ppm"
    png = PREVIEWS / f"{stem}.png"
    result = subprocess.run(
        [str(EXE), str(preset), str(frames), str(ppm), str(horizon), str(pace), str(eye)],
        check=True, capture_output=True, text=True,
    )
    line = result.stderr.strip().splitlines()[-1]
    if "replay=PASS" not in line:
        raise RuntimeError(f"Deterministic replay failed: {line}")
    fields = dict(re.findall(r"([a-z0-9_]+)=([^ ]+)", line))
    if fields.get("arena") != "101376":
        raise RuntimeError(f"Unexpected arena use in {line}")
    with Image.open(ppm) as source:
        image = source.convert("RGB")
        if image.size != (320, 240):
            raise RuntimeError(f"Non-native frame dimensions: {image.size}")
        image.save(png, optimize=True)
        preview = image.copy()
    record = {
        "preset": PRESET_NAMES[preset], "frames": frames, "horizon": horizon,
        "pace": pace, "eye": eye,
        "preview": str(png.relative_to(ROOT)).replace("\\", "/"),
        "arena_bytes": int(fields["arena"]), "state_hash": fields["state_hash"],
        "rgb565_hash": fields["rgb565_hash"], "replay": "PASS",
    }
    print(line)
    return record, preview


def main() -> None:
    if not EXE.exists():
        raise SystemExit(f"Build the native renderer first: {EXE}")
    BUILD.mkdir(parents=True, exist_ok=True)
    PREVIEWS.mkdir(parents=True, exist_ok=True)
    records: list[dict[str, object]] = []
    frames_by_preset: dict[tuple[int, int], Image.Image] = {}

    for preset, name in enumerate(PRESET_NAMES):
        for frame in ROUTE_FRAMES:
            record, image = audition(preset, frame, -1, 0.52, 0.42,
                                     f"{name}-f{frame:03}")
            records.append(record)
            frames_by_preset[(preset, frame)] = image.resize(PANEL, Image.Resampling.NEAREST)

    # Boundary audition matrix: all horizon/pace/eye extremes are combined in
    # complementary pairs; additional runs isolate the two parameter endpoints.
    controls = (
        (0, 90, 32, 0.52, 0.42, "control-horizon-032"),
        (0, 90, 144, 0.52, 0.42, "control-horizon-144"),
        (1, 180, 82, 0.0, 0.42, "control-pace-000"),
        (1, 180, 82, 1.0, 0.42, "control-pace-100"),
        (2, 180, 82, 0.52, 0.0, "control-eye-000"),
        (2, 180, 82, 0.52, 1.0, "control-eye-100"),
        (0, 480, -1, 0.52, 0.42, "slate-deluge-f480"),
        (1, 600, -1, 0.52, 0.42, "cold-lightning-f600"),
    )
    for preset, frame, horizon, pace, eye, stem in controls:
        record, _ = audition(preset, frame, horizon, pace, eye, stem)
        records.append(record)

    # Verify visual animation and all three material presets change the native image.
    by_key = {(int(r["preset"] == "cold-lightning") + 2 * int(r["preset"] == "silt-glow"),
               int(r["frames"])): str(r["rgb565_hash"]) for r in records[:12]}
    if len({by_key[(0, f)] for f in ROUTE_FRAMES}) != len(ROUTE_FRAMES):
        raise RuntimeError("Route animation did not produce four distinct sampled frames")
    if len({by_key[(preset, ROUTE_FRAMES[2])] for preset in range(3)}) != 3:
        raise RuntimeError("Presets did not produce three distinct frames")
    by_stem = {Path(str(r["preview"])).stem: str(r["rgb565_hash"]) for r in records}
    for low, high in (("control-horizon-032", "control-horizon-144"),
                      ("control-pace-000", "control-pace-100"),
                      ("control-eye-000", "control-eye-100")):
        if by_stem[low] == by_stem[high]:
            raise RuntimeError(f"Control endpoint did not change pixels: {low} / {high}")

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
            sheet.paste(frames_by_preset[(row, frame)], (x, y))
            draw.rectangle((x, y, x + PANEL[0] - 1, y + PANEL[1] - 1), outline=(66, 84, 100))
    sheet.save(PREVIEWS / "stormglass-v2k-contact-sheet.png", optimize=True)
    (PREVIEWS / "preview-manifest.json").write_text(
        json.dumps({"render": "native 320x240, Tidal palette, host-only", "frames": records},
                   indent=2) + "\n", encoding="utf-8")
    print(f"contact sheet: {PREVIEWS / 'stormglass-v2k-contact-sheet.png'}")
    print("animation-hash-check=PASS preset-hash-check=PASS endpoint-auditions=PASS")


if __name__ == "__main__":
    main()
