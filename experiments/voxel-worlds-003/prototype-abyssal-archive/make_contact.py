"""Convert target-harness PPM audition captures to PNG and a three-up sheet."""
from pathlib import Path

from PIL import Image, ImageDraw


EVIDENCE = Path(__file__).parent / "evidence-native-001"
PRESETS = ("Blue Archive", "Silted Gallery", "Coral Reliquary")


def main() -> None:
    captures = []
    for index in range(3):
        ppm = EVIDENCE / f"preview-preset{index}.ppm"
        png = EVIDENCE / f"preview-preset{index}.png"
        image = Image.open(ppm).convert("RGB")
        if image.size != (320, 240):
            raise ValueError(f"unexpected capture size {image.size}: {ppm}")
        image.save(png)
        captures.append(image)

    sheet = Image.new("RGB", (320 * 3, 240 + 22), (10, 12, 20))
    draw = ImageDraw.Draw(sheet)
    for i, image in enumerate(captures):
        sheet.paste(image, (i * 320, 22))
        draw.text((i * 320 + 4, 5), PRESETS[i], fill=(240, 244, 249))
    sheet.save(EVIDENCE / "contact.png")


if __name__ == "__main__":
    main()
