#!/usr/bin/env python3
"""Native-resolution low-altitude rough-ocean flyover study."""

from __future__ import annotations

import argparse
import math
from pathlib import Path

from PIL import Image, ImageDraw


WIDTH, HEIGHT = 320, 240
TABLE_BITS = 10
TABLE_SIZE = 1 << TABLE_BITS
TAU = math.tau
SINE = tuple(math.sin(TAU * i / TABLE_SIZE) for i in range(TABLE_SIZE))


def sin_lut(radians: float) -> float:
    return SINE[int(radians * (TABLE_SIZE / TAU)) & (TABLE_SIZE - 1)]


def lerp(a: tuple[int, int, int], b: tuple[int, int, int], t: float) -> tuple[int, int, int]:
    t = min(1.0, max(0.0, t))
    return tuple(round(a[i] + (b[i] - a[i]) * t) for i in range(3))


def build_palette() -> list[int]:
    """Compact 8-bit palette with separate sky, water, foam and sun bands."""
    palette: list[tuple[int, int, int]] = []
    sky = ((4, 11, 26), (17, 34, 59), (54, 73, 91), (147, 125, 101), (241, 190, 122))
    for i in range(32):
        t = i / 31 * (len(sky) - 1)
        k = min(len(sky) - 2, int(t))
        palette.append(lerp(sky[k], sky[k + 1], t - k))

    # Deep troughs to blue-green, broken into several perceptually smooth ramps.
    water = ((3, 12, 31), (5, 27, 57), (8, 48, 77), (10, 77, 99), (18, 112, 124), (48, 145, 143))
    for i in range(112):
        t = i / 111 * (len(water) - 1)
        k = min(len(water) - 2, int(t))
        palette.append(lerp(water[k], water[k + 1], t - k))

    # White sea-glass and foam; warm glints stay rare and distinct.
    foam = ((59, 164, 167), (111, 205, 198), (181, 232, 218), (241, 245, 222))
    for i in range(48):
        t = i / 47 * (len(foam) - 1)
        k = min(len(foam) - 2, int(t))
        palette.append(lerp(foam[k], foam[k + 1], t - k))
    sun = ((75, 93, 103), (125, 121, 116), (194, 154, 115), (249, 203, 143))
    for i in range(32):
        t = i / 31 * (len(sun) - 1)
        k = min(len(sun) - 2, int(t))
        palette.append(lerp(sun[k], sun[k + 1], t - k))

    while len(palette) < 256:
        palette.append((7, 17, 31))
    return [channel for rgb in palette for channel in rgb]


PALETTE = build_palette()


def sky_frame(frame: int, horizon: int) -> Image.Image:
    image = Image.new("P", (WIDTH, HEIGHT), 0)
    image.putpalette(PALETTE)
    draw = ImageDraw.Draw(image)

    # Storm blue overhead opens to a narrow, warm band at the distant horizon.
    for y in range(max(1, horizon + 2)):
        if y < 31:
            index = round(y / 31 * 12)
        elif y < horizon - 8:
            index = 12 + round((y - 31) / max(1, horizon - 39) * 7)
        else:
            index = 19 + round((y - (horizon - 8)) / 10 * 12)
        draw.line((0, y, WIDTH - 1, y), fill=max(0, min(31, index)))

    # Stretched, broken cloud shelves carry gentle parallax without a HUD.
    drift = round(frame * 0.40)
    for band, (cy, base_w, color) in enumerate(((27, 72, 16), (39, 93, 18), (51, 74, 21))):
        for n in range(6):
            cx = ((n * 61 + band * 33 + drift * (1 if band != 1 else -1)) % (WIDTH + base_w)) - base_w // 2
            wobble = round(3 * sin_lut(frame * 0.035 + n * 1.7 + band))
            width = base_w + (n % 3) * 17
            y = cy + wobble + (n % 2) * 3
            draw.ellipse((cx, y - 4, cx + width, y + 6), fill=color)
            draw.rectangle((cx + 8, y, cx + width - 6, y + 5), fill=color)

    # A small low sun and its warm center line anchor the reflection.
    sun_x = 211 + round(2 * sin_lut(frame * 0.021))
    sun_y = horizon - 17
    draw.ellipse((sun_x - 5, sun_y - 5, sun_x + 5, sun_y + 5), fill=29)
    draw.line((sun_x - 8, sun_y + 7, sun_x + 8, sun_y + 7), fill=27)
    return image


def wave_sample(wx: float, wy: float, phase: float) -> tuple[float, float, float, float, float]:
    """Five crossing, traveling swells; LUT sampling maps directly to ESP32 tables."""
    a = 0.028 * wx + 0.017 * wy + phase * 0.34
    b = -0.035 * wx + 0.068 * wy - phase * 0.61
    c = 0.630 * wx + 0.480 * wy + phase * 0.94
    d = 0.010 * wx - 0.014 * wy + phase * 0.19
    e = 0.780 * wx - 0.920 * wy + phase * 1.37
    sa, sb, sc, sd, se = sin_lut(a), sin_lut(b), sin_lut(c), sin_lut(d), sin_lut(e)
    # Keep the long swell below eye level; the finer crossings roughen the faces
    # without turning them into a single wall that blocks the horizon.
    height = 1.45 * sa + 1.24 * sb + 0.48 * sc + 1.32 * sd + 0.62 * se
    return height, sa, sb, sc, se


def surface_colour(
    column: int,
    distance: float,
    wx: float,
    wy: float,
    height: float,
    sa: float,
    sb: float,
    sc: float,
    se: float,
    slope: float,
) -> tuple[int, int | None]:
    # The low crests are sea-glass; deep troughs retain dark blue-green separation.
    gx, gy = math.floor(wx * 0.9), math.floor(wy * 0.8)
    speck = ((gx * 73856093) ^ (gy * 19349663) ^ (gx * gy * 83492791)) & 31
    base = (39 + round((height + 4.8) * 7.4) + round(7.2 * sb) +
            round(8.0 * sc) + round(9.0 * se) + (speck % 7) - 3 +
            min(8, int(abs(slope) * 2.1)))
    base = max(32, min(143, base))

    # Broken foam is returned separately so the renderer can confine it to a
    # thin crest cap instead of painting a full near-camera face as foam.
    foam_index = None
    if height > 1.38 and abs(slope) > 0.21 and (speck < 14 or (sc > 0.78 and (speck & 3) == 0)):
        foam_index = 144 + min(46, round((height - 1.42) * 17 + abs(slope) * 8))
        foam_index = max(144, min(191, foam_index))

    # Sparse sunset glints live close to the sun's reflected bearing.
    bearing = abs(column - 211)
    reflection_width = 8 + int(max(0.0, 95.0 - distance) * 0.12)
    glint = (sa + sb * 0.45 + sc * 0.25 + se * 0.18) > 1.08
    if foam_index is None and bearing < max(4, reflection_width // 2) and height > 0.15 and glint and speck < 5:
        return (192 + min(31, round((height + 1.0) * 4 + (reflection_width - bearing) * 0.3)), None)

    # Far water loses saturation into the warm storm haze.
    if distance > 122:
        fog = min(1.0, (distance - 122) / 100)
        base = round(base * (1.0 - fog * 0.42) + (105 + 0.42 * base) * fog * 0.42)
    return max(32, min(143, base)), foam_index


def render(frame: int) -> Image.Image:
    # Camera glides just above the sea, shifting laterally and yawing gently.
    phase = frame * 0.055
    camera_x = frame * 0.10 + 0.8 * sin_lut(frame * 0.040)
    camera_y = frame * 0.48
    camera_z = 4.8 + 0.10 * sin_lut(frame * 0.09)
    yaw = 0.045 * sin_lut(frame * 0.041) + 0.016 * sin_lut(frame * 0.083)
    yaw_s, yaw_c = sin_lut(yaw), sin_lut(yaw + math.pi / 2)
    horizon = 66 + round(1.4 * sin_lut(frame * 0.031))
    focal = 130.0

    image = sky_frame(frame, horizon)
    pixels = bytearray(image.tobytes())
    centre = (WIDTH - 1) * 0.5
    for column in range(WIDTH):
        screen_ray = (column - centre) / focal
        ray_x = screen_ray * yaw_c + yaw_s
        ray_y = yaw_c - screen_ray * yaw_s
        limit = HEIGHT - 1
        previous_height = 0.0
        distance = 3.2
        while distance <= 226.0 and limit > horizon - 2:
            wx = camera_x + ray_x * distance
            wy = camera_y + ray_y * distance
            height, sa, sb, sc, se = wave_sample(wx, wy, phase)
            projected_y = horizon + (camera_z - height) * focal / distance
            top = max(0, int(projected_y))
            if top < limit:
                slope = height - previous_height
                colour, foam_colour = surface_colour(column, distance, wx, wy, height, sa, sb, sc, se, slope)
                count = limit - top + 1
                start = top * WIDTH + column
                if foam_colour is None:
                    pixels[start : (limit + 1) * WIDTH + column : WIDTH] = bytes((colour,)) * count
                else:
                    # Keep each breaking cap to only a few native rows. Near
                    # crests remain legible without becoming broad flat plates.
                    cap_rows = min(5, max(1, round(18.0 / max(3.2, distance))))
                    foam_rows = min(count, cap_rows)
                    cap_end = (top + foam_rows - 1) * WIDTH + column
                    pixels[start : cap_end + 1 : WIDTH] = bytes((foam_colour,)) * foam_rows
                    body_rows = count - foam_rows
                    if body_rows:
                        body_start = (top + foam_rows) * WIDTH + column
                        pixels[body_start : (limit + 1) * WIDTH + column : WIDTH] = bytes((colour,)) * body_rows
                limit = top
            previous_height = height
            distance += 0.28 + distance * 0.014

    image = Image.frombytes("P", (WIDTH, HEIGHT), bytes(pixels))
    image.putpalette(PALETTE)
    return image


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--frames", type=int, default=36)
    parser.add_argument("--frame-ms", type=int, default=88)
    parser.add_argument("--preview-frame", type=int, default=29)
    parser.add_argument("--outdir", type=Path, default=Path(__file__).resolve().parent)
    args = parser.parse_args()
    if args.frames < 2:
        parser.error("--frames must be at least 2")
    args.outdir.mkdir(parents=True, exist_ok=True)
    frames = [render(i) for i in range(args.frames)]
    frames[min(args.preview_frame, args.frames - 1)].save(args.outdir / "preview.png")
    frames[0].save(
        args.outdir / "motion.gif",
        save_all=True,
        append_images=frames[1:],
        duration=args.frame_ms,
        loop=0,
        disposal=2,
        optimize=True,
    )
    print(f"Rendered {args.frames} frames at {WIDTH}x{HEIGHT} to {args.outdir}")


if __name__ == "__main__":
    main()
