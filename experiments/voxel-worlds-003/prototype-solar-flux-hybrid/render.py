#!/usr/bin/env python3
"""Native 320x240 hybrid: cropped convex sun with voxel relief and flux."""

from __future__ import annotations

import argparse
import math
from pathlib import Path
from PIL import Image, ImageDraw

W, H = 320, 240


def hash2(x: int, y: int, seed: int = 0x50A1) -> int:
    v = (x * 0x45D9F3B) ^ (y * 0x119DE1F3) ^ seed
    v &= 0xFFFFFFFF
    v ^= v >> 16
    v = (v * 0x7FEB352D) & 0xFFFFFFFF
    v ^= v >> 15
    v = (v * 0x846CA68B) & 0xFFFFFFFF
    return (v ^ (v >> 16)) & 255


def make_palette() -> list[int]:
    colors: list[tuple[int, int, int]] = [(0, 0, 0)] * 256
    for i in range(1, 12):
        t = i / 11
        colors[i] = (round(1 + 4 * t), round(2 + 8 * t), round(7 + 20 * t))
    ramps = [
        ((53, 8, 7), (143, 31, 6), 24),
        ((170, 48, 5), (255, 145, 15), 32),
        ((215, 103, 12), (255, 210, 44), 32),
        ((244, 170, 29), (255, 246, 132), 32),
        ((46, 7, 9), (112, 24, 12), 16),
        ((255, 87, 15), (255, 234, 132), 32),
    ]
    start = 16
    for low, high, count in ramps:
        for i in range(count):
            t = i / max(1, count - 1)
            rgb = tuple(round(low[c] + (high[c] - low[c]) * t) for c in range(3))
            # Match the CYD RGB565 palette precision in the host preview.
            colors[start + i] = tuple(((v >> (3 if c != 1 else 2)) << (3 if c != 1 else 2))
                                      for c, v in enumerate(rgb))
        start += count
    for i in range(16):
        t = i / 15
        colors[208 + i] = (round(92 + 155 * t), round(6 + 34 * t), round(4 + 4 * t))
        colors[224 + i] = (255, round(39 + 150 * t), round(7 + 24 * t))
    for i in range(16):
        t = i / 15
        colors[240 + i] = (255, round(166 + 82 * t), round(31 + 164 * t))
    flat: list[int] = []
    for rgb in colors:
        flat.extend(rgb)
    return flat


PALETTE = make_palette()


def globe_frame(frame: int, frames: int) -> tuple[Image.Image, tuple[float, float, float, float, float]]:
    phase = 2.0 * math.pi * frame / frames
    # Increase close-range limb parallax so the camera feels like it is
    # sweeping around the star instead of only bobbing over one fixed vista.
    cx = 160.0 + 23.0 * math.sin(phase)
    cy = 264.0 + 25.0 * math.sin(phase + 1.05)
    radius = 190.0 + 8.0 * math.sin(phase * 2.0 + 0.6)
    roll = 0.20 * math.sin(phase + 0.45)
    cr, sr = math.cos(roll), math.sin(roll)
    # Draw far-side voxel prominences and flux before the photosphere. The
    # cropped convex globe hides their lower portions.
    back = Image.new("P", (W, H), 0)
    back.putpalette(PALETTE)
    draw_blocks(back, cx, cy, radius, phase, near=False)
    geometry = (cx, cy, radius, roll, phase)
    draw_filaments(back, geometry, near=False)
    back_bytes = back.tobytes()
    # Keep the space beyond the limb pure black so the flux reads first.
    pixels = bytearray(W * H)
    for i, color in enumerate(back_bytes):
        if color:
            pixels[i] = color

    for y in range(H):
        dy0 = y - cy
        row = y * W
        for x in range(W):
            dx0 = x - cx
            # Camera roll rotates the surface grid and its blocky relief.
            dx = dx0 * cr + dy0 * sr
            dy = -dx0 * sr + dy0 * cr
            u, v = dx / radius, dy / radius
            gx = int((u + 1.0) * 18.0 + phase * 3.0)
            gy = int((v + 1.0) * 16.0)
            cell = hash2(gx, gy, 0x51A5)
            # Cell-edge ridges make the projected photosphere visibly voxelized.
            edge = min(gx % 3, 2 - (gx % 3), gy % 3, 2 - (gy % 3))
            relief = 3 if (cell & 7) == 0 else 1 if edge == 0 else 0
            effective = radius + relief
            rr = u * u + v * v
            if dx * dx + dy * dy > effective * effective:
                continue

            limb = math.sqrt(max(0.0, 1.0 - rr))
            brightness = 0.42 + 0.58 * limb
            mottling = (cell & 15) - 7
            index = 38 + int(brightness * 49) + mottling // 5
            if cell > 247:
                index = 119 + ((cell >> 3) & 15)
            if cell < 7:
                index = 136 + (cell & 7)
            # A few dark, latched active regions rotate across the cropped disk.
            for spot, (sx, sy) in enumerate(((-0.33, -0.12), (0.19, 0.17), (0.49, -0.18))):
                spot_x = sx * math.cos(phase + spot * 0.45) - sy * math.sin(phase + spot * 0.45)
                spot_y = sx * math.sin(phase + spot * 0.45) + sy * math.cos(phase + spot * 0.45)
                ax, ay = (u - spot_x) * (1.25 if spot == 1 else 1.0), (v - spot_y) * 1.35
                if ax * ax + ay * ay < (0.010 if spot == 1 else 0.006):
                    index = 136 + ((cell >> 5) & 7)
                    break
            pixels[row + x] = max(16, min(159, index))

    # Composite globe over the far-side blocks.
    for i, color in enumerate(pixels):
        if color == 0 and back_bytes[i]:
            pixels[i] = back_bytes[i]
    image = Image.frombytes("P", (W, H), bytes(pixels))
    image.putpalette(PALETTE)
    return image, (cx, cy, radius, roll, phase)


def draw_blocks(image: Image.Image, cx: float, cy: float, radius: float,
                phase: float, near: bool) -> None:
    draw = ImageDraw.Draw(image)
    # Discrete stepped tongues and hot columns at changing solar longitudes.
    # They deliberately straddle the cropped limb to test voxels on both sides.
    for n in range(5):
        longitude = phase * (0.38 if near else -0.31) + n * 1.18 + (0.22 if near else -0.19)
        normalized_x = math.sin(longitude) * (0.73 if near else 0.91)
        base_x = cx + normalized_x * radius
        base_y = cy - math.sqrt(max(0.0, radius * radius - (base_x - cx) ** 2)) + 3
        width = 8 + hash2(n, 3, int(phase * 50) & 255) % 13
        height = 12 + hash2(n, 7, 0x70B1) % 28
        if not near:
            color = 210 + hash2(n, 11) % 20
        else:
            color = 152 + hash2(n, 19, int(phase * 36) & 255) % 24
        left = int(base_x - width / 2)
        top = int(base_y - height)
        if near:
            for tier in range(3):
                tier_w = max(2, width - tier * 2)
                tier_h = max(3, height // 3)
                draw.rectangle((int(base_x - tier_w / 2), top + tier * tier_h,
                                int(base_x + tier_w / 2), top + (tier + 1) * tier_h),
                               fill=min(255, color + tier * 2))
        else:
            draw.rectangle((left, top, left + width, int(base_y)), fill=color)


def filament_points(cx: float, cy: float, radius: float, phase: float,
                    index: int) -> list[tuple[int, int]]:
    offset = phase * 0.68 + index * 2.05
    ax = math.sin(offset) * 0.68
    bx = math.sin(offset + 0.42) * 0.77
    y1 = cy - math.sqrt(max(0.0, radius * radius * (1.0 - ax * ax))) + 2
    y2 = cy - math.sqrt(max(0.0, radius * radius * (1.0 - bx * bx))) + 2
    x1, x2 = cx + ax * radius, cx + bx * radius
    lift = 24 + hash2(index, 9) % 20
    bend = -1 if index & 1 else 1
    points = []
    for step in range(25):
        t = step / 24.0
        x = x1 + (x2 - x1) * t + bend * 5.5 * math.sin(math.pi * t) * math.sin(offset)
        y = y1 + (y2 - y1) * t - lift * math.sin(math.pi * t) + 2.0 * math.sin(3 * math.pi * t + offset)
        points.append((round(x), round(y)))
    return points


def draw_filaments(image: Image.Image, geom, near: bool) -> None:
    cx, cy, radius, _roll, phase = geom
    draw = ImageDraw.Draw(image)
    for i in range(3):
        is_near = (i % 2) == 0
        if is_near != near:
            continue
        points = filament_points(cx, cy, radius, phase, i)
        # Deliberately short, irregular, and surface-anchored to avoid rail-like arches.
        halo, strand, core = (212 + i % 3, 228 + i % 3, 242 + i % 3)
        draw.line(points, fill=halo, width=5)
        draw.line(points, fill=strand, width=2)
        draw.line(points[1:-1], fill=core, width=1)


def render(frame: int, frames: int) -> Image.Image:
    phase = 2 * math.pi * frame / frames
    background, geom = globe_frame(frame, frames)
    # Near-side flux stays over the photosphere and links to active regions.
    draw_filaments(background, geom, near=True)
    draw_blocks(background, geom[0], geom[1], geom[2], phase, near=True)
    return quantize565(background)


def quantize565(image: Image.Image) -> Image.Image:
    palette = image.getpalette()
    pixels = image.tobytes()
    remapped = bytearray(len(pixels))
    for i, index in enumerate(pixels):
        r, g, b = palette[index * 3:index * 3 + 3]
        r5, g6, b5 = r >> 3, g >> 2, b >> 3
        remapped[i] = index
        palette[index * 3:index * 3 + 3] = bytes(((r5 << 3) | (r5 >> 2),
                                                   (g6 << 2) | (g6 >> 4),
                                                   (b5 << 3) | (b5 >> 2)))
    output = Image.frombytes("P", (W, H), bytes(remapped))
    output.putpalette(palette)
    return output.convert("RGB")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--frames", type=int, default=24)
    parser.add_argument("--frame-ms", type=int, default=70)
    parser.add_argument("--preview-frame", type=int, default=0)
    parser.add_argument("--outdir", type=Path, default=Path(__file__).resolve().parent)
    args = parser.parse_args()
    if not 2 <= args.frames <= 120:
        parser.error("--frames must be between 2 and 120")
    args.outdir.mkdir(parents=True, exist_ok=True)
    frames = [render(i, args.frames) for i in range(args.frames)]
    frames[min(args.preview_frame, args.frames - 1)].save(args.outdir / "preview.png")
    frames[0].save(args.outdir / "motion.gif", save_all=True,
                   append_images=frames[1:], duration=args.frame_ms,
                   loop=0, disposal=2, optimize=True)
    print(f"Rendered {args.frames} native {W}x{H} frames into {args.outdir}")


if __name__ == "__main__":
    main()
