#!/usr/bin/env python3
"""Render Echo Caldera, a native 320x240 low-camera voxel world."""

from __future__ import annotations

import argparse
import math
from pathlib import Path

from PIL import Image

WIDTH, HEIGHT = 320, 240
MAP = 128
FOCAL = 226.0
HORIZON = 75
EYE = 34
MAX_DEPTH = 118

AIR, WATER, BASALT, SILT, MASONRY, OCHRE, VENT = range(7)
FOG_RGB = (25, 44, 63)
MATERIAL_RGB = {
    WATER: (22, 158, 175),
    BASALT: (57, 75, 97),
    SILT: (105, 120, 123),
    MASONRY: (128, 91, 66),
    OCHRE: (220, 145, 76),
    VENT: (255, 145, 64),
}


def hash8(x: int, y: int, seed: int = 0xEC401) -> int:
    value = (x * 0x45D9F3B) ^ (y * 0x119DE1F3) ^ seed
    value &= 0xFFFFFFFF
    value ^= value >> 16
    value = (value * 0x7FEB352D) & 0xFFFFFFFF
    value ^= value >> 15
    value = (value * 0x846CA68B) & 0xFFFFFFFF
    value ^= value >> 16
    return value & 255


def smooth_noise(x: int, y: int, scale: int, seed: int) -> int:
    gx, gy = x // scale, y // scale
    fx = (x % scale) * 256 // scale
    fy = (y % scale) * 256 // scale
    fx = fx * fx * (768 - 2 * fx) // 65536
    fy = fy * fy * (768 - 2 * fy) // 65536
    period = MAP // scale

    def corner(cx: int, cy: int) -> int:
        return hash8(cx % period, cy % period, seed)

    top = (corner(gx, gy) * (256 - fx) + corner(gx + 1, gy) * fx) >> 8
    bottom = (corner(gx, gy + 1) * (256 - fx) + corner(gx + 1, gy + 1) * fx) >> 8
    return (top * (256 - fy) + bottom * fy) >> 8


def put(heights: list[int], materials: list[int], x: int, y: int,
        height: int, material: int) -> None:
    """Place a voxel-height cell, keeping the taller of existing structures."""
    if not (0 <= x < MAP and 0 <= y < MAP):
        return
    index = y * MAP + x
    if height >= heights[index]:
        heights[index], materials[index] = height, material


def rect(heights: list[int], materials: list[int], x0: int, y0: int,
         x1: int, y1: int, height: int, material: int) -> None:
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            put(heights, materials, x, y, height, material)


def build_world() -> tuple[list[int], list[int], list[int]]:
    """Create a 128x128 flooded caldera, causeway and ruined sanctuary."""
    heights = [0] * (MAP * MAP)
    materials = [AIR] * (MAP * MAP)
    shades = [4] * (MAP * MAP)
    cx, cy = 64.0, 62.0

    for y in range(MAP):
        for x in range(MAP):
            dx, dy = x - cx, y - cy
            radius = math.hypot(dx, dy)
            broad = smooth_noise(x, y, 16, 0x51A7)
            detail = smooth_noise(x, y, 5, 0xA66E)
            grain = hash8(x, y, 0xBA5A)
            # A stepped, broken inner shore rises to a high volcanic rim.
            if radius < 34:
                height, material = 30 + (broad // 110), WATER
            elif radius < 40:
                height, material = 34 + broad // 36, SILT
            elif radius < 46:
                step = int((radius - 40) // 2)
                height, material = 43 + step * 7 + broad // 46, BASALT
            elif radius < 60:
                stratum = int((radius - 46) // 3)
                ridge = (broad - 128) // 5 + (detail - 128) // 18
                height = 83 + stratum * 4 + ridge
                height = (height // 4) * 4
                band = (int(radius * 1.7) + detail // 24) % 12
                material = OCHRE if band < 2 else (SILT if band in (6, 7) else BASALT)
            else:
                height = 111 + broad // 7 + detail // 28
                height = (height // 8) * 8
                material = BASALT

            # The southern rim opens into a narrow drowned pass; its shoulders
            # remain high enough to make the approach feel enclosed.
            if dy > 0 and abs(dx) < 21 and radius > 34:
                if abs(dx) < 14:
                    height, material = 31 + broad // 220, WATER
                else:
                    height = 45 + broad // 12 + detail // 32
                    height = (height // 3) * 3
                    material = SILT if abs(dx) > 10 else BASALT

            # Water stays as a continuous surface across the basin. The
            # brighter bed is only visible on the shallow, irregular margins.
            if radius < 34:
                material = WATER
                height = 30 + broad // 110
            if 34 <= radius < 40 and (grain > 229 or detail > 231):
                height, material = 34 + broad // 48, SILT

            index = y * MAP + x
            heights[index], materials[index] = max(1, min(230, height)), material

    # A raised processional path runs from the southern gap to the temple.
    rect(heights, materials, 61, 65, 67, 125, 36, BASALT)
    # Broken waterline curbs and mooring piers rhythmically frame the walk.
    for y in (105, 96, 87, 78, 70):
        for x in (56, 57, 72, 73):
            put(heights, materials, x, y, 48 + (hash8(x, y) % 9), BASALT)
        rect(heights, materials, 56, y, 57, y + 1, 45, MASONRY)
        rect(heights, materials, 72, y, 73, y + 1, 45, MASONRY)

    # The monastery's outer threshold: heavy posts and a single deep lintel.
    rect(heights, materials, 56, 69, 59, 72, 95, BASALT)
    rect(heights, materials, 69, 69, 72, 72, 95, BASALT)
    # Courtyard and open colonnade. The central sightline stays open so the
    # low camera can see the sanctuary and far caldera through the pylons.
    rect(heights, materials, 52, 50, 76, 67, 42, MASONRY)
    rect(heights, materials, 52, 50, 57, 55, 70, BASALT)
    rect(heights, materials, 71, 50, 76, 55, 70, BASALT)
    for x in (58, 61, 68, 71):
        rect(heights, materials, x, 49, x + 1, 53, 83, OCHRE)
    # Layered roof stones taper toward a narrow central vent shrine.
    rect(heights, materials, 59, 46, 68, 48, 79, BASALT)
    rect(heights, materials, 61, 44, 66, 46, 91, MASONRY)
    rect(heights, materials, 62, 42, 65, 44, 101, OCHRE)
    rect(heights, materials, 63, 40, 64, 42, 111, VENT)
    # Side bell towers and shattered capstones break the symmetry.
    for x, lean in ((50, -1), (76, 1)):
        rect(heights, materials, x, 47, x + 2, 53, 91, BASALT)
        rect(heights, materials, x - lean, 45, x + 3 - lean, 47, 100, OCHRE)
        put(heights, materials, x + (1 if x < 64 else 0), 44, 109, VENT)

    # Fumarole stacks at the inner ring create small, warm points in the basin.
    for vx, vy, base in ((43, 68, 66), (84, 67, 73), (47, 46, 81), (80, 84, 61)):
        rect(heights, materials, vx - 1, vy - 1, vx + 1, vy + 1, base, BASALT)
        put(heights, materials, vx, vy, base + 14, VENT)
        put(heights, materials, vx, vy - 1, base + 9, OCHRE)

    # Compress the build's authoring elevations around water level. This keeps
    # the camera low and the ruin legible from the approach rather than letting
    # tall host geometry fill the native view at close range.
    for index, height in enumerate(heights):
        heights[index] = max(1, min(230, 30 + round((height - 30) * 0.30)))

    # Precompute coarse directional relief once for a compact indexed renderer.
    for y in range(MAP):
        for x in range(MAP):
            index = y * MAP + x
            h = heights[index]
            hx = heights[y * MAP + ((x + 1) & 127)]
            hy = heights[((y + 1) & 127) * MAP + x]
            relief = (h - hx) // 15 - (h - hy) // 21
            shades[index] = max(0, min(7, 4 + relief))
    return heights, materials, shades


def palette() -> list[int]:
    colours: list[tuple[int, int, int]] = []
    sky_top, sky_mid, sky_horizon = (3, 10, 28), (11, 37, 62), (197, 103, 61)
    for i in range(64):
        t = i / 63.0
        if t < 0.66:
            q, a, b = t / 0.66, sky_top, sky_mid
        else:
            q, a, b = (t - 0.66) / 0.34, sky_mid, sky_horizon
        colours.append(tuple(round(a[c] + (b[c] - a[c]) * q) for c in range(3)))
    for material in range(WATER, VENT + 1):
        base = MATERIAL_RGB[material]
        for shade in range(8):
            factor = 0.32 + shade * 0.105
            lit = tuple(max(0, min(255, round(v * factor))) for v in base)
            for fog in (0.0, 0.17, 0.36, 0.58):
                colours.append(tuple(round(lit[c] * (1.0 - fog) + FOG_RGB[c] * fog)
                                     for c in range(3)))
    flat: list[int] = []
    for colour in colours:
        flat.extend(colour)
    return flat


def render_frame(world: tuple[list[int], list[int], list[int]], frame: int) -> Image.Image:
    heights, materials, shades = world
    pixels = bytearray(WIDTH * HEIGHT)

    # Soot-dark sky warms at the caldera rim; the glow is part of the sky field.
    for py in range(HEIGHT):
        sky = max(0, min(63, int(py * 63 / (HORIZON + 13))))
        row = py * WIDTH
        if HORIZON - 23 <= py <= HORIZON + 8:
            warmth = max(0, 9 - abs(py - HORIZON) // 4)
            for sx in range(WIDTH):
                lateral = max(0, 8 - abs(sx - WIDTH // 2) // 24)
                pixels[row + sx] = min(63, sky + warmth + lateral)
        else:
            pixels[row:row + WIDTH] = bytes((sky,)) * WIDTH

    # A very slow drift through the south breach; motion never crosses into a wall.
    camera_y = 126.0 - frame * 0.95
    camera_x = 69.0 + math.sin(frame * 0.115) * 0.30
    yaw = -0.095 + math.cos(frame * 0.115) * 0.006
    wave_lut = [round(3.5 * math.sin(i * 2.0 * math.pi / 1024.0)) for i in range(1024)]
    ring_lut = [round(2.0 * math.sin(i * 2.0 * math.pi / 512.0)) for i in range(512)]

    for sx in range(WIDTH):
        ray_x = (sx - WIDTH / 2.0) / FOCAL + yaw
        sample_x = camera_x + ray_x * 1.1
        sample_y = camera_y - 1.1
        ceiling = HEIGHT
        for depth in range(2, MAX_DEPTH + 1):
            wx, wy = int(sample_x) & 127, int(sample_y) & 127
            index = wy * MAP + wx
            material = materials[index]
            sample_x += ray_x
            sample_y -= 1.0
            if material == AIR:
                continue
            height = heights[index]
            top = HORIZON + int((EYE - height) * FOCAL / depth)
            top = max(0, top)
            if top >= ceiling:
                continue
            shade = shades[index]
            fog = min(3, max(0, (depth - 25) // 33))

            if material == WATER:
                # Layered, low-amplitude world-space reflections animate as
                # slow teal folds rather than high-contrast glitter.
                phase = (wx * 23 + wy * 11 + frame * 7) & 1023
                ring_a = int(math.hypot(wx - 43, wy - 68) * 5 + frame * 2) & 511
                ring_b = int(math.hypot(wx - 84, wy - 67) * 4 - frame * 1.5) & 511
                shade = max(0, min(7, shade + (wave_lut[phase] + ring_lut[ring_a] + ring_lut[ring_b]) // 2))
                if (hash8(wx, wy, 0x7EA1) & 127) == 3:
                    shade = min(7, shade + 2)
            elif material == OCHRE or material == VENT:
                shimmer = (hash8(wx, wy, 0xC0DE) + frame * 3) & 31
                shade = max(0, min(7, shade + (2 if shimmer > 24 else 0)))
            elif material == BASALT:
                seam = (height + wx * 2 + wy * 3) & 31
                if seam < 2:
                    shade = max(0, shade - 1)

            colour = 64 + (material - 1) * 32 + shade * 4 + fog
            for py in range(ceiling - 1, top - 1, -1):
                # Sparse, anchored mineral seams provide just enough warm
                # detail to make the ruin legible without screen-space noise.
                out = colour
                if py == top and material not in (WATER, VENT):
                    out = min(255, out + 1)
                pixels[py * WIDTH + sx] = out
            ceiling = top

    image = Image.frombytes("P", (WIDTH, HEIGHT), bytes(pixels))
    image.putpalette(palette())
    return image


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--outdir", type=Path, default=Path(__file__).resolve().parent)
    parser.add_argument("--frames", type=int, default=36, choices=range(1, 121))
    parser.add_argument("--frame-ms", type=int, default=90)
    args = parser.parse_args()
    args.outdir.mkdir(parents=True, exist_ok=True)
    world = build_world()
    frames = [render_frame(world, frame) for frame in range(args.frames)]
    preview = frames[0]
    preview.save(args.outdir / "preview.png", optimize=True)
    frames[0].save(args.outdir / "motion.gif", save_all=True,
                   append_images=frames[1:], duration=args.frame_ms,
                   loop=0, optimize=True, disposal=2)
    print(f"Rendered native {WIDTH}x{HEIGHT}: {args.frames} frames; wrote {args.outdir}")


if __name__ == "__main__":
    main()
