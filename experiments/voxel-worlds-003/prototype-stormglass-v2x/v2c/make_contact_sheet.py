"""Create a labelled 3x3 external contact sheet from native 320x240 PNGs."""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
PREVIEWS = HERE / "previews"
cell_w, image_h, label_h = 320, 240, 26
sheet = Image.new("RGB", (cell_w * 3, (image_h + label_h) * 3), (20, 22, 28))
draw = ImageDraw.Draw(sheet)
font = ImageFont.load_default()

for row, frame in enumerate((0, 48, 96)):
    for column, preset in enumerate((0, 1, 2)):
        name = f"stormglass-v2c-preset-{preset}-frame-{frame:03d}.png"
        image = Image.open(PREVIEWS / name).convert("RGB")
        x, y = column * cell_w, row * (image_h + label_h)
        draw.text((x + 8, y + 6), f"PRESET {preset} / FRAME {frame}", fill=(238, 242, 248), font=font)
        sheet.paste(image, (x, y + label_h))

sheet.save(PREVIEWS / "stormglass-v2c-contact-sheet.png")
