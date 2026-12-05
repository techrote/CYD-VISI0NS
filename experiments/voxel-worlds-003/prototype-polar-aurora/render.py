#!/usr/bin/env python3
"""Render a folded voxel-aurora curtain above a polar ridge at native 320x240."""

from __future__ import annotations

import argparse
import math
from pathlib import Path

from PIL import Image

WIDTH, HEIGHT = 320, 240
TILE = 2
CURTAIN_LAYERS = 3

# A compact 4-bit display palette: deep sky, green/cyan aurora, violet edges,
# and two near-black ridgelines. RGB values are quantized to RGB565 channels.
BASE_COLORS = (
    (0, 0, 0), (2, 4, 13), (5, 10, 24), (10, 20, 39),
    (3, 31, 29), (5, 68, 53), (17, 130, 91), (69, 205, 144),
    (176, 255, 207), (9, 75, 88), (34, 171, 191), (151, 244, 238),
    (55, 47, 98), (159, 91, 169), (17, 22, 39), (5, 8, 17),
)


def quantize_rgb565(rgb: tuple[int, int, int]) -> tuple[int, int, int]:
    r, g, b = rgb
    rq, gq, bq = r >> 3, g >> 2, b >> 3
    return ((rq << 3) | (rq >> 2),
            (gq << 2) | (gq >> 4),
            (bq << 3) | (bq >> 2))


PALETTE = tuple(quantize_rgb565(color) for color in BASE_COLORS)


def build_blend_lut() -> bytes:
    """4 alpha levels x 16x16 indexed source/destination palette pairs."""
    result = bytearray(16 * 16 * 4)
    for dst, dst_rgb in enumerate(PALETTE):
        for src, src_rgb in enumerate(PALETTE):
            for alpha in range(4):
                # alpha 0..3 means 1/4, 1/2, 3/4, or full source coverage.
                weight = alpha + 1
                mixed = tuple((d * (4 - weight) + s * weight + 2) >> 2
                              for d, s in zip(dst_rgb, src_rgb))
                best_index = 0
                best_distance = 1 << 60
                for candidate, color in enumerate(PALETTE):
                    distance = (2 * (mixed[0] - color[0]) ** 2
                                + 3 * (mixed[1] - color[1]) ** 2
                                + (mixed[2] - color[2]) ** 2)
                    if distance < best_distance:
                        best_index, best_distance = candidate, distance
                result[((dst * 16 + src) * 4) + alpha] = best_index
    return bytes(result)


BLEND_LUT = build_blend_lut()
LAYER_SPEED = (0.22, 0.43, 0.71)
LAYER_CENTER = (73.0, 90.0, 105.0)


def sky_background() -> bytearray:
    pixels = bytearray(WIDTH * HEIGHT)
    for y in range(HEIGHT):
        if y < 54:
            code = 1
        elif y < 116:
            code = 2
        else:
            code = 3
        row = y * WIDTH
        pixels[row:row + WIDTH] = bytes((code,)) * WIDTH
    return pixels


def source_color(layer: int, v: float, pleat: float, strength: float) -> int:
    """Return one of the 16 palette codes for the current luminous cell."""
    if layer == 0:
        ramp = (4, 4, 5, 6, 7, 8)
    elif layer == 1:
        ramp = (4, 5, 6, 7, 9, 10, 11)
    else:
        ramp = (4, 5, 9, 10, 11, 12, 13)
    if layer == 2 and (v < 0.11 or v > 0.91) and pleat > 0.65:
        return 12 if strength < 0.73 else 13
    amount = min(1.0, max(0.0, 0.15 + 0.57 * pleat + 0.28 * v))
    return ramp[min(len(ramp) - 1, int(amount * len(ramp)))]


def composite_tile(pixels: bytearray, x: int, y: int,
                   src: int, alpha: int) -> None:
    table_base = src * 4 + alpha
    # The aurora grid and the destination's initial sky are aligned on 2x2
    # boundaries. Each four-pixel tile therefore has one destination index;
    # perform its palette blend once, then fan that result out to four pixels.
    top_left = y * WIDTH + x
    dst = pixels[top_left]
    blended = BLEND_LUT[(dst * 16 * 4) + table_base]
    pixels[top_left] = blended
    pixels[top_left + 1] = blended
    pixels[top_left + WIDTH] = blended
    pixels[top_left + WIDTH + 1] = blended


def draw_aurora(pixels: bytearray, frame: int, frames: int) -> int:
    """Composite three folded curtains; return number of active voxel cells."""
    phase = 2.0 * math.pi * frame / frames
    active_cells = 0
    for layer in range(CURTAIN_LAYERS):
        layer_phase = phase * LAYER_SPEED[layer] + layer * 1.71
        for x in range(0, WIDTH, TILE):
            u = (x / WIDTH) * (2.0 * math.pi)
            shifted_u = u + layer_phase * (1.0 + layer * 0.37)
            fold_a = math.sin(shifted_u * 2.0 + 0.31 * math.sin(shifted_u * 5.0))
            fold_b = math.sin(shifted_u * 4.7 - layer_phase * 0.41 + 1.8)
            fold_c = math.sin(shifted_u * 9.0 + layer_phase * 0.23 + layer)
            top = (LAYER_CENTER[layer] - 27.0
                   + 17.0 * fold_a + 7.0 * fold_b)
            height = (43.0 + 17.0 * (0.5 + 0.5 * fold_b)
                      + 8.0 * fold_c)
            bottom = min(157.0, top + height)
            y_start = max(26, int(math.floor(top / TILE)) * TILE)
            y_end = min(156, int(math.ceil(bottom / TILE)) * TILE)
            if y_end <= y_start:
                continue

            lateral = (0.5 + 0.5 * math.sin(
                shifted_u * 14.0 + layer_phase * 0.7 + layer * 1.3))
            for y in range(y_start, y_end, TILE):
                v = (y + TILE * 0.5 - top) / max(1.0, height)
                if not 0.0 < v < 1.0:
                    continue
                envelope = math.sin(math.pi * v) ** 0.68
                # Long vertical folds are the main aurora structure; only a
                # small height-dependent shear bends each beam into the wind.
                pleat_phase = (shifted_u * (8.0 + layer * 1.7)
                               + 0.55 * math.sin(shifted_u * 2.8 + layer_phase)
                               + v * (1.15 + layer * 0.32))
                pleat = 0.5 + 0.5 * math.cos(pleat_phase + lateral * 0.8)
                vertical_tear = 0.57 + 0.43 * lateral
                strength = envelope * (0.29 + 0.71 * pleat) * vertical_tear
                if strength < 0.08:
                    continue
                if strength < 0.25:
                    alpha = 0
                elif strength < 0.44:
                    alpha = 1
                elif strength < 0.66:
                    alpha = 2
                else:
                    alpha = 3
                src = source_color(layer, v, pleat, strength)
                composite_tile(pixels, x, y, src, alpha)
                active_cells += 1
    return active_cells


def ridge_sample(x: int, frame: int, frames: int,
                 layer: int) -> tuple[int, int]:
    """World-anchored, looping ridge top and a sparse material variation."""
    phase = 2.0 * math.pi * frame / frames
    parallax = (0.7, 1.8)[layer]
    world = (x / WIDTH) * 2.0 * math.pi + phase * parallax
    if layer == 0:
        top = (151 + 8.0 * math.sin(world * 1.4)
               + 5.0 * math.sin(world * 3.3 + 0.8)
               + 2.0 * math.sin(world * 8.1 - 0.2))
        material = 14
    else:
        top = (188 + 14.0 * math.sin(world * 1.1 + 0.7)
               + 8.0 * math.sin(world * 2.6 - 0.4)
               + 3.0 * math.sin(world * 7.4 + 1.6))
        material = 15
    # Quantize the skyline to short vertical terraces. The 2-pixel columns
    # then expose a deliberate 2x4 native-pixel voxel step at the horizon.
    return int(round(top / 4.0) * 4), material


def draw_ridges(pixels: bytearray, frame: int, frames: int) -> int:
    """Draw two independent parallax ridges using vertical 2-pixel columns."""
    writes = 0
    for x in range(0, WIDTH, TILE):
        for layer, bottom in ((0, 219), (1, HEIGHT)):
            top, material = ridge_sample(x, frame, frames, layer)
            for y in range(max(0, top), bottom, TILE):
                code = material
                for dy in range(min(TILE, bottom - y)):
                    row = (y + dy) * WIDTH
                    for dx in range(TILE):
                        pixels[row + x + dx] = code
                        writes += 1
    return writes


def image_from_indexed(pixels: bytearray) -> Image.Image:
    image = Image.frombytes("P", (WIDTH, HEIGHT), bytes(pixels))
    flat = []
    for r, g, b in PALETTE:
        flat.extend((r, g, b))
    flat.extend([0] * (768 - len(flat)))
    image.putpalette(flat)
    return image.convert("RGB")


def render(frame: int, frames: int) -> tuple[Image.Image, int, int]:
    pixels = sky_background()
    active_cells = draw_aurora(pixels, frame, frames)
    ridge_writes = draw_ridges(pixels, frame, frames)
    return image_from_indexed(pixels), active_cells, ridge_writes


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--frames", type=int, default=96)
    parser.add_argument("--frame-ms", type=int, default=60)
    parser.add_argument("--outdir", type=Path, default=Path(__file__).resolve().parent)
    args = parser.parse_args()
    if not 1 <= args.frames <= 240:
        parser.error("--frames must be between 1 and 240")
    args.outdir.mkdir(parents=True, exist_ok=True)

    rendered: list[Image.Image] = []
    cell_total = ridge_total = 0
    for frame in range(args.frames):
        image, active_cells, ridge_writes = render(frame, args.frames)
        rendered.append(image)
        cell_total += active_cells
        ridge_total += ridge_writes

    rendered[0].save(args.outdir / "preview.png")
    rendered[0].save(args.outdir / "motion.gif", save_all=True,
                      append_images=rendered[1:], duration=args.frame_ms,
                      loop=0, disposal=2, optimize=False)

    sample_indices = [round(i * args.frames / 6) % args.frames for i in range(6)]
    sheet = Image.new("RGB", (WIDTH * 3, HEIGHT * 2), (0, 0, 0))
    for i, sample in enumerate(sample_indices):
        sheet.paste(rendered[sample], ((i % 3) * WIDTH, (i // 3) * HEIGHT))
    sheet.save(args.outdir / "contact-sheet.png")

    print(f"Rendered {args.frames} native {WIDTH}x{HEIGHT} frames at {args.frame_ms} ms")
    print(f"Mean active aurora voxels/frame: {cell_total / args.frames:.0f}")
    print(f"Mean ridge pixel writes/frame: {ridge_total / args.frames:.0f}")
    print(f"Blend LUT lookups across run: old={cell_total * 4:,} new={cell_total:,}")


if __name__ == "__main__":
    main()
