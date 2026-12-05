#!/usr/bin/env python3
"""Render the same jungle route with a packed, fixed-size grass sprite atlas."""

from __future__ import annotations

import argparse
import csv
import json
import math
import sys
from dataclasses import dataclass
from pathlib import Path

from PIL import Image, ImageDraw

BASE_DIR = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(BASE_DIR))
import render as jungle  # noqa: E402  Baseline scene functions; left unchanged.

OUT_DIR = Path(__file__).parent


@dataclass(frozen=True)
class PackedMask:
    name: str
    width: int
    height: int
    data: bytes
    mirror: bool


SHAPES = {
    "near": [
        "0000003000000",
        "0000003200000",
        "0000033201000",
        "0000032102000",
        "0000321002000",
        "0000320003200",
        "0003210003100",
        "0012210003200",
        "0132210032100",
        "0223210032100",
        "1223210032200",
        "2233210132100",
        "1232232232100",
        "1222223232200",
        "0122222222210",
        "0011111111100",
        "0000111110000",
    ],
    "mid": [
        "000030000",
        "000031000",
        "000130100",
        "000230200",
        "001230200",
        "011203200",
        "012203210",
        "122233210",
        "023223210",
        "123223211",
        "122222221",
        "011111110",
    ],
    "far": [
        "00300",
        "00300",
        "01310",
        "02320",
        "12321",
        "22322",
        "11211",
    ],
}


def pack_rows(rows: list[str], name: str, mirror: bool = False) -> PackedMask:
    if not rows or any(len(row) != len(rows[0]) for row in rows):
        raise ValueError(f"{name} rows must have equal non-zero width")
    normalized = [row[::-1] if mirror else row for row in rows]
    width, height = len(normalized[0]), len(normalized)
    pixels = [int(c) for row in normalized for c in row]
    if any(value < 0 or value > 3 for value in pixels):
        raise ValueError(f"{name} uses a mask value outside 0..3")
    packed = bytearray((len(pixels) + 3) // 4)
    for i, value in enumerate(pixels):
        packed[i >> 2] |= value << ((i & 3) * 2)
    return PackedMask(name, width, height, bytes(packed), mirror)


ATLAS = tuple(
    pack_rows(rows, f"{size}-{orientation}", mirror=(orientation == "mirror"))
    for size, rows in SHAPES.items()
    for orientation in ("normal", "mirror")
)
ATLAS_BY_SIZE = {
    size: {mask.mirror: mask for mask in ATLAS if mask.name.startswith(size + "-")}
    for size in SHAPES
}
ATLAS_BYTES = sum(len(mask.data) for mask in ATLAS)


def pack_aligned_rows(mask: PackedMask) -> tuple[bytes, int]:
    """Pack rows independently so zero four-texel groups can be skipped."""
    size, orientation = mask.name.split("-", 1)
    rows = SHAPES[size]
    if orientation == "mirror":
        rows = [row[::-1] for row in rows]
    stride = (mask.width + 3) // 4
    packed = bytearray(stride * mask.height)
    for y, row in enumerate(rows):
        for x, character in enumerate(row):
            packed[y * stride + (x >> 2)] |= int(character) << ((x & 3) * 2)
    return bytes(packed), stride


ROW_ATLAS = {mask.name: pack_aligned_rows(mask) for mask in ATLAS}
ROW_ATLAS_BYTES = sum(len(payload) for payload, _ in ROW_ATLAS.values())


@dataclass(frozen=True)
class SpanMask:
    rows: tuple[tuple[int, int], ...]
    spans: tuple[tuple[int, int, int], ...]
    payload: bytes
    encoded_bytes: int


def pack_nonzero_spans(mask: PackedMask) -> SpanMask:
    """Store only contiguous nontransparent runs, retaining packed 2bpp values."""
    size, orientation = mask.name.split("-", 1)
    source_rows = SHAPES[size]
    if orientation == "mirror":
        source_rows = [row[::-1] for row in source_rows]
    rows: list[tuple[int, int]] = []
    spans: list[tuple[int, int, int]] = []
    payload = bytearray()
    for row in source_rows:
        first = len(spans)
        x = 0
        while x < len(row):
            while x < len(row) and row[x] == "0":
                x += 1
            if x == len(row):
                break
            start = x
            values: list[int] = []
            while x < len(row) and row[x] != "0":
                values.append(int(row[x]))
                x += 1
            byte_offset = len(payload)
            for base in range(0, len(values), 4):
                packed = 0
                for offset, value in enumerate(values[base:base + 4]):
                    packed |= value << (offset * 2)
                payload.append(packed)
            spans.append((start, len(values), byte_offset))
        rows.append((first, len(spans) - first))
    # Exact byte count for uint8 row pairs, (x,length,offset) descriptors and
    # separately byte-aligned 2bpp run payloads. All current fields fit uint8.
    if len(spans) > 255 or len(payload) > 255:
        raise ValueError(f"{mask.name} span table exceeds byte offsets")
    encoded_bytes = 2 * len(rows) + 3 * len(spans) + len(payload)
    return SpanMask(tuple(rows), tuple(spans), bytes(payload), encoded_bytes)


SPAN_ATLAS = {mask.name: pack_nonzero_spans(mask) for mask in ATLAS}
SPAN_ATLAS_BYTES = sum(mask.encoded_bytes for mask in SPAN_ATLAS.values())
SPAN_DESCRIPTOR_COUNT = sum(len(mask.spans) for mask in SPAN_ATLAS.values())


def unpack_at(mask: PackedMask, x: int, y: int) -> int:
    index = y * mask.width + x
    return (mask.data[index >> 2] >> ((index & 3) * 2)) & 3


def grass_positions(camera_z: float, camera_x: float) -> list[dict]:
    """Generate world-locked clumps from a deterministic path-relative grid."""
    items: list[dict] = []
    yaw = jungle.path_yaw(camera_z)
    eye_y = jungle.terrain_height(camera_x, camera_z) + jungle.EYE_ABOVE_GROUND
    first = math.floor((camera_z + 1.0) / 1.18)
    last = math.floor((camera_z + 34.0) / 1.18)
    for row in range(first, last + 1):
        z = row * 1.18 + (jungle.hash01(row, 0, 701) - 0.5) * 0.24
        center = jungle.path_center(z)
        for col in range(-13, 14):
            lateral = col * 0.76 + (jungle.hash01(row, col, 709) - 0.5) * 0.43
            if abs(lateral) < 1.68 and jungle.hash01(row, col, 719) > 0.065:
                continue
            if abs(lateral) > 9.6:
                continue
            x = center + lateral
            ground = jungle.terrain_height(x, z)
            p = jungle.project(x, ground + 0.04, z, camera_x, camera_z, yaw, eye_y)
            if p is None or p[2] > 38.0:
                continue
            sx, sy, depth = p
            if sy < jungle.HORIZON + 3 or sy > jungle.HEIGHT + 12:
                continue
            if depth < 4.8:
                size = "near"
            elif depth < 11.5:
                size = "mid"
            else:
                size = "far"
            mirror = jungle.hash01(row, col, 727) >= 0.5
            items.append({"kind": "grass", "x": x, "z": z, "screen_x": sx,
                          "screen_y": sy, "depth": depth, "size": size,
                          "mirror": mirror, "row": row, "col": col})
    return items


def stamp_mask(image: Image.Image, mask: PackedMask, x_center: int, y_base: int,
               depth: float, counters: dict, mode: str = "packed") -> None:
    left = x_center - mask.width // 2
    top = y_base - mask.height
    x0, y0 = max(0, left), max(0, top)
    x1, y1 = min(jungle.WIDTH, left + mask.width), min(jungle.HEIGHT, top + mask.height)
    counters["grass_stamps"] += 1
    if x0 >= x1 or y0 >= y1:
        return
    counters["stamps_touching_screen"] += 1

    colors = (0, 22, 24, 27) if depth < 7.0 else ((0, 21, 23, 26) if depth < 16.0 else (0, 20, 22, 25))
    pixels = image.load()
    if mode == "packed":
        # Baseline: visit every in-bounds texel, including transparent cells.
        for dy in range(y0, y1):
            my = dy - top
            for dx in range(x0, x1):
                mx = dx - left
                value = unpack_at(mask, mx, my)
                counters["atlas_texel_visits"] += 1
                if value:
                    pixels[dx, dy] = colors[value]
                    counters["mask_nonzero_visits"] += 1
                    counters["framebuffer_pixel_writes"] += 1
        return

    if mode == "spans":
        # Precomputed descriptors omit transparent texels. Each stored span is
        # decoded and drawn directly; no per-pixel opacity branch is needed.
        encoded = SPAN_ATLAS[mask.name]
        source_x0, source_x1 = x0 - left, x1 - left
        for dy in range(y0, y1):
            my = dy - top
            first, span_count = encoded.rows[my]
            for index in range(first, first + span_count):
                counters["span_descriptor_visits"] += 1
                span_x, span_length, byte_offset = encoded.spans[index]
                run_start = max(span_x, source_x0)
                run_end = min(span_x + span_length, source_x1)
                for mx in range(run_start, run_end):
                    within = mx - span_x
                    value = (encoded.payload[byte_offset + (within >> 2)] >>
                             ((within & 3) * 2)) & 3
                    counters["atlas_texel_visits"] += 1
                    pixels[left + mx, dy] = colors[value]
                    counters["mask_nonzero_visits"] += 1
                    counters["framebuffer_pixel_writes"] += 1
        return

    if mode != "row-byte":
        raise ValueError(f"unknown stamp mode: {mode}")

    # Independent row packing lets a zero byte skip four transparent texels
    # after one load/test. Nonzero bytes decode visible values and preserve the
    # exact 2bpp colors. This is an algorithmic candidate, not a cycle claim.
    row_data, row_stride = ROW_ATLAS[mask.name]
    source_x0, source_x1 = x0 - left, x1 - left
    first_group, last_group = source_x0 >> 2, (source_x1 - 1) >> 2
    for dy in range(y0, y1):
        my = dy - top
        row_offset = my * row_stride
        for group in range(first_group, last_group + 1):
            byte = row_data[row_offset + group]
            counters["atlas_byte_checks"] += 1
            if byte == 0:
                continue
            counters["nonzero_groups"] += 1
            group_x = group * 4
            for within in range(4):
                mx = group_x + within
                if mx < source_x0 or mx >= source_x1 or mx >= mask.width:
                    continue
                value = (byte >> (within * 2)) & 3
                counters["atlas_texel_visits"] += 1
                if value:
                    pixels[left + mx, dy] = colors[value]
                    counters["mask_nonzero_visits"] += 1
                    counters["framebuffer_pixel_writes"] += 1


def render_frame(frame_number: int, stamp_mode: str = "packed") -> tuple[Image.Image, dict]:
    camera_z = 13.0 + frame_number * 0.68
    camera_x = jungle.path_center(camera_z)
    yaw = jungle.path_yaw(camera_z)
    eye_y = jungle.terrain_height(camera_x, camera_z) + jungle.EYE_ABOVE_GROUND

    image = Image.new("P", (jungle.WIDTH, jungle.HEIGHT), 0)
    image.putpalette(jungle.make_palette())
    jungle.make_sky(image, camera_z)
    jungle.render_ground(image, camera_x, camera_z, yaw, eye_y)
    draw = ImageDraw.Draw(image)

    objects = []
    # Preserve the exact baseline trees but leave its procedural fern drawings
    # out; the atlas stamps are the alternate understory implementation.
    for item in jungle.instance_list(camera_x, camera_z):
        if item["kind"] != "tree":
            continue
        p = jungle.project(item["x"], jungle.terrain_height(item["x"], item["z"]),
                           item["z"], camera_x, camera_z, yaw, eye_y)
        if p is None or p[2] > 90:
            continue
        item["depth"] = p[2]
        objects.append(item)

    grasses = grass_positions(camera_z, camera_x)
    objects.extend(grasses)
    objects.sort(key=lambda item: item["depth"], reverse=True)

    counters = {
        "frame": frame_number,
        "camera_z": round(camera_z, 4),
        "grass_stamps": 0,
        "stamps_touching_screen": 0,
        "atlas_texel_visits": 0,
        "atlas_byte_checks": 0,
        "nonzero_groups": 0,
        "span_descriptor_visits": 0,
        "mask_nonzero_visits": 0,
        "framebuffer_pixel_writes": 0,
    }
    for item in objects:
        if item["kind"] == "tree":
            jungle.draw_tree(draw, item, camera_x, camera_z, yaw, eye_y, item["depth"])
        else:
            mask = ATLAS_BY_SIZE[item["size"]][item["mirror"]]
            stamp_mask(image, mask, int(round(item["screen_x"])),
                       int(round(item["screen_y"])), item["depth"], counters,
                       stamp_mode)
    counters["tree_objects"] = sum(item["kind"] == "tree" for item in objects)
    return image, counters


def write_work_report(outdir: Path, per_frame: list[dict], frames: int,
                      frame_ms: int, stamp_mode: str = "packed") -> None:
    records = {
        "schema": 2,
        "evidence": "deterministic host-operation-counts",
        "stamp_mode": stamp_mode,
        "camera": "shared baseline path; camera_z=13.0+0.68*frame",
        "native_size": [jungle.WIDTH, jungle.HEIGHT],
        "frame_count": frames,
        "frame_delay_ms": frame_ms,
        "atlas_format": "2bpp packed coverage; values 0 transparent, 1 shadow, 2 leaf, 3 highlight",
        "atlas_bytes_total": (SPAN_ATLAS_BYTES if stamp_mode == "spans" else
                              ROW_ATLAS_BYTES if stamp_mode == "row-byte" else ATLAS_BYTES),
        "atlas": [{"name": mask.name, "width": mask.width, "height": mask.height,
                   "packed_bytes": len(mask.data),
                   "span_count": len(SPAN_ATLAS[mask.name].spans),
                   "span_encoded_bytes": SPAN_ATLAS[mask.name].encoded_bytes,
                   "mirror_prebaked": mask.mirror}
                  for mask in ATLAS],
        "per_frame": per_frame,
        "summary": {},
        "limits": [
            "Counts cover the grass stamp loop only; tree polygon rasterization and ground ray sampling are excluded.",
            "Packed mode visits every in-bounds texel; row-byte mode checks aligned four-texel bytes; spans mode visits nontransparent pixels only.",
            "These are deterministic algorithmic counts, not host timing, ESP32 cycle counts, or FPS measurements.",
            "The host scene uses Pillow and Python floating point; row-byte output still requires a C++ port and physical measurement.",
        ],
    }
    keys = ("grass_stamps", "stamps_touching_screen", "atlas_texel_visits",
            "atlas_byte_checks", "nonzero_groups", "span_descriptor_visits",
            "mask_nonzero_visits", "framebuffer_pixel_writes", "tree_objects")
    for key in keys:
        values = [row[key] for row in per_frame]
        records["summary"][key] = {
            "min": min(values), "max": max(values),
            "mean": round(sum(values) / len(values), 2),
            "total": sum(values),
        }
    (outdir / "work-counts.json").write_text(json.dumps(records, indent=2) + "\n", encoding="utf-8")
    with (outdir / "work-counts.csv").open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=list(per_frame[0].keys()))
        writer.writeheader()
        writer.writerows(per_frame)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--frames", type=int, default=36)
    parser.add_argument("--frame-ms", type=int, default=90)
    parser.add_argument("--outdir", type=Path, default=OUT_DIR)
    parser.add_argument("--stamp-mode", choices=("packed", "row-byte", "spans"), default="packed",
                        help="row-byte skips transparent groups; spans draws precomputed nonzero runs")
    args = parser.parse_args()
    if not 1 <= args.frames <= 240:
        raise SystemExit("--frames must be in 1..240")
    if args.frame_ms < 20:
        raise SystemExit("--frame-ms must be at least 20")
    args.outdir.mkdir(parents=True, exist_ok=True)
    rendered = [render_frame(i, args.stamp_mode) for i in range(args.frames)]
    frames = [entry[0] for entry in rendered]
    counts = [entry[1] for entry in rendered]
    frames[0].save(args.outdir / "preview.png", optimize=False)
    frames[0].save(args.outdir / "motion.gif", save_all=True,
                   append_images=frames[1:], duration=args.frame_ms, loop=0,
                   optimize=False, disposal=2)
    write_work_report(args.outdir, counts, args.frames, args.frame_ms, args.stamp_mode)
    atlas_bytes = (SPAN_ATLAS_BYTES if args.stamp_mode == "spans" else
                   ROW_ATLAS_BYTES if args.stamp_mode == "row-byte" else ATLAS_BYTES)
    print(f"Wrote {args.frames} native {jungle.WIDTH}x{jungle.HEIGHT} frames; mode={args.stamp_mode}; atlas={atlas_bytes} bytes")


if __name__ == "__main__":
    main()
