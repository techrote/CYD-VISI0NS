"""Build labeled contact sheets from the native Saltglass view captures."""
from __future__ import annotations

import argparse
import csv
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


HORIZONS = (72, 54, 42, 32)
DEPTHS = (72, 56, 48)
EYES = (27, 33, 39)
TILE_W, TILE_H = 320, 240
LABEL_H = 24


def load_image(root: Path, depth: int, horizon: int, eye: int) -> Image.Image:
    name = f"depth-{depth}-horizon-{horizon}-eye-{eye}.ppm"
    nested = root / f"depth-{depth}" / name
    path = nested if nested.is_file() else root / name
    image = Image.open(path).convert("RGB")
    if image.size != (TILE_W, TILE_H):
        raise ValueError(f"unexpected native size in {path}: {image.size}")
    return image


def sheet(root: Path, rows: list[list[tuple[int, int, int]]], labels: list[str],
          title: str, output: Path) -> None:
    width = len(HORIZONS) * TILE_W
    header_top = 30
    top = header_top + LABEL_H
    height = top + len(rows) * (LABEL_H + TILE_H)
    result = Image.new("RGB", (width, height), (12, 14, 20))
    draw = ImageDraw.Draw(result)
    font = ImageFont.load_default()
    draw.text((6, 7), title, fill=(235, 235, 240), font=font)
    for x, horizon in enumerate(HORIZONS):
        draw.text((x * TILE_W + 6, header_top + 5), f"horizon row {horizon}",
                  fill=(210, 218, 228), font=font)
    for y, (row, label) in enumerate(zip(rows, labels)):
        draw.text((5, top + 5), label, fill=(210, 218, 228), font=font)
        top += LABEL_H
        for x, (depth, horizon, eye) in enumerate(row):
            image = load_image(root, depth, horizon, eye)
            result.paste(image, (x * TILE_W, top))
        top += TILE_H
    output.parent.mkdir(parents=True, exist_ok=True)
    result.save(output)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("captures", type=Path, help="folder containing native PPM captures")
    parser.add_argument("--output", type=Path, help="output directory; defaults to captures")
    args = parser.parse_args()
    root = args.captures.resolve()
    output = (args.output or root).resolve()
    depth_rows = [[(depth, horizon, 39) for horizon in HORIZONS] for depth in DEPTHS]
    sheet(root, depth_rows, [f"max depth {depth}, eye height 39" for depth in DEPTHS],
          "Saltglass depth comparison | preset 0 | native 320x240 | eye height 39",
          output / "depth-comparison.png")
    eye_rows = [[(72, horizon, eye) for horizon in HORIZONS] for eye in EYES]
    sheet(root, eye_rows, [f"eye height {eye}, max depth 72" for eye in EYES],
          "Saltglass view comparison | preset 0 | native 320x240 | max depth 72",
          output / "eye-height-comparison.png")
    comparisons = []
    for horizon in HORIZONS:
        baseline = load_image(root, 72, horizon, 39)
        for depth in (56, 48):
            candidate = load_image(root, depth, horizon, 39)
            different = sum(pixel_a != pixel_b
                            for pixel_a, pixel_b in zip(baseline.getdata(), candidate.getdata()))
            comparisons.append({"kind": "draw_depth", "horizon_row": horizon,
                                "eye_height": 39, "reference_depth": 72,
                                "candidate_depth": depth, "different_pixels": different,
                                "fraction_of_frame": f"{different / (TILE_W * TILE_H):.6f}"})
    for horizon in HORIZONS:
        baseline = load_image(root, 72, horizon, 27)
        for eye in (33, 39):
            candidate = load_image(root, 72, horizon, eye)
            different = sum(pixel_a != pixel_b
                            for pixel_a, pixel_b in zip(baseline.getdata(), candidate.getdata()))
            comparisons.append({"kind": "camera_height", "horizon_row": horizon,
                                "eye_height": eye, "reference_depth": 72,
                                "candidate_depth": 72, "different_pixels": different,
                                "fraction_of_frame": f"{different / (TILE_W * TILE_H):.6f}"})
    with (output / "pixel-differences.csv").open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=comparisons[0].keys())
        writer.writeheader()
        writer.writerows(comparisons)


if __name__ == "__main__":
    main()
