#!/usr/bin/env python3
"""Byte-compare the optimized aurora compositor to its preserved baseline."""

from __future__ import annotations

import hashlib
import importlib.util
from pathlib import Path

ROOT = Path(__file__).resolve().parent
BASELINE_PATH = ROOT / "render_reference_baseline.py"
OPTIMIZED_PATH = ROOT / "render.py"
BASELINE_SHA256 = "6FE9EFD60785029AA10CA3CE240225DB4791E2E988BAA079584E8343FC19BFBD"
FRAMES = 96


def load_module(name: str, path: Path):
    spec = importlib.util.spec_from_file_location(name, path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"cannot load {path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


baseline_hash = hashlib.sha256(BASELINE_PATH.read_bytes()).hexdigest().upper()
if baseline_hash != BASELINE_SHA256:
    raise SystemExit(f"baseline source changed: {baseline_hash}")

baseline = load_module("aurora_baseline", BASELINE_PATH)
optimized = load_module("aurora_optimized", OPTIMIZED_PATH)
cell_total = 0

for frame in range(FRAMES):
    old_pixels = baseline.sky_background()
    new_pixels = optimized.sky_background()
    old_cells = baseline.draw_aurora(old_pixels, frame, FRAMES)
    new_cells = optimized.draw_aurora(new_pixels, frame, FRAMES)
    if bytes(old_pixels) != bytes(new_pixels):
        first = next(i for i, (a, b) in enumerate(zip(old_pixels, new_pixels)) if a != b)
        raise SystemExit(
            f"frame {frame}: indexed aurora mismatch at "
            f"pixel ({first % 320},{first // 320})"
        )

    old_ridge_writes = baseline.draw_ridges(old_pixels, frame, FRAMES)
    new_ridge_writes = optimized.draw_ridges(new_pixels, frame, FRAMES)
    if bytes(old_pixels) != bytes(new_pixels):
        first = next(i for i, (a, b) in enumerate(zip(old_pixels, new_pixels)) if a != b)
        raise SystemExit(
            f"frame {frame}: indexed full-frame mismatch at "
            f"pixel ({first % 320},{first // 320})"
        )

    old_image = baseline.image_from_indexed(old_pixels)
    new_image = optimized.image_from_indexed(new_pixels)
    if old_image.tobytes() != new_image.tobytes():
        first = next(i for i, (a, b) in enumerate(
            zip(old_image.tobytes(), new_image.tobytes())
        ) if a != b)
        pixel = first // 3
        raise SystemExit(
            f"frame {frame}: RGB mismatch at pixel "
            f"({pixel % 320},{pixel // 320})"
        )
    if old_image.size != (320, 240) or new_image.size != (320, 240):
        raise SystemExit(f"frame {frame}: output dimensions differ")
    if old_cells != new_cells or old_ridge_writes != new_ridge_writes:
        raise SystemExit(f"frame {frame}: work counts differ")
    cell_total += old_cells

print(f"PASS: all {FRAMES} indexed aurora and complete frame buffers are byte-identical")
print(f"baseline source SHA-256: {baseline_hash}")
print(f"active cells over {FRAMES} frames: {cell_total:,}")
print(f"blend LUT lookups: {cell_total * 4:,} -> {cell_total:,}")
print(f"lookup reduction: {cell_total * 3:,} (75%)")
