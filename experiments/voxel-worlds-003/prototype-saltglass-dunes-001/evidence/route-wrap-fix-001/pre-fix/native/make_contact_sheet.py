from pathlib import Path
import sys

from PIL import Image, ImageDraw

root = Path(sys.argv[1])
labels = ["ROSEGLASS DAWN", "BLUE SALT MOON", "VERDIGRIS MIRAGE"]
thumb_w, thumb_h = 320, 240
label_h = 22
sheet = Image.new("RGB", (thumb_w * 3, thumb_h + label_h), (8, 9, 18))
draw = ImageDraw.Draw(sheet)
for index, label in enumerate(labels):
    ppm = root / f"saltglass-preset-{index}.ppm"
    image = Image.open(ppm).convert("RGB")
    image.save(root / f"saltglass-preset-{index}.png")
    sheet.paste(image, (index * thumb_w, label_h))
    draw.text((index * thumb_w + 5, 5), label, fill=(220, 230, 235))
sheet.save(root / "saltglass-atlas.png")
