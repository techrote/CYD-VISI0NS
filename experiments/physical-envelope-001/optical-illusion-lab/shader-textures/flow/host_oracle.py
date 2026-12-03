#!/usr/bin/env python3
"""Independent integer reference, checker, and optional native-size PNGs."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys

WIDTH, HEIGHT = 320, 240
SILK, BRAID = 0, 1
QUARTER_SINE = (
0, 3, 6, 9, 12, 16, 19, 22, 25, 28, 31, 34, 37,
40, 43, 46, 49, 51, 54, 57, 60, 63, 65, 68, 71, 73,
76, 78, 81, 83, 85, 88, 90, 92, 94, 96, 98, 100, 102,
104, 106, 107, 109, 111, 112, 113, 115, 116, 117, 118, 120, 121,
122, 122, 123, 124, 125, 125, 126, 126, 126, 127, 127, 127, 127
)
PALETTE = (
8856, 8795, 10749, 10590, 14686, 18781, 22843, 24856,
24821, 24819, 24785, 24752, 28848, 32977, 39154, 43251,
49428, 55604, 59731, 61777, 61775, 59724, 55593, 49414,
43236, 39171, 35139, 33154, 33250, 35395, 39651, 43971,
50340, 56772, 61093, 63365, 57221, 51013, 42692, 34340,
28003, 21699, 15427, 13314, 11266, 9283, 7364, 7526,
9768, 9931, 12111, 12177, 12180, 12117, 9942, 9782,
7541, 7315, 7089, 4912, 4848, 6865, 6835, 6837
)


class Controls:
    def __init__(self, strength=220, hue=0, speed=1):
        self.strength, self.hue, self.speed = strength, hue, speed


def c_div(value, divisor):
    return value // divisor if value >= 0 else -((-value) // divisor)


def sin8(phase):
    phase &= 255
    quadrant, offset = phase >> 6, phase & 63
    if quadrant == 0:
        return QUARTER_SINE[offset]
    if quadrant == 1:
        return QUARTER_SINE[64 - offset]
    if quadrant == 2:
        return -QUARTER_SINE[offset]
    return -QUARTER_SINE[64 - offset]


def shade565(index, gain):
    color = PALETTE[index & 63]
    r = (((color >> 11) & 31) * gain + 127) // 255
    g = (((color >> 5) & 63) * gain + 127) // 255
    b = ((color & 31) * gain + 127) // 255
    return (r << 11) | (g << 5) | b


def silk_pixel(controls, t, x, y):
    xx, yy = (x * 2) & 255, (y * 2) & 255
    bend_x = sin8(yy * 3 + t)
    bend_y = sin8(xx * 3 - t * 2)
    fold_x = sin8(xx + yy * 2 + t * 2 + 41)
    fold_y = sin8(yy - xx * 2 - t + 109)
    u = (xx + (bend_x >> 3) + (fold_y >> 4)) & 255
    v = (yy + (bend_y >> 3) + (fold_x >> 4)) & 255
    a = sin8(u + v * 2 + t)
    b = sin8(v * 3 - u + 71 + (t >> 1))
    c = sin8(u * 2 + v * 3 - t * 2)
    warp = sin8(u - v + t * 5)
    field = c_div(a * 2 + b + c, 4)
    hue = (((field + 128) >> 2) + ((warp + 128) >> 4) + controls.hue) & 255
    energy = 92 + ((field + 127) * 150) // 254
    gain = (energy * controls.strength + 127) // 255
    return shade565(hue, gain)


def braid_pixel(controls, t, x, y):
    xx, yy = (x * 2) & 255, (y * 2) & 255
    warp_a = sin8(yy * 3 - t)
    warp_b = sin8(xx * 3 + t * 2 + 37)
    pa = (xx * 3 + yy * 2 + t + (warp_a >> 3)) & 255
    pb = (xx * 2 - yy * 3 - (t >> 1) + (warp_b >> 3)) & 255
    a = sin8(pa)
    b = sin8(pb)
    c = sin8(xx + yy + t * 2 + 83)
    d = sin8(xx * 3 + yy * 2 - t + 151)
    crossing = 255 - abs(a - b)
    return_band = 255 - abs(b - c)
    energy = (crossing * 2 + return_band) // 3
    hue = (((a + 128) >> 2) + ((c + 128) >> 4) + ((d + 128) >> 5) + controls.hue) & 255
    gain = ((54 + (energy * 194) // 255) * controls.strength + 127) // 255
    return shade565(hue, gain)


def render_rect(effect, controls, frame, x0, y0, width, height):
    if effect not in (SILK, BRAID):
        raise ValueError("Unknown shader flow effect")
    if (width <= 0 or height <= 0 or x0 < 0 or y0 < 0 or x0 >= WIDTH or y0 >= HEIGHT
            or width > WIDTH - x0 or height > HEIGHT - y0):
        return []
    speed = min(controls.speed, 8)
    t = (frame * speed) & 255
    pixel = silk_pixel if effect == SILK else braid_pixel
    return [pixel(controls, t, x, y)
            for y in range(y0, y0 + height)
            for x in range(x0, x0 + width)]


def render_frame(effect, controls, frame):
    return render_rect(effect, controls, frame, 0, 0, WIDTH, HEIGHT)


def frame_bytes(pixels):
    return struct.pack('<' + 'H' * len(pixels), *pixels)


def check():
    summary = {}
    try:
        render_rect(255, Controls(), 0, 0, 0, 1, 1)
    except ValueError:
        pass
    else:
        raise AssertionError('unknown effect ID was not rejected')
    for effect, name in ((SILK, 'silk_flow'), (BRAID, 'braided_currents')):
        controls = Controls(220, 7, 1)
        frame = render_frame(effect, controls, 37)
        assert len(frame) == WIDTH * HEIGHT
        assert frame == render_frame(effect, controls, 37)
        assert frame == render_frame(effect, controls, 293)
        assert frame != render_frame(effect, Controls(220, 7, 0), 0)
        assert frame != render_frame(effect, Controls(220, 23, 1), 37)
        assert set(render_frame(effect, Controls(0, 7, 1), 37)) == {0}
        assert render_frame(effect, Controls(220, 7, 99), 37) == render_frame(
            effect, Controls(220, 7, 8), 37)
        pieces = []
        y = 0
        for rows in (13, 1, 47, 2, 63, 19, 71, 24):
            rows = min(rows, HEIGHT - y)
            if rows:
                pieces.extend(render_rect(effect, controls, 37, 0, y, WIDTH, rows))
                y += rows
            if y == HEIGHT:
                break
        if y < HEIGHT:
            pieces.extend(render_rect(effect, controls, 37, 0, y, WIDTH, HEIGHT-y))
        assert pieces == frame
        roi = render_rect(effect, controls, 37, 43, 29, 61, 37)
        expected = [frame[yy * WIDTH + xx] for yy in range(29, 66) for xx in range(43, 104)]
        assert roi == expected
        colors = len(set(frame))
        assert colors > 200, (name, colors)
        summary[name] = {'pixels': len(frame), 'unique_rgb565': colors,
                         'sha256_le': hashlib.sha256(frame_bytes(frame)).hexdigest(),
                         'frame_change_pixels': sum(a != b for a,b in zip(frame, render_frame(effect, controls, 38))),
                         'hue_change_pixels': sum(a != b for a,b in zip(frame, render_frame(effect, Controls(220,23,1),37)))}
    assert summary['silk_flow']['sha256_le'] != summary['braided_currents']['sha256_le']
    print(json.dumps({'status':'PASS','checks':['invalid-effect-rejection','determinism','frame-wrap','frame-motion',
        'hue-control','strength-zero-black','speed-clamp','full-vs-rect','native-ROI',
        'color-richness','effect-distinction'],'effects':summary}, indent=2))


def previews(folder):
    from PIL import Image
    folder = Path(folder)
    folder.mkdir(parents=True, exist_ok=True)
    outputs = []
    for effect, name in ((SILK, 'silk_flow'), (BRAID, 'braided_currents')):
        for frame, hue in ((0, 0), (91, 19)):
            pixels = render_frame(effect, Controls(236, hue, 1), frame)
            rgb = bytearray()
            for c in pixels:
                r5, g6, b5 = (c >> 11) & 31, (c >> 5) & 63, c & 31
                rgb.extend((r5 * 255 // 31, g6 * 255 // 63, b5 * 255 // 31))
            path = folder / f'{name}_frame{frame:03d}_hue{hue:02d}.png'
            Image.frombytes('RGB', (WIDTH, HEIGHT), bytes(rgb)).save(path)
            outputs.append({'file':path.name,'size':[WIDTH,HEIGHT],
                            'sha256':hashlib.sha256(path.read_bytes()).hexdigest()})
    (folder / 'previews.json').write_text(json.dumps(outputs,indent=2)+'\n')
    print(json.dumps(outputs, indent=2))


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--check', action='store_true')
    parser.add_argument('--previews', type=Path)
    args = parser.parse_args()
    if args.check or not args.previews:
        check()
    if args.previews:
        previews(args.previews)

