#!/usr/bin/env python3
"""Convert native PPM auditions to PNG and a compact navigation sheet."""
from __future__ import annotations

import hashlib
import json
import pathlib

from PIL import Image, ImageOps, ImageDraw

ROOT = pathlib.Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"
OUT = ROOT / "evidence" / "previews"
OUT.mkdir(parents=True, exist_ok=True)
PRESETS = ("blue-current", "low-sun", "viridian-squall")
FRAMES = (0, 48, 144, 288)

items = []
tiles = []
for preset in PRESETS:
    for frame in FRAMES:
        stem = f"{preset}-f{frame:03d}"
        ppm = BUILD / f"{stem}.ppm"
        png = OUT / f"{stem}.png"
        image = Image.open(ppm).convert("RGB")
        if image.size != (320, 240):
            raise RuntimeError(f"{ppm} is {image.size}, expected native 320x240")
        image.save(png, optimize=False)
        digest = hashlib.sha256(png.read_bytes()).hexdigest()
        items.append({
            "path": f"evidence/previews/{png.name}",
            "preset": preset,
            "frame": frame,
            "native_dimensions": "320x240",
            "sha256": digest,
            "source": "host-rendered reference; not a panel capture"
        })
        thumb = image.resize((160, 120), Image.Resampling.NEAREST)
        tiles.append((preset, frame, thumb))

sheet = Image.new("RGB", (3 * 166 + 42, 4 * 144 + 30), (10, 15, 24))
draw = ImageDraw.Draw(sheet)
for column, preset in enumerate(PRESETS):
    draw.text((column * 166 + 44, 4), preset.upper(), fill=(218, 231, 239))
for index, (preset, frame, thumb) in enumerate(tiles):
    row = index % 4
    column = index // 4
    x = column * 166 + 42
    y = row * 144 + 24
    draw.text((3, y + 3), f"{frame:03d}", fill=(191, 211, 222))
    sheet.paste(thumb, (x, y))
    draw.rectangle((x, y, x + 159, y + 119), outline=(76, 96, 112), width=1)

contact = OUT / "stormglass-v2n-contact-sheet.png"
sheet.save(contact, optimize=False)
items.append({
    "path": f"evidence/previews/{contact.name}",
    "native_dimensions": "contact sheet; each source frame is 320x240",
    "sha256": hashlib.sha256(contact.read_bytes()).hexdigest(),
    "source": "host-rendered navigation sheet; nearest-neighbour thumbnails"
})
manifest = {
    "scene": "Stormglass v2n — Breakwater Switchback",
    "capture_dimensions": "320x240 RGB565 output expanded for PPM/PNG viewing",
    "schedule_comparison": "serial vs PR27 interleaved two-lane vs PR27 grouped-four; exact hashes and pixels required",
    "frames": list(FRAMES),
    "presets": list(PRESETS),
    "images": items
}
(OUT / "preview-manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
print(f"preview PNGs={len(FRAMES) * len(PRESETS)} contact_sheet={contact}")
print("source render dimensions=320x240; contact thumbnails=160x120 nearest-neighbour")
