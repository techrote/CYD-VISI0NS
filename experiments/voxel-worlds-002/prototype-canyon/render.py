#!/usr/bin/env python3
"""Render the Tidelock Chasm 2.5D voxel prototype at native 320x240."""

from __future__ import annotations

import argparse
import hashlib
import math
import re
from pathlib import Path

from PIL import Image

WIDTH, HEIGHT = 320, 240
MAP = 128
FOCAL = 220.0
HORIZON = 67
EYE = 62
MAX_DEPTH = 124


def embedded_sine_table() -> list[int]:
    """Read the exact shared Q15 table used by the embedded population scenes."""
    repository = Path(__file__).resolve().parents[3]
    source = (repository / "src/population/sine.cpp").read_text(encoding="utf-8")
    match = re.search(r"const int16_t kSine\[256\]\s*=\s*\{([^}]*)\}", source, re.S)
    if not match:
        raise RuntimeError("Could not find the 256-entry embedded population sine table")
    values = [int(value) for value in re.findall(r"-?\d+", match.group(1))]
    if len(values) != 256:
        raise RuntimeError(f"Expected 256 embedded sine values, found {len(values)}")
    return values


def trunc_div(numerator: int, denominator: int) -> int:
    """Match C++ signed integer division, which truncates toward zero."""
    return numerator // denominator if numerator >= 0 else -((-numerator) // denominator)


def embedded_sine(table: list[int], phase: int) -> int:
    phase &= 0xFFFFFFFF
    index = (phase >> 8) & 255
    fraction = phase & 255
    a, b = table[index], table[(index + 1) & 255]
    return a + trunc_div((b - a) * fraction, 256)


def embedded_centerline_q8(table: list[int], preset: int, y_q8: int) -> int:
    """Integer mirror of `centerlineQ8` for deterministic host regression checks."""
    phase = (y_q8 * 2) & 0xFFFFFFFF
    center = 64 * 256
    if preset == 0:
        center += trunc_div(embedded_sine(table, phase) * (4 * 256), 32768)
        center += trunc_div(embedded_sine(table, phase * 2 + 12300) * (2 * 256), 32768)
    elif preset == 1:
        center += trunc_div(embedded_sine(table, phase * 2 + 7200) * (3 * 256), 32768)
        center += trunc_div(embedded_sine(table, phase * 3 + 18100) * 256, 32768)
    else:
        center += trunc_div(embedded_sine(table, phase) * (6 * 256), 32768)
        center += trunc_div(embedded_sine(table, phase * 2 + 9100) * (2 * 256), 32768)
    return center


def check_embedded_centerline() -> None:
    """Check all map rows vary and retain a fixed digest for each preset."""
    table = embedded_sine_table()
    expected_hashes = (
        "679720acde31d2db02410cbeeaf5ffd1dab7b72d8b5c4e957695c9483ca75920",
        "9bec9938b01bf052e5745dad40ea01e0f630b2ea769a50f15efe08a5cd05bd6f",
        "355d4e862fa87f65a9d402197c8e5450151eae81ae7ce1ee6be40bd7f55c3f94",
    )
    for preset, expected_hash in enumerate(expected_hashes):
        rows = [embedded_centerline_q8(table, preset, row * 256) for row in range(MAP)]
        unique_rows = len(set(rows))
        if unique_rows < 16 or min(rows) == max(rows):
            raise AssertionError(f"Preset {preset} centerline unexpectedly aliases: {unique_rows} values")
        encoded = b"".join(value.to_bytes(2, "little") for value in rows)
        digest = hashlib.sha256(encoded).hexdigest()
        if digest != expected_hash:
            raise AssertionError(f"Preset {preset} centerline hash changed: {digest}")
        print(f"preset={preset} rows={len(rows)} unique={unique_rows} "
              f"minQ8={min(rows)} maxQ8={max(rows)} sha256={digest}")

# Material ids are compact and map directly to the six palette families below.
AIR, WATER, MUD, SAND, STRATA, BASALT, CRYSTAL = range(7)
FOG_RGB = (76, 72, 112)
BASE_RGB = (
    (0, 0, 0),
    (18, 103, 125),
    (53, 48, 47),
    (157, 83, 44),
    (191, 100, 54),
    (53, 48, 68),
    (67, 192, 202),
)


def hash8(x: int, y: int, seed: int = 0x71DE) -> int:
    value = (x * 0x45D9F3B) ^ (y * 0x119DE1F3) ^ seed
    value &= 0xFFFFFFFF
    value ^= value >> 16
    value = (value * 0x7FEB352D) & 0xFFFFFFFF
    value ^= value >> 15
    value = (value * 0x846CA68B) & 0xFFFFFFFF
    value ^= value >> 16
    return value & 255


def smooth_noise(x: int, y: int, scale: int, seed: int = 0) -> int:
    gx, gy = x // scale, y // scale
    fx = (x % scale) * 256 // scale
    fy = (y % scale) * 256 // scale
    # Cubic smoothstep, integer form.
    fx = fx * fx * (768 - 2 * fx) // 65536
    fy = fy * fy * (768 - 2 * fy) // 65536
    period = MAP // scale

    def corner(cx: int, cy: int) -> int:
        return hash8(cx % period, cy % period, seed)

    top = (corner(gx, gy) * (256 - fx) + corner(gx + 1, gy) * fx) >> 8
    bottom = (corner(gx, gy + 1) * (256 - fx) + corner(gx + 1, gy + 1) * fx) >> 8
    return (top * (256 - fy) + bottom * fy) >> 8


def river_center(y: int) -> float:
    phase = (y % MAP) * (2.0 * math.pi / MAP)
    return 64.0 + 4.2 * math.sin(phase) + 1.4 * math.sin(phase * 2.0 + 0.6)


def build_world() -> tuple[list[int], list[int], list[int]]:
    heights = [0] * (MAP * MAP)
    materials = [AIR] * (MAP * MAP)
    shade_map = [4] * (MAP * MAP)

    for y in range(MAP):
        center = river_center(y)
        for x in range(MAP):
            # A seam-safe lateral distance to the slowly winding river.
            delta = abs(x - center)
            delta = min(delta, MAP - delta)
            coarse = smooth_noise(x, y, 32, 0xC401)
            medium = smooth_noise(x, y, 16, 0xA884)
            fine = smooth_noise(x, y, 4, 0xFE12)
            texture = hash8(x, y, 0x4B0A)
            idx = y * MAP + x

            if delta <= 3.0:
                material, height = WATER, 45 + medium // 56
            elif delta <= 6.0:
                material, height = MUD, 48 + medium // 20
            elif delta <= 20.0:
                material = SAND if delta < 17.0 else MUD
                height = 54 + medium // 18 + fine // 42
            elif delta <= 48.0:
                terrace = min(6, int((delta - 20.0) // 4.5))
                material = STRATA if terrace < 4 else BASALT
                height = 65 + terrace * 18 + coarse // 22 + medium // 38
                height = (height // 4) * 4
            else:
                material = BASALT
                height = 174 + coarse // 8 + medium // 25 + fine // 44
                height = (height // 10) * 10

            # Broken buttresses give the canyon a less regular silhouette.
            buttress = smooth_noise(x + 17, y - 23, 16, 0xE331)
            if 34.0 < delta < 54.0 and buttress > 204 and (y % 23) < 18:
                height += 24 + buttress // 12
                material = BASALT

            # Crystalline needles ride the high shoulders. Their bases stay
            # narrow so their silhouettes read above the canyon lip.
            shard_rows = (30, 54, 87, 112)
            if any(abs((y - row + MAP // 2) % MAP - MAP // 2) <= 2 for row in shard_rows):
                side = -1 if texture & 1 else 1
                shard_x = int(center + side * (21 + (texture >> 4) % 3))
                shard_delta = abs(x - shard_x)
                if shard_delta == 0:
                    height = max(height, 81)
                    material = CRYSTAL
                elif shard_delta == 1:
                    height = max(height, 72)
                    material = CRYSTAL

            heights[idx] = min(238, height)
            materials[idx] = material

    # Directional relief is precomputed once, not per projected pixel.
    for y in range(MAP):
        for x in range(MAP):
            idx = y * MAP + x
            h = heights[idx]
            hx = heights[y * MAP + ((x + 1) & 127)]
            hy = heights[((y + 1) & 127) * MAP + x]
            light = 4 + max(-3, min(3, (h - hx) // 18 - (h - hy) // 24))
            shade_map[idx] = max(0, min(7, light))
    return heights, materials, shade_map


def palette_rgb() -> list[tuple[int, int, int]]:
    palette: list[tuple[int, int, int]] = []
    sky_top, sky_mid, sky_horizon = (8, 14, 36), (40, 51, 102), (222, 112, 78)
    for i in range(64):
        t = i / 63.0
        if t < 0.55:
            u = t / 0.55
            a, b = sky_top, sky_mid
        else:
            u = (t - 0.55) / 0.45
            a, b = sky_mid, sky_horizon
        palette.append(tuple(round(a[c] + (b[c] - a[c]) * u) for c in range(3)))

    for material in range(6):
        base = BASE_RGB[material + 1]
        for shade in range(8):
            factor = 0.40 + shade * 0.105
            lit = tuple(max(0, min(255, round(channel * factor))) for channel in base)
            for fog in range(4):
                blend = (0.0, 0.14, 0.33, 0.56)[fog]
                palette.append(tuple(round(lit[c] * (1.0 - blend) + FOG_RGB[c] * blend) for c in range(3)))
    return palette


def color_index(material: int, shade: int, fog: int, elevation: int,
                x: int, y: int, z: int, frame: int, ripple_lut: list[int]) -> int:
    palette_material = material
    if material == WATER:
        ripple = ripple_lut[((x * 19 + y * 13 + frame * 9) & 1023)]
        shade = max(1, min(7, shade + ripple // 2))
    elif material == STRATA or material == BASALT:
        band = (elevation + x * 2 + y * 3) & 31
        if material == STRATA and band < 3:
            palette_material = MUD
        elif material == STRATA and 14 <= band < 18:
            palette_material = SAND
        elif material == BASALT and band < 2:
            palette_material = STRATA
        if band < 2:
            shade = max(0, shade - 2)
        elif band == 16:
            shade = min(7, shade + 1)
        shade = max(0, min(7, shade + (hash8(x // 2, y // 2, 0x9921) % 3) - 1))
    elif material == CRYSTAL:
        glint = ripple_lut[(x * 23 + y * 7 + frame * 17) & 1023] > 5
        shade = min(7, shade + (2 if glint else 0))
    return 64 + (palette_material - 1) * 32 + shade * 4 + fog


def render_frame(world: tuple[list[int], list[int], list[int]], frame: int) -> Image.Image:
    heights, materials, shade_map = world
    pixels = bytearray(WIDTH * HEIGHT)

    # Twilight sky is kept as palette entries 0..63. A faint central glow at
    # the low horizon provides depth without adding a HUD or graphic overlay.
    for py in range(HEIGHT):
        shade = max(0, min(63, int(py * 63 / 116)))
        row_start = py * WIDTH
        if HORIZON - 30 <= py <= HORIZON + 16:
            glow_y = max(0, 8 - abs(py - HORIZON) // 5)
            row = bytes(min(63, shade + glow_y + max(0, 8 - abs(sx - WIDTH // 2) // 18))
                        for sx in range(WIDTH))
        else:
            row = bytes([shade]) * WIDTH
        pixels[row_start:row_start + WIDTH] = row

    camera_y = 11.0 + frame * 0.82
    camera_x = river_center(int(camera_y))
    derivative = (river_center(int(camera_y) + 1) - river_center(int(camera_y) - 1)) * 0.5
    camera_yaw = max(-0.28, min(0.28, derivative))
    ripple_lut = [round(7 * math.sin(i * 2.0 * math.pi / 1024.0)) for i in range(1024)]

    # Column casting: one ray per output x, front-to-back height samples,
    # then fill only the newly exposed vertical span.
    for sx in range(WIDTH):
        ray_x = (sx - WIDTH / 2.0) / FOCAL + camera_yaw
        sample_x = camera_x + ray_x * 1.5
        sample_y = camera_y + 1.5
        ceiling = HEIGHT
        for z in range(2, MAX_DEPTH + 1):
            wx = int(sample_x) & 127
            wy = int(sample_y) & 127
            idx = wy * MAP + wx
            material = materials[idx]
            sample_x += ray_x
            sample_y += 1.0
            if material == AIR:
                continue

            h = heights[idx]
            top = HORIZON + int((EYE - h) * FOCAL / z)
            if top < 0:
                top = 0
            if top >= ceiling:
                continue
            fog = min(3, max(0, (z - 24) // 40))
            shade = shade_map[idx]

            # Horizontal ridge glints and water ripples remain spatially fixed
            # in the terrain; the water term alone changes with time.
            for py in range(ceiling - 1, top - 1, -1):
                elevation = EYE - int((py - HORIZON) * z / FOCAL)
                colour = color_index(material, shade, fog, elevation,
                                     wx, wy, z, frame, ripple_lut)
                if py == top and material != WATER:
                    colour = min(255, colour + 1)
                pixels[py * WIDTH + sx] = colour
            ceiling = top

    image = Image.frombytes("P", (WIDTH, HEIGHT), bytes(pixels))
    flat_palette = []
    for red, green, blue in palette_rgb():
        flat_palette.extend((red, green, blue))
    image.putpalette(flat_palette)
    return image


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--outdir", type=Path, default=Path(__file__).resolve().parent)
    parser.add_argument("--frames", type=int, default=36, choices=range(1, 121))
    parser.add_argument("--frame-ms", type=int, default=85)
    parser.add_argument("--check-embedded-centerline", action="store_true",
                        help="check the firmware's integer canyon route against fixed hashes")
    args = parser.parse_args()
    if args.check_embedded_centerline:
        check_embedded_centerline()
        return
    args.outdir.mkdir(parents=True, exist_ok=True)

    world = build_world()
    frames = [render_frame(world, i) for i in range(args.frames)]
    preview_index = min(args.frames - 1, 18)
    frames[preview_index].save(args.outdir / "preview.png", optimize=True)
    frames[0].save(args.outdir / "motion.gif", save_all=True, append_images=frames[1:],
                   duration=args.frame_ms, loop=0, optimize=True, disposal=2)
    print(f"Wrote native {WIDTH}x{HEIGHT} preview and {args.frames}-frame animation to {args.outdir}")


if __name__ == "__main__":
    main()
