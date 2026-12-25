#!/usr/bin/env python3
"""Convert native v2d harness PPM frames to lossless PNGs and a review montage."""
from pathlib import Path
import argparse

from PIL import Image, ImageDraw


def main() -> int:
    default_root = Path(__file__).resolve().parents[1] / "build-v2d"
    parser = argparse.ArgumentParser()
    parser.add_argument("directory", nargs="?", type=Path, default=default_root)
    args = parser.parse_args()
    root = args.directory.resolve()
    ppm_files = sorted(root.glob("stormglass_v2d_p*_f*.ppm"))
    for path in ppm_files:
        Image.open(path).save(path.with_suffix(".png"))

    if not ppm_files and not list(root.glob("stormglass_v2d_p*_f*.png")):
        parser.error(f"no v2d PPM or PNG snapshots found in {root}")

    review = [root / f"stormglass_v2d_p{preset}_f{frame:03}.png"
              for preset in range(3) for frame in (0, 200, 400)]
    missing = [path for path in review if not path.exists()]
    if missing:
        parser.error("missing montage inputs: " + ", ".join(path.name for path in missing))

    montage = Image.new("RGB", (960, 780), (5, 5, 7))
    for index, path in enumerate(review):
        frame = Image.open(path).convert("RGB").resize((320, 240))
        tile = Image.new("RGB", (320, 260), (18, 20, 28))
        tile.paste(frame, (0, 20))
        ImageDraw.Draw(tile).text((8, 4), path.stem, fill=(235, 235, 235))
        montage.paste(tile, ((index % 3) * 320, (index // 3) * 260))
    output = root / "stormglass_v2d_montage.png"
    montage.save(output)
    action = f"converted {len(ppm_files)} PPM snapshots" if ppm_files else "used existing PNG snapshots"
    print(f"{action}; wrote {output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
