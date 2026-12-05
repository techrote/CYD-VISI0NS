#!/usr/bin/env python3
"""Reproducible native-size image comparisons for the citadel candidate."""
from __future__ import annotations

import hashlib
import json
from pathlib import Path
from PIL import Image, ImageChops, ImageStat

ROOT = Path(__file__).resolve().parent
GALLERY = ROOT / "gallery"
PAIRS = [
    ("depth84_vs_depth56", "brass-steeper-high-eye.png", "depth-56-steeper-high-eye.png"),
    ("depth84_vs_depth48", "brass-steeper-high-eye.png", "depth-48-steeper-high-eye.png"),
    ("depth56_vs_depth48", "depth-56-steeper-high-eye.png", "depth-48-steeper-high-eye.png"),
    ("default_vs_steeper_horizon", "brass-default.png", "brass-steeper.png"),
    ("steeper_vs_higher_eye", "brass-steeper.png", "brass-steeper-high-eye.png"),
    ("one_update_motion", "motion-frame-160.png", "motion-frame-161.png"),
]


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for chunk in iter(lambda: handle.read(1 << 20), b""):
            digest.update(chunk)
    return digest.hexdigest()


def compare(label: str, left_name: str, right_name: str) -> dict:
    left_path, right_path = GALLERY / left_name, GALLERY / right_name
    left = Image.open(left_path).convert("RGB")
    right = Image.open(right_path).convert("RGB")
    if left.size != (320, 240) or right.size != (320, 240):
        raise ValueError(f"native-size requirement failed for {label}: {left.size}, {right.size}")
    delta = ImageChops.difference(left, right)
    raw_delta = delta.tobytes()
    differing = sum(
        1 for offset in range(0, len(raw_delta), 3)
        if raw_delta[offset] or raw_delta[offset + 1] or raw_delta[offset + 2]
    )
    result = {
        "comparison": label,
        "left": left_name,
        "left_sha256": sha256(left_path),
        "right": right_name,
        "right_sha256": sha256(right_path),
        "changed_pixels": differing,
        "total_pixels": 320 * 240,
        "changed_percent": round(differing * 100 / (320 * 240), 4),
        "mean_abs_rgb_delta": [round(v, 5) for v in ImageStat.Stat(delta).mean],
        "changed_bbox": list(delta.getbbox()) if delta.getbbox() else None,
    }
    print(json.dumps(result, sort_keys=True))
    return result


def main() -> int:
    # Preserve the source PPMs; PNG copies are convenient for visual review.
    for ppm in sorted(GALLERY.glob("*.ppm")):
        with Image.open(ppm) as image:
            if image.size != (320, 240):
                raise ValueError(f"non-native output {ppm}: {image.size}")
            image.save(ppm.with_suffix(".png"))
    report = {
        "scope": "host-rendered candidate only; not physical LCD readback",
        "resolution": [320, 240],
        "comparisons": [compare(*pair) for pair in PAIRS],
    }
    output = GALLERY / "visual-differences.json"
    output.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(f"wrote {output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
