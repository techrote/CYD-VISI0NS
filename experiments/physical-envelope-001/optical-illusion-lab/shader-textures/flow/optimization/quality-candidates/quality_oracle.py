#!/usr/bin/env python3
"""Visual/output reference for the optional approximate silk presets."""

from __future__ import annotations
import argparse
import hashlib
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
FLOW = HERE.parents[1]
sys.path.insert(0, str(FLOW))
import host_oracle as base  # noqa: E402


def pixel(preset: int, controls: base.Controls, frame: int, x: int, y: int) -> int:
    t = (frame * min(controls.speed, 8)) & 255
    xx, yy = (x * 2) & 255, (y * 2) & 255
    bend_x = base.sin8(yy * 3 + t)
    bend_y = base.sin8(xx * 3 - t * 2)
    u = (xx + (bend_x >> 3)) & 255
    v = (yy + (bend_y >> 3)) & 255
    a = base.sin8(u + v * 2 + t)
    b = base.sin8(v * 3 - u + 71 + (t >> 1))
    if preset == 0:  # Silk Woven: retain the domain folds, two carriers.
        fold_x = base.sin8(xx + yy * 2 + t * 2 + 41)
        fold_y = base.sin8(yy - xx * 2 - t + 109)
        u = (xx + (bend_x >> 3) + (fold_y >> 4)) & 255
        v = (yy + (bend_y >> 3) + (fold_x >> 4)) & 255
        a = base.sin8(u + v * 2 + t)
        b = base.sin8(v * 3 - u + 71 + (t >> 1))
        field = base.c_div(a * 2 + b, 3)
        hue = (((field + 128) >> 2) + ((a + 128) >> 4) +
               ((b + 128) >> 5) + controls.hue)
    elif preset == 1:  # Silk Soft: retain three carriers and a fine hue cue.
        c = base.sin8(u * 2 + v * 3 - t * 2)
        field = base.c_div(a * 2 + b + c, 4)
        hue = ((field + 128) >> 2) + ((c + 128) >> 4) + controls.hue
    elif preset == 2:  # Silk Fast: two crossing carriers, reduced fine texture.
        field = base.c_div(a + b, 2)
        hue = ((field + 128) >> 2) + ((a + 128) >> 4) + controls.hue
    elif preset in (3, 4):
        warp_a = base.sin8(yy * 3 - t)
        warp_b = base.sin8(xx * 3 + t * 2 + 37)
        pa = (xx * 3 + yy * 2 + t + (warp_a >> 3)) & 255
        pb = (xx * 2 - yy * 3 - (t >> 1) + (warp_b >> 3)) & 255
        a, b = base.sin8(pa), base.sin8(pb)
        if preset == 3:  # Braided Soft: remove its fourth hue carrier.
            c = base.sin8(xx + yy + t * 2 + 83)
            crossing = 255 - abs(a - b)
            return_band = 255 - abs(b - c)
            energy = (crossing * 2 + return_band) // 3
            hue = ((a + 128) >> 2) + ((c + 128) >> 4) + controls.hue
        else:  # Braided Fast: retain both crossed current carriers.
            energy = 255 - abs(a - b)
            hue = ((a + 128) >> 2) + ((b + 128) >> 4) + controls.hue
        gain = ((54 + (energy * 194) // 255) * controls.strength + 127) // 255
        return base.shade565(hue, gain)
    else:
        raise ValueError('unknown preset')
    energy = 92 + ((field + 127) * 150) // 254
    gain = (energy * controls.strength + 127) // 255
    return base.shade565(hue, gain)


def render_frame(preset: int, controls: base.Controls, frame: int) -> list[int]:
    return [pixel(preset, controls, frame, x, y)
            for y in range(base.HEIGHT) for x in range(base.WIDTH)]


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    if args.check:
        ctrls = base.Controls(220, 7, 1)
        for preset in (0, 1, 2, 3, 4):
            p0 = render_frame(preset, ctrls, 0)
            p1 = render_frame(preset, ctrls, 1)
            pwrap = render_frame(preset, ctrls, 256)
            if p0 == p1 or p0 != pwrap:
                raise AssertionError(f'phase/motion check failed for preset={preset}')
            previous = p0
            for frame, current in ((1, p1),
                                   (2, render_frame(preset, ctrls, 2)),
                                   (3, render_frame(preset, ctrls, 3))):
                changed = sum(a != b for a, b in zip(previous, current))
                if changed == 0:
                    raise AssertionError(f'static temporal step preset={preset} frame={frame}')
                print(f'STEP preset={preset} frame={frame-1}->{frame} '
                      f'changed_pixels={changed}/{base.WIDTH*base.HEIGHT}')
                previous = current
            for frame, strength, hue, speed in ((37, 220, 7, 1), (91, 236, 19, 2),
                                                 (257, 128, 45, 8)):
                data = base.frame_bytes(render_frame(
                    preset, base.Controls(strength, hue, speed), frame))
                print(f'PASS preset={preset} frame={frame} strength={strength} '
                      f'hue={hue} speed={speed} sha256={hashlib.sha256(data).hexdigest()}')
        return 0
    parser.error('use --check')
    return 2


if __name__ == '__main__':
    raise SystemExit(main())
