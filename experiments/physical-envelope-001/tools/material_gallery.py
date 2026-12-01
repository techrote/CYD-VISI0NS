"""Decode the deterministic native RGB565 material gallery to PNG, GIF and contact sheet."""
import argparse
import csv
import hashlib
import json
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw


def decode(path):
    data = np.frombuffer(path.read_bytes(), dtype='<u2')
    if data.size != 320 * 240:
        raise ValueError('Expected 320x240 RGB565: ' + str(path))
    rgb = np.stack(((data >> 11) * 255 // 31,
                    ((data >> 5) & 63) * 255 // 63,
                    (data & 31) * 255 // 31), axis=-1)
    return Image.fromarray(rgb.astype(np.uint8).reshape((240, 320, 3)))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--input', type=Path, required=True,
                        help='directory produced by tools/material_gallery')
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    records = list(csv.DictReader((args.input / 'manifest.csv').open(newline='')))
    effects = list(dict.fromkeys(row['effect'] for row in records))
    if len(effects) < 8 or len(records) != len(effects) * 24:
        raise ValueError(f'Expected at least eight effects and 24 frames each; found {len(effects)} and {len(records)} rows')

    columns = 4
    gallery_rows = (len(effects) + columns - 1) // columns
    cards = Image.new('RGB', (columns * 320, 30 + gallery_rows * 270), '#0a1018')
    draw = ImageDraw.Draw(cards)
    index = {'classification': 'Native host RGB565 output; appearance preview only, not physical evidence',
             'width': 320, 'height': 240, 'effects': {}}
    for cell, effect in enumerate(effects):
        effect_rows = [row for row in records if row['effect'] == effect]
        images = []
        samples = []
        for row in effect_rows:
            tick = int(row['tick'])
            source = args.input / f'{effect}-t{tick:03d}.rgb565le'
            image = decode(source)
            images.append(image)
            samples.append(tick)
            if tick == 17:
                image.save(args.output / f'{effect}-frame17.png')
        wide = Image.new('RGB', (320 * len(images), 240))
        for pos, image in enumerate(images):
            wide.paste(image, (320 * pos, 0))
        palette = wide.quantize(colors=256)
        frames = [image.quantize(palette=palette, dither=Image.Dither.NONE) for image in images]
        gif = args.output / f'{effect}.gif'
        frames[0].save(gif, save_all=True, append_images=frames[1:],
                       duration=400, loop=0, optimize=False)
        contact = Image.new('RGB', (1280, 540), '#0a1018')
        label = ImageDraw.Draw(contact)
        for pos in range(8):
            frame_index = round(pos * (len(images) - 1) / 7)
            x, y = (pos % 4) * 320, (pos // 4) * 270
            contact.paste(images[frame_index], (x, y))
            label.text((x + 6, y + 244), f'{effect}  tick {samples[frame_index]}', fill='#f1f4f7')
        contact.save(args.output / f'{effect}-contact.png')
        showcase_index = 6 if effect == 'rocket' else len(images) // 2
        cards.paste(images[showcase_index],
                    ((cell % columns) * 320, 30 + (cell // columns) * 270))
        draw.text(((cell % columns) * 320 + 6, 30 + (cell // columns) * 270 + 244),
                  f'{effect}  tick {samples[showcase_index]}', fill='#f1f4f7')
        index['effects'][effect] = {
            'ticks': samples,
            'first_frame_fnv32': next(row['fnv32'] for row in effect_rows if int(row['tick']) == 17),
            'raw_rgb565le_sha256': {
                str(int(row['tick'])): hashlib.sha256((args.input / f"{effect}-t{int(row['tick']):03d}.rgb565le").read_bytes()).hexdigest()
                for row in effect_rows
            },
            'gif_sha256': hashlib.sha256(gif.read_bytes()).hexdigest(),
        }
    cards.save(args.output / 'materials-contact.png')
    (args.output / 'index.json').write_text(json.dumps(index, indent=2) + '\n')
    print(args.output / 'materials-contact.png')
    for effect in effects:
        print(args.output / f'{effect}.gif')


if __name__ == '__main__':
    main()
