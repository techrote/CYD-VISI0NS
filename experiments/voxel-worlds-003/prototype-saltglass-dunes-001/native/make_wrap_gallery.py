from pathlib import Path
import argparse

from PIL import Image, ImageDraw


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--evidence", type=Path, required=True)
    args = parser.parse_args()
    width, height, label_h = 320, 240, 20
    states = (("before", "seam 1 before"), ("after", "seam 1 after"),
              ("before-2", "seam 2 before"), ("after-2", "seam 2 after"))
    sheet = Image.new("RGB", (width * len(states), (height + label_h) * 3), (10, 12, 20))
    draw = ImageDraw.Draw(sheet)
    for preset in range(3):
        for column, (suffix, label) in enumerate(states):
            path = args.evidence / f"route-wrap-p{preset}-{suffix}.ppm"
            image = Image.open(path).convert("RGB")
            x, y = column * width, preset * (height + label_h)
            sheet.paste(image, (x, y + label_h))
            draw.text((x + 4, y + 4), f"preset {preset} / {label}", fill=(230, 235, 245))
    sheet.save(args.evidence / "route-wrap-contact-sheet.png")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
