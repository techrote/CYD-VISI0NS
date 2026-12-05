#!/usr/bin/env python3
"""Convert native PPM host captures and assemble an unscaled contact sheet."""

from __future__ import annotations

import hashlib
import json
from pathlib import Path

from PIL import Image


ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"
PREVIEWS = ROOT / "previews"
PRESETS = ("Eye of Glass", "Electric Gale", "Copper Vortex")
FRAMES = (0, 180, 360, 540)


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main() -> None:
    PREVIEWS.mkdir(parents=True, exist_ok=True)
    sheet = Image.new("RGB", (320 * len(PRESETS), 240 * len(FRAMES)))
    rows = []
    for row, frame in enumerate(FRAMES):
        for col, preset in enumerate(PRESETS):
            stem = f"stormglass-v2g-p{col}-f{frame:03d}"
            ppm = BUILD / f"{stem}.ppm"
            png = PREVIEWS / f"{stem}.png"
            with Image.open(ppm) as image:
                image.load()
                if image.size != (320, 240):
                    raise SystemExit(f"unexpected resolution in {ppm}: {image.size}")
                image.save(png, optimize=True)
                sheet.paste(image, (col * 320, row * 240))
            digest = sha256(png)
            rows.append({"preset": preset, "frame": frame, "width": 320, "height": 240,
                         "file": png.name, "sha256": digest})
    sheet_path = PREVIEWS / "stormglass-v2g-contact-sheet.png"
    sheet.save(sheet_path, optimize=True)
    controls_sheet = Image.new("RGB", (640, 480))
    controls = []
    for pace in range(2):
        for eye in range(2):
            stem = f"stormglass-v2g-control-p{pace}-h{eye}-f180"
            ppm = BUILD / f"{stem}.ppm"
            png = PREVIEWS / f"{stem}.png"
            with Image.open(ppm) as image:
                image.load()
                if image.size != (320, 240):
                    raise SystemExit(f"unexpected resolution in {ppm}: {image.size}")
                image.save(png, optimize=True)
                controls_sheet.paste(image, (eye * 320, pace * 240))
            controls.append({"pace": pace, "camera_eye": 22 + 6 * eye,
                             "frame": 180, "width": 320, "height": 240,
                             "file": png.name, "sha256": sha256(png)})
    controls_sheet_path = PREVIEWS / "stormglass-v2g-control-endpoints.png"
    controls_sheet.save(controls_sheet_path, optimize=True)
    (PREVIEWS / "manifest.json").write_text(
        json.dumps({"render_size": [320, 240], "contact_sheet_size": list(sheet.size),
                    "scaled": False,
                    "source_sha256": sha256(ROOT / "src" / "stormglass_v2g.cpp"),
                    "harness_sha256": sha256(ROOT / "tools" / "stormglass_v2g_host.cpp"),
                    "host_executable_sha256": sha256(BUILD / "stormglass_v2g_host.exe"),
                    "panels": rows,
                    "controls_contact_sheet_size": list(controls_sheet.size),
                    "controls_contact_sheet_sha256": sha256(controls_sheet_path),
                    "control_panels": controls}, indent=2) + "\n",
        encoding="utf-8")
    print(f"wrote {len(rows)} route PNGs + {len(controls)} control-endpoint PNGs and two unscaled sheets")


if __name__ == "__main__":
    main()
