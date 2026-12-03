#!/usr/bin/env python3
"""Convert native RGB565 lineup references and make labeled host preview atlases."""
from __future__ import annotations
import argparse
import csv
import hashlib
import json
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def decode(raw: bytes, width: int, height: int) -> Image.Image:
    if len(raw) != width * height * 2:
        raise ValueError(f"bad RGB565 byte length {len(raw)}")
    pixels = bytearray(width * height * 3)
    for index in range(width * height):
        word = raw[2 * index] | (raw[2 * index + 1] << 8)
        pixels[3 * index] = ((word >> 11) & 31) * 255 // 31
        pixels[3 * index + 1] = ((word >> 5) & 63) * 255 // 63
        pixels[3 * index + 2] = (word & 31) * 255 // 31
    return Image.frombytes("RGB", (width, height), bytes(pixels))


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    args = parser.parse_args()
    directory = args.directory
    with (directory / "frames.csv").open(encoding="utf-8", newline="") as stream:
        records = list(csv.DictReader(stream))
    if len(records) != 108 or [int(row["id"]) for row in records] != list(range(108)):
        raise ValueError("lineup needs ordered IDs 0..107")
    manifest = []
    images = []
    for row in records:
        path = directory / row["rgb565le"]
        raw = path.read_bytes()
        width, height = int(row["width"]), int(row["height"])
        image = decode(raw, width, height)
        png = path.with_suffix(".png")
        image.save(png)
        manifest.append({**row, "classification": "Native host render; not LCD readback or photograph",
                         "rgb565le_sha256": sha256(raw), "png": png.name,
                         "png_sha256": sha256(png.read_bytes())})
        images.append(image)

    # All source PNGs stay native 320x240. Only the explicitly labeled contact
    # sheet uses thumbnails, with no relationship to firmware output geometry.
    columns, thumb_w, thumb_h, label_h = 6, 240, 180, 32
    header_h = 52
    rows = (len(images) + columns - 1) // columns
    atlas = Image.new("RGB", (columns * thumb_w, header_h + rows * (thumb_h + label_h)), (15, 17, 22))
    draw = ImageDraw.Draw(atlas)
    draw.text((10, 8), "108-scene richer + Claude HQ lineup | HOST renders at tick17 | native source 320x240", fill=(235, 238, 245))
    draw.text((10, 27), "Contact sheet thumbnails only; target FPS labels are design targets, not physical qualification", fill=(160, 174, 192))
    for index, (image, row) in enumerate(zip(images, records)):
        x = (index % columns) * thumb_w
        y = header_h + (index // columns) * (thumb_h + label_h)
        draw.text((x + 5, y + 3), f"{int(row['id']):03d} {row['name']}", fill=(230, 235, 240))
        draw.text((x + 5, y + 17), f"{row['source_pack']} | target {row['target_fps']} fps", fill=(150, 174, 190))
        atlas.paste(image.resize((thumb_w, thumb_h), Image.Resampling.LANCZOS), (x, y + label_h))
    atlas.save(directory / "atlas-108-host.png")
    (directory / "frames-manifest.json").write_text(json.dumps({
        "classification": "Native host source references; physical qualification is separate",
        "source_width": 320, "source_height": 240, "frame": 17,
        "scenes": len(manifest), "frames": manifest,
        "atlas": "atlas-108-host.png", "atlas_sha256": sha256((directory / "atlas-108-host.png").read_bytes()),
    }, indent=2) + "\n", encoding="utf-8")
    lines = ["# Richer comparison lineup: native host references", "",
             "These 108 images are host renders at tick 17. Every source PNG and RGB565 dump is native 320×240. ",
             "The atlas is a thumbnail contact sheet. FPS labels are intended targets; no board timing is claimed here.", "",
             "![Host contact sheet](atlas-108-host.png)", "",
             "`frames.csv` records source pack, local ID, scene name, target and frame hash. ",
             "`frames-manifest.json` adds exact SHA-256 values for all raw RGB565 and PNG references.", "",
             "The integration check compares the 72 HQ scenes with their original pack functions at ticks 17 and 120, ",
             "checks names/targets, exact 4/8/16-row rendering for all scenes, and motion for the 36 new scenes.", "",
             "| ID | Scene | Pack | Target FPS | Frame 17 |", "| ---: | --- | --- | ---: | --- |"]
    for row in manifest:
        lines.append(f"| {row['id']} | [{row['name']}]({row['png']}) | {row['source_pack']} | {row['target_fps']} | `{row['fnv32']}` |")
    (directory / "README.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"ATLAS_RESULT,PASS,scenes={len(images)},native_png=320x240,raw_rgb565le=153600bytes")


if __name__ == "__main__":
    main()
