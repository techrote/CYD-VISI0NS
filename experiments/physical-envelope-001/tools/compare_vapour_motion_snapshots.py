#!/usr/bin/env python3
"""Compare time-separated native LCD GRAM screenshots for vapour motion."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import sys
from PIL import Image


def load(path):
    match = re.search(r't(\d+)', path.stem)
    if not match:
        raise ValueError(f'{path}: filename must include a tick such as t017')
    image = Image.open(path).convert('RGB')
    if image.size != (240, 320):
        raise ValueError(f'{path}: expected native portrait 240x320, got {image.size}')
    return {
        'path': path.as_posix(),
        'tick': int(match.group(1)),
        'sha256': hashlib.sha256(path.read_bytes()).hexdigest(),
        'image': image,
    }


def compare(a, b):
    if a['image'].size != b['image'].size:
        raise ValueError('All screenshots must have the same dimensions')
    pa = a['image'].load()
    pb = b['image'].load()
    width, height = a['image'].size
    changed = 0
    delta = 0
    for y in range(height):
        for x in range(width):
            ca = pa[x, y]
            cb = pb[x, y]
            d0 = abs(ca[0] - cb[0])
            d1 = abs(ca[1] - cb[1])
            d2 = abs(ca[2] - cb[2])
            if d0 or d1 or d2:
                changed += 1
            delta += d0 + d1 + d2
    pixels = width * height
    return {
        'from_tick': a['tick'],
        'to_tick': b['tick'],
        'changed_pixels': changed,
        'total_pixels': pixels,
        'changed_percent': round(changed * 100.0 / pixels, 4),
        'mean_absolute_channel_delta_8bit': round(delta / (pixels * 3), 4),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('images', nargs='+', type=Path, help='native portrait PNGs whose filenames contain tNNN')
    parser.add_argument('--output', type=Path, help='write JSON report (default: stdout)')
    args = parser.parse_args()
    if len(args.images) < 2:
        parser.error('provide at least two screenshots')
    items = sorted((load(path) for path in args.images), key=lambda item: item['tick'])
    if len({item['tick'] for item in items}) != len(items):
        parser.error('screenshot ticks must be unique')
    report = {
        'classification': 'Native LCD GRAM screenshot comparison; not a camera recording',
        'dimensions': '240x320 RGB',
        'images': [{key: item[key] for key in ('path', 'tick', 'sha256')} for item in items],
        'adjacent_pairs': [compare(a, b) for a, b in zip(items, items[1:])],
    }
    data = json.dumps(report, indent=2) + '\n'
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(data, encoding='utf-8')
    else:
        sys.stdout.write(data)


if __name__ == '__main__':
    main()
