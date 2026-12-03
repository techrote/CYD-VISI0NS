#!/usr/bin/env python3
"""Assemble native-size shader previews into a labeled host-only contact sheet."""

from __future__ import annotations

import hashlib
import json
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


ROOT = Path(__file__).resolve().parent
OUTPUT = ROOT / "previews"
ITEMS = (
    ("Silk Flow", "flow/previews/silk_flow_frame091_hue19.png"),
    ("Braided Currents", "flow/previews/braided_currents_frame091_hue19.png"),
    ("Pool Caustics", "caustics/previews/pool_caustics-frame47.png"),
    ("Turbulent Marble", "caustics/previews/turbulent_marble-frame47.png"),
    ("Liquid Crystal", "optics/previews/liquid_crystal_096.png"),
    ("Thin-Film Moire", "optics/previews/thin_film_moire_096.png"),
)
CELL_W, IMAGE_H, LABEL_H, GAP = 320, 240, 24, 8
COLS, ROWS = 3, 2


def sha(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main() -> None:
    OUTPUT.mkdir(parents=True, exist_ok=True)
    sheet = Image.new(
        "RGB", (COLS * CELL_W + (COLS + 1) * GAP,
                ROWS * (IMAGE_H + LABEL_H) + (ROWS + 1) * GAP),
        (12, 14, 18),
    )
    draw = ImageDraw.Draw(sheet)
    font = ImageFont.load_default()
    inputs = []
    for index, (label, relative) in enumerate(ITEMS):
        path = ROOT / relative
        image = Image.open(path).convert("RGB")
        if image.size != (CELL_W, IMAGE_H):
            raise ValueError(f"{path} is {image.size}, expected {(CELL_W, IMAGE_H)}")
        col, row = index % COLS, index // COLS
        x = GAP + col * (CELL_W + GAP)
        y = GAP + row * (IMAGE_H + LABEL_H + GAP)
        sheet.paste(image, (x, y + LABEL_H))
        draw.text((x + 2, y + 5), label, fill=(225, 232, 245), font=font)
        inputs.append({"path": relative, "sha256": sha(path), "size": [CELL_W, IMAGE_H]})
    result = OUTPUT / "shader-textures-contact-sheet.png"
    sheet.save(result, optimize=False)
    manifest = {
        "status": "HOST_PREVIEWS_ONLY_NOT_LCD_CAPTURE",
        "output": result.name,
        "output_size": list(sheet.size),
        "output_sha256": sha(result),
        "cell_size": [CELL_W, IMAGE_H],
        "label_pixels": LABEL_H,
        "inputs": inputs,
    }
    (OUTPUT / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(manifest, indent=2))


if __name__ == "__main__":
    main()
