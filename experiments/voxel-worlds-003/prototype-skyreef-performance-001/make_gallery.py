from pathlib import Path
import argparse

from PIL import Image, ImageDraw


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--evidence", type=Path, default=Path("native-evidence-001"))
    args = parser.parse_args()
    frames = (0, 59, 119, 179)
    labels = (
        "OPAL ARCHIPELAGO / MINERAL",
        "TEAL CLOUDSEA / TIDAL",
        "NIGHTGLASS REACH / ION",
    )
    sheet = Image.new("RGB", (4 * 480, 3 * 388), (14, 16, 26))
    draw = ImageDraw.Draw(sheet)
    for preset in range(3):
        for column, frame in enumerate(frames):
            path = args.evidence / f"preview-p{preset}-f{frame:03d}.ppm"
            image = Image.open(path).convert("RGB").resize((480, 360), Image.Resampling.NEAREST)
            x, y = column * 480, preset * 388
            sheet.paste(image, (x, y + 28))
            draw.text((x + 6, y + 6), f"{labels[preset]} / frame {frame}", fill=(230, 235, 245))
    sheet.save(args.evidence / "contact-sheet.png")
    for preset in range(3):
        images = [Image.open(args.evidence / f"preview-p{preset}-f{frame:03d}.ppm").convert("RGB")
                  for frame in frames]
        images[0].save(args.evidence / f"motion-p{preset}.gif", save_all=True,
                       append_images=images[1:], duration=350, loop=0)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
