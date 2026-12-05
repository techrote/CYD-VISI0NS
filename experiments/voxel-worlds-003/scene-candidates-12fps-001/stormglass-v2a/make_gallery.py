from __future__ import annotations

import argparse
from pathlib import Path

from PIL import Image


FRAMES = (0, 35, 71, 107, 143, 179)
PALETTE_NAMES = ("cobalt-break", "ember-breach", "green-tempest")


def main() -> int:
    parser = argparse.ArgumentParser(description="Assemble native-resolution Stormglass v2a evidence images.")
    parser.add_argument("--evidence", type=Path, default=Path(__file__).parent / "native-evidence-001")
    args = parser.parse_args()
    root = args.evidence

    palettes = []
    for preset in range(3):
        frames = [Image.open(root / f"p{preset}-f{frame:03d}.ppm").convert("RGB") for frame in FRAMES]
        if any(frame.size != (320, 240) for frame in frames):
            raise SystemExit(f"preset {preset}: capture was not native 320x240")
        animation = root / f"motion-p{preset}.gif"
        frames[0].save(animation, save_all=True, append_images=frames[1:], duration=180,
                       loop=0, optimize=False, disposal=2)
        frames[3].save(root / f"preview-p{preset}-{PALETTE_NAMES[preset]}.png", optimize=False)
        palettes.append(frames[3])

    # Six native-size frames expose the route change without adding labels or
    # scaling the scene output. The GIFs above remain the motion audition.
    keyframes = [Image.open(root / f"p0-f{frame:03d}.ppm").convert("RGB") for frame in FRAMES]
    motion_sheet = Image.new("RGB", (960, 480))
    for i, frame in enumerate(keyframes):
        motion_sheet.paste(frame, ((i % 3) * 320, (i // 3) * 240))
    motion_sheet.save(root / "motion-keyframes-p0.png", optimize=False)

    # Each view remains 320x240; this is a side-by-side audit sheet, not a
    # downscaled rendering path in the candidate scene.
    contact = Image.new("RGB", (960, 240))
    for i, frame in enumerate(palettes):
        contact.paste(frame, (i * 320, 0))
    contact.save(root / "three-palettes-native.png", optimize=False)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
