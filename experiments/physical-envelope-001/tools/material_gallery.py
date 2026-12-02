"""Decode the deterministic native RGB565 material gallery to PNG, GIF and contact sheet."""
import argparse
import csv
import hashlib
import json
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw


def decode(path, width=320, height=240):
    data = np.frombuffer(path.read_bytes(), dtype='<u2')
    if data.size != width * height:
        raise ValueError(f'Expected {width}x{height} RGB565: {path}')
    rgb = np.stack(((data >> 11) * 255 // 31,
                    ((data >> 5) & 63) * 255 // 63,
                    (data & 31) * 255 // 31), axis=-1)
    return Image.fromarray(rgb.astype(np.uint8).reshape((height, width, 3)))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--input', type=Path, required=True,
                        help='directory produced by tools/material_gallery')
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    records = list(csv.DictReader((args.input / 'manifest.csv').open(newline='')))
    effects = list(dict.fromkeys(row['effect'] for row in records))
    if not records:
        raise ValueError('Empty material manifest')
    width, height = int(records[0]['width']), int(records[0]['height'])
    portrait = (width, height) == (240, 320)
    if any((int(row['width']), int(row['height'])) != (width, height) for row in records):
        raise ValueError('Mixed frame dimensions in one gallery')
    if portrait:
        if (set(effects) != {'fire', 'smoke', 'steam'} or len(records) != 72
                or any(row.get('orientation') != 'portrait-native' or row.get('rotation') != '0'
                       for row in records)):
            raise ValueError('Portrait gallery must contain native 240x320 fire/smoke/steam frames at rotation 0')
    elif len(effects) < 8 or len(records) != len(effects) * 24:
        raise ValueError(f'Expected at least eight effects and 24 frames each; found {len(effects)} and {len(records)} rows')

    columns = 3 if portrait else 4
    gallery_rows = (len(effects) + columns - 1) // columns
    card_height = height + 30 if portrait else 270
    cards = Image.new('RGB', (columns * width, 30 + gallery_rows * card_height), '#0a1018')
    draw = ImageDraw.Draw(cards)
    index = {'classification': 'Native host RGB565 output; appearance preview only, not physical evidence',
             'width': width, 'height': height,
             'orientation': 'portrait-native' if portrait else 'landscape', 'effects': {}}
    for cell, effect in enumerate(effects):
        effect_rows = [row for row in records if row['effect'] == effect]
        images = []
        samples = []
        for row in effect_rows:
            tick = int(row['tick'])
            source = args.input / f'{effect}-t{tick:03d}.rgb565le'
            image = decode(source, width, height)
            images.append(image)
            samples.append(tick)
            if tick == 17:
                image.save(args.output / f'{effect}-frame17.png')
        wide = Image.new('RGB', (width * len(images), height))
        for pos, image in enumerate(images):
            wide.paste(image, (width * pos, 0))
        palette = wide.quantize(colors=256)
        frames = [image.quantize(palette=palette, dither=Image.Dither.NONE) for image in images]
        gif = args.output / f'{effect}.gif'
        frames[0].save(gif, save_all=True, append_images=frames[1:],
                       duration=400, loop=0, optimize=False)
        contact = Image.new('RGB', (width * 4, (height + 30) * 2), '#0a1018')
        label = ImageDraw.Draw(contact)
        for pos in range(8):
            frame_index = round(pos * (len(images) - 1) / 7)
            x, y = (pos % 4) * width, (pos // 4) * (height + 30)
            contact.paste(images[frame_index], (x, y))
            label_y = y + height + 5 if portrait else y + 244
            label.text((x + 6, label_y), f'{effect}  tick {samples[frame_index]}', fill='#f1f4f7')
        contact.save(args.output / f'{effect}-contact.png')
        showcase_index = 6 if effect == 'rocket' else len(images) // 2
        cards.paste(images[showcase_index],
                    ((cell % columns) * width, 30 + (cell // columns) * card_height))
        label_y = 30 + (cell // columns) * card_height + (height + 5 if portrait else 244)
        draw.text(((cell % columns) * width + 6, label_y),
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
