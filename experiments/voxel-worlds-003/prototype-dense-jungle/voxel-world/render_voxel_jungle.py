#!/usr/bin/env python3
"""Native 320x240 column-projected jungle made from packed voxel columns."""

from __future__ import annotations

import argparse
import csv
import json
import math
import sys
from pathlib import Path

from PIL import Image

BASE_DIR = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BASE_DIR))
import render as jungle  # noqa: E402  Shared camera, terrain and palette.

OUT_DIR = Path(__file__).parent
MAP_SIDE = 128
MAP_CELLS = MAP_SIDE * MAP_SIDE
MATERIAL_COUNT = 16
GROUND_SCALE = 64.0
GROUND_BIAS = 64.0
VOXEL_BAND_HEIGHT = 1.5
MAX_DEPTH = 96
GROUND_COLORS = (8, 9, 10, 11, 12, 13, 14, 15)


def put_material(nibbles: bytearray, cell: int, material: int) -> None:
    slot = cell >> 1
    if cell & 1:
        nibbles[slot] = (nibbles[slot] & 0x0F) | ((material & 0x0F) << 4)
    else:
        nibbles[slot] = (nibbles[slot] & 0xF0) | (material & 0x0F)


def get_material(nibbles: bytearray, cell: int) -> int:
    value = nibbles[cell >> 1]
    return (value >> 4) & 0x0F if cell & 1 else value & 0x0F


class VoxelWorld:
    """Fixed 128x128 terrain/material maps plus 8 vertical vegetation bits."""

    def __init__(self) -> None:
        self.height = bytearray(MAP_CELLS)
        self.material = bytearray(MAP_CELLS // 2)
        self.vegetation = bytearray(MAP_CELLS)
        self.tree_centers = 0
        self._build_ground()
        self._build_vegetation()
        self.occupied_cells = sum(value != 0 for value in self.vegetation)
        self.occupied_voxels = sum(value.bit_count() for value in self.vegetation)
        self.trunk_cells = sum(value & 0x0F != 0 for value in self.vegetation)
        self.canopy_cells = sum(value & 0xF0 != 0 for value in self.vegetation)

    @staticmethod
    def cell(x: int, z: int) -> int:
        return ((z & 127) << 7) | (x & 127)

    def ground_y(self, cell: int) -> float:
        return (self.height[cell] - GROUND_BIAS) / GROUND_SCALE

    def _build_ground(self) -> None:
        for z in range(MAP_SIDE):
            wz = float(z)
            for x in range(MAP_SIDE):
                wx = x - MAP_SIDE * 0.5
                terrain = jungle.terrain_height(wx, wz)
                encoded = int(round(terrain * GROUND_SCALE + GROUND_BIAS))
                self.height[self.cell(x, z)] = max(0, min(255, encoded))

                lateral = abs(wx - jungle.path_center(wz))
                damp = jungle.value_noise(wx, wz, 1.5, 801)
                leaf = jungle.value_noise(wx, wz, 5.0, 809)
                patch = jungle.value_noise(wx, wz, 2.4, 811)
                if lateral < 1.6:
                    material = 2 if damp > 0.70 else 3
                elif lateral < 3.4:
                    material = 3 if patch > 0.52 else 4
                elif leaf > 0.67:
                    material = 5 if patch > 0.6 else 6
                elif leaf < 0.34:
                    material = 1 if damp > 0.58 else 3
                else:
                    material = 4 if patch > 0.55 else 5
                put_material(self.material, self.cell(x, z), material)

    def _build_vegetation(self) -> None:
        # Each map cell has one byte of occupancy: low four bits are 1.5 m
        # trunk/branch layers; high four bits are 1.5 m leaf/canopy layers.
        for row in range(0, MAP_SIDE, 6):
            z = row + (jungle.hash01(row, 0, 821) - 0.5) * 3.0
            centerline = 64.0 + jungle.path_center(z)
            for col in range(0, MAP_SIDE, 5):
                if jungle.hash01(row, col, 823) < 0.18:
                    continue
                x = col + (jungle.hash01(row, col, 827) - 0.5) * 3.1
                lateral = ((x - centerline + 64.0) % 128.0) - 64.0
                if abs(lateral) < 2.8:
                    continue
                self.tree_centers += 1
                ix, iz = int(round(x)) & 127, int(round(z)) & 127
                cell = self.cell(ix, iz)
                seed = row * 131 + col * 37
                trunk_levels = 2 + int(jungle.hash01(row, col, 829) * 3.0)
                trunk_mask = (1 << trunk_levels) - 1
                self.vegetation[cell] |= trunk_mask
                # A small four-cell root flare gives foreground trunks width.
                for dx, dz in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    root_cell = self.cell(ix + dx, iz + dz)
                    self.vegetation[root_cell] |= 0x03

                radius_x = 2.0 + jungle.hash01(row, col, 839) * 1.9
                radius_z = 1.8 + jungle.hash01(row, col, 853) * 1.9
                center_y = 7.3 + jungle.hash01(row, col, 857) * 2.4
                radius_y = 2.3 + jungle.hash01(row, col, 859) * 1.2
                max_dx, max_dz = math.ceil(radius_x), math.ceil(radius_z)
                for dz in range(-max_dz, max_dz + 1):
                    for dx in range(-max_dx, max_dx + 1):
                        nx, nz = ix + dx, iz + dz
                        ground = self.ground_y(self.cell(nx, nz))
                        radial = (dx / radius_x) ** 2 + (dz / radius_z) ** 2
                        if radial > 1.0:
                            continue
                        target = self.cell(nx, nz)
                        for band in range(4, 8):
                            band_y = ground + (band + 0.5) * VOXEL_BAND_HEIGHT
                            vertical = ((band_y - (self.ground_y(cell) + center_y)) / radius_y) ** 2
                            rough_edge = (jungle.hash01(nx, nz + band * 131, seed + 863) - 0.5) * 0.42
                            inner_gap = jungle.hash01(nx + seed, nz - band * 17, 877)
                            if radial + vertical + rough_edge <= 1.0 and not (radial < 0.72 and inner_gap < 0.23):
                                self.vegetation[target] |= 1 << band


def palette_ground(material: int, depth: int) -> int:
    shade = GROUND_COLORS[material & 7]
    if depth > 54:
        return 5
    if depth > 36:
        return 6 if shade < 13 else 7
    return shade


def palette_voxel(band: int, cell: int, depth: int) -> int:
    if band < 4:
        trunk = 16 + ((cell + band * 3) & 3)
        if depth > 38:
            return 17
        return trunk
    leaf = 20 + ((cell * 3 + band * 2) & 7)
    if depth > 52:
        return 21
    if depth > 34:
        return 22 + (leaf & 1)
    return leaf


def render_frame(world: VoxelWorld, frame_number: int) -> tuple[Image.Image, dict]:
    width, height = jungle.WIDTH, jungle.HEIGHT
    camera_z = 13.0 + frame_number * 0.68
    camera_x = 64.0 + jungle.path_center(camera_z)
    yaw = jungle.path_yaw(camera_z)
    eye_y = world.ground_y(world.cell(int(camera_x), int(camera_z))) + jungle.EYE_ABOVE_GROUND
    image = Image.new("P", (width, height), 0)
    image.putpalette(jungle.make_palette())
    jungle.make_sky(image, camera_z)
    pixels = image.load()

    metrics = {
        "frame": frame_number,
        "camera_z": round(camera_z, 4),
        "screen_columns": width,
        "ray_cell_visits": 0,
        "ground_height_reads": 0,
        "ground_material_reads": 0,
        "vegetation_mask_reads": 0,
        "vertical_band_tests": 0,
        "voxel_spans": 0,
        "span_row_tests": 0,
        "voxel_span_row_tests": 0,
        "ground_span_row_tests": 0,
        "framebuffer_pixel_writes": 0,
        "ground_span_writes": 0,
        "voxel_span_writes": 0,
        "max_depth_steps": MAX_DEPTH - 1,
    }

    cos_yaw, sin_yaw = math.cos(yaw), math.sin(yaw)
    for screen_x in range(width):
        covered = bytearray(height)
        # As in the firmware voxel renderer, nearer ground owns all rows below
        # its projected edge. This ceiling lets farther terrain fill only the
        # newly exposed interval instead of rescanning the entire lower column.
        ceiling = height
        ray_side = (screen_x - width * 0.5) / jungle.FOCAL
        depth = 2
        while depth <= MAX_DEPTH:
            wx = camera_x + depth * (ray_side * cos_yaw + sin_yaw)
            wz = camera_z + depth * (cos_yaw - ray_side * sin_yaw)
            map_x, map_z = math.floor(wx) & 127, math.floor(wz) & 127
            cell = world.cell(map_x, map_z)
            ground = world.ground_y(cell)
            material = get_material(world.material, cell)
            mask = world.vegetation[cell]
            metrics["ray_cell_visits"] += 1
            metrics["ground_height_reads"] += 1
            metrics["ground_material_reads"] += 1
            metrics["vegetation_mask_reads"] += 1

            # Draw the voxel slices first at this depth, then the terrain
            # column. Near samples own each row they fill; farther samples
            # complete only still-empty parts of the screen column.
            # Combine adjacent occupied bands of the same material class into
            # one vertical span. This keeps the fixed eight-bit column mask
            # but avoids painting each 1.5-unit slice independently.
            for group_start in (0, 4):
                band, group_end = group_start, group_start + 4
                while band < group_end:
                    metrics["vertical_band_tests"] += 1
                    if not mask & (1 << band):
                        band += 1
                        continue
                    run_start = band
                    run_end = band
                    band += 1
                    while band < group_end:
                        metrics["vertical_band_tests"] += 1
                        if mask & (1 << band):
                            run_end = band
                            band += 1
                        else:
                            band += 1
                            break
                    metrics["voxel_spans"] += 1
                    bottom_y_world = ground + run_start * VOXEL_BAND_HEIGHT
                    top_y_world = ground + (run_end + 1) * VOXEL_BAND_HEIGHT
                    sy_top = int(jungle.HORIZON - jungle.FOCAL * (top_y_world - eye_y) / depth)
                    sy_bottom = int(jungle.HORIZON - jungle.FOCAL * (bottom_y_world - eye_y) / depth)
                    y0 = max(0, min(height, sy_top))
                    y1 = max(0, min(height, sy_bottom + 1, ceiling))
                    if y1 <= y0:
                        continue
                    ink = palette_voxel(run_end, cell, depth)
                    for sy in range(y0, y1):
                        metrics["span_row_tests"] += 1
                        metrics["voxel_span_row_tests"] += 1
                        if not covered[sy]:
                            pixels[screen_x, sy] = ink
                            covered[sy] = 1
                            metrics["framebuffer_pixel_writes"] += 1
                            metrics["voxel_span_writes"] += 1

            ground_top = int(jungle.HORIZON + jungle.FOCAL * (eye_y - ground) / depth)
            y0 = max(0, min(height, ground_top))
            if y0 < ceiling:
                ink = palette_ground(material, depth)
                for sy in range(y0, ceiling):
                    metrics["span_row_tests"] += 1
                    metrics["ground_span_row_tests"] += 1
                    if not covered[sy]:
                        pixels[screen_x, sy] = ink
                        covered[sy] = 1
                        metrics["framebuffer_pixel_writes"] += 1
                        metrics["ground_span_writes"] += 1
                ceiling = y0
            depth += 1

    return image, metrics


def write_report(outdir: Path, world: VoxelWorld, frames: list[dict], count: int,
                 delay_ms: int) -> None:
    map_bytes = len(world.height) + len(world.material) + len(world.vegetation)
    frame_bytes = jungle.WIDTH * jungle.HEIGHT
    palette_bytes = 32 * 2
    column_scratch_bytes = (jungle.HEIGHT + 7) // 8
    report = {
        "schema": 1,
        "evidence": "host voxel-map projection and deterministic work counts",
        "source": "host-only prototype; no firmware source or measured target timing",
        "native_size": [jungle.WIDTH, jungle.HEIGHT],
        "camera": "same path and camera_z=13.0+0.68*frame as dense-jungle baseline",
        "frame_count": count,
        "frame_delay_ms": delay_ms,
        "world_grid": [MAP_SIDE, MAP_SIDE],
        "vertical_voxel_bands": 8,
        "vertical_band_height_world_units": VOXEL_BAND_HEIGHT,
        "map_bytes": {
            "height_u8": len(world.height),
            "ground_material_4bpp": len(world.material),
            "vegetation_8_band_mask_u8": len(world.vegetation),
            "total_world_map": map_bytes,
            "indexed_frame": frame_bytes,
            "rgb565_palette": palette_bytes,
            "per_column_coverage_bitset": column_scratch_bytes,
            "estimated_fixed_payload_total": map_bytes + frame_bytes + palette_bytes + column_scratch_bytes,
            "current_baseline_voxel_arena_bytes": 101376,
            "excess_over_baseline_arena_bytes": map_bytes + frame_bytes - 101376,
        },
        "world_occupancy": {
            "tree_centers": world.tree_centers,
            "cells_with_vegetation": world.occupied_cells,
            "occupied_vertical_voxels": world.occupied_voxels,
            "cells_with_trunk": world.trunk_cells,
            "cells_with_canopy": world.canopy_cells,
        },
        "per_frame": frames,
        "summary": {},
        "limits": [
            "Column projection traces one fixed horizontal ray per screen x and visits map cells near-to-far.",
            "Map reads and span-loop visits are exact for this host algorithm; no instruction-cycle or ESP32 FPS claim is made.",
            "The prototype uses Python floating-point map access and a byte-per-row occlusion array; firmware can implement the same mask in 30 bytes per column.",
            "The packed vegetation mask assigns vertical material by band: lower four bits are trunk, upper four bits are leaves/canopy.",
            "The 128x128 maps and 320x240 index image exceed the existing 101,376-byte arena by the vegetation mask size; a target port needs a split/static/flash layout or another compression tradeoff.",
            "No optional grass sprite overlay is included so the voxel projection and voxel vegetation cost remain isolated.",
        ],
    }
    keys = ("ray_cell_visits", "ground_height_reads", "ground_material_reads",
            "vegetation_mask_reads", "vertical_band_tests", "voxel_spans", "span_row_tests",
            "voxel_span_row_tests", "ground_span_row_tests",
            "framebuffer_pixel_writes", "ground_span_writes", "voxel_span_writes")
    for key in keys:
        values = [row[key] for row in frames]
        report["summary"][key] = {
            "min": min(values), "max": max(values),
            "mean": round(sum(values) / len(values), 2),
            "total": sum(values),
        }
    (outdir / "work-counts.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    with (outdir / "work-counts.csv").open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=list(frames[0].keys()))
        writer.writeheader()
        writer.writerows(frames)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--frames", type=int, default=36)
    parser.add_argument("--frame-ms", type=int, default=90)
    parser.add_argument("--outdir", type=Path, default=OUT_DIR)
    args = parser.parse_args()
    if not 1 <= args.frames <= 240:
        raise SystemExit("--frames must be in 1..240")
    if args.frame_ms < 20:
        raise SystemExit("--frame-ms must be at least 20")
    args.outdir.mkdir(parents=True, exist_ok=True)
    world = VoxelWorld()
    rendered = [render_frame(world, i) for i in range(args.frames)]
    images = [item[0] for item in rendered]
    metrics = [item[1] for item in rendered]
    images[0].save(args.outdir / "preview.png", optimize=False)
    images[0].save(args.outdir / "motion.gif", save_all=True,
                   append_images=images[1:], duration=args.frame_ms, loop=0,
                   optimize=False, disposal=2)
    write_report(args.outdir, world, metrics, args.frames, args.frame_ms)
    print(f"Wrote {args.frames} native {jungle.WIDTH}x{jungle.HEIGHT} frames from a {MAP_SIDE}x{MAP_SIDE} voxel world")


if __name__ == "__main__":
    main()
