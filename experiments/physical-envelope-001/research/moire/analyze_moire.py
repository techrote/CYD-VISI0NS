#!/usr/bin/env python3
"""Analyze deterministic native Moire/bitplane host examples; no hardware IO."""
import csv
import hashlib
import json
from pathlib import Path
import platform
import subprocess
import sys

import numpy as np
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent
OUT = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "generated"
WIDTH, HEIGHT = 320, 240
DELTA_K = (-0.01, 0.01)  # B-A in cycles / pixel, x/y order.
PHASES = (0, 1, 2, 4, 8, 16, 25, 50)


def load_gray(name):
    return np.asarray(Image.open(OUT / name).convert("L"), dtype=np.float64) / 255.0


def load_rgb(name):
    return np.asarray(Image.open(OUT / name).convert("RGB"), dtype=np.uint8)


def peak_summary(array, low_limit=0.10, min_radius=0.001):
    """Windowed 2-D spectrum; report the strongest non-DC low-band bin."""
    h, w = array.shape
    signal = np.array(array, dtype=np.float64, copy=True)
    signal -= signal.mean()
    window = np.outer(np.hanning(h), np.hanning(w))
    spectrum = np.fft.fftshift(np.fft.fft2(signal * window))
    power = np.abs(spectrum) ** 2
    fx = np.fft.fftshift(np.fft.fftfreq(w))
    fy = np.fft.fftshift(np.fft.fftfreq(h))
    grid_x, grid_y = np.meshgrid(fx, fy)
    radius = np.hypot(grid_x, grid_y)
    band = (radius > min_radius) & (radius < low_limit)
    masked = np.where(band, power, -1.0)
    iy, ix = np.unravel_index(np.argmax(masked), masked.shape)
    peak = float(max(masked[iy, ix], 0.0))
    total = float(power[band].sum())
    amp = 2.0 * abs(spectrum[iy, ix]) / max(float(window.sum()), 1e-12)
    return {
        "peak_fx_cycles_per_pixel": float(fx[ix]),
        "peak_fy_cycles_per_pixel": float(fy[iy]),
        "peak_wavelength_pixels": float(1.0 / max(radius[iy, ix], 1e-12)),
        "peak_bin_x": int(ix - w // 2),
        "peak_bin_y": int(iy - h // 2),
        "peak_amplitude_window_normalized": amp,
        "peak_power_fraction_of_selected_band": peak / total if total else 0.0,
    }


def triangle_coverage(x, y):
    # Phase difference (B-A) in cycles is -0.01*x + 0.01*y. The XOR
    # disagreement rises to 1 at a half-cycle shift, then falls to 0 at a
    # full-cycle shift; the triangle therefore has a 1-cycle period.
    z = (0.01 * (y - x)) % 1.0
    return 2.0 * min(z, 1.0 - z)


def triangle_map(width, height):
    yy, xx = np.mgrid[0:height, 0:width]
    delta_cycles = 0.01 * (yy - xx)
    folded = np.mod(delta_cycles, 1.0)
    return 2.0 * np.minimum(folded, 1.0 - folded)


def block_coverage(xor_mask, block=16):
    cropped = xor_mask[: (HEIGHT // block) * block, : (WIDTH // block) * block]
    coarse = cropped.reshape(HEIGHT // block, block, WIDTH // block, block).mean(axis=(1, 3))
    return coarse


def make_contact_sheet():
    names = [
        ("Field A: Nyquist", "field-a.pgm"),
        ("Field B: near Nyquist", "field-b.pgm"),
        ("B alias: identical samples", "field-b-alias.pgm"),
        ("Boolean AND", "logic-and.pgm"),
        ("Boolean XOR", "logic-xor.pgm"),
        ("Boolean OR", "logic-or.pgm"),
        ("Analog cosine sum", "analog-sum.ppm"),
        ("Analog cosine product", "analog-product.ppm"),
        ("Current mask kernel, phase 0", "shader-phase-00.ppm"),
        ("Current mask kernel, phase 16", "shader-phase-16.ppm"),
        ("Nyquist XOR block mean (host only)", "nyquist-xor-block-coverage.png"),
        ("Sub-Nyquist A, k=(0.40,0)", "subnyquist-a.pgm"),
        ("Sub-Nyquist B, k=(0.39,0.01)", "subnyquist-b.pgm"),
        ("Sub-Nyquist XOR", "subnyquist-xor.pgm"),
        ("Sub-Nyquist analog product", "subnyquist-analog-product.ppm"),
        ("Sub-Nyquist sampled block mean", "subnyquist-sampled-coverage.png"),
        ("Sub-Nyquist supersampled reference", "subnyquist-supersampled-coverage.png"),
    ]
    cell_w, cell_h = 320, 268
    sheet = Image.new("RGB", (cell_w * 3, cell_h * 6), (18, 20, 25))
    draw = ImageDraw.Draw(sheet)
    for i, (label, name) in enumerate(names):
        img = Image.open(OUT / name).convert("RGB").resize((320, 240), Image.Resampling.NEAREST)
        x, y = (i % 3) * cell_w, (i // 3) * cell_h
        sheet.paste(img, (x, y + 24))
        draw.text((x + 3, y + 4), label, fill=(245, 245, 245))
    sheet.save(OUT / "overview.png")


def main():
    a = load_gray("field-a.pgm") > 0.5
    b = load_gray("field-b.pgm") > 0.5
    alias = load_gray("field-b-alias.pgm") > 0.5
    native_checks = list(csv.DictReader((OUT / "native-checks.csv").open()))
    if not np.array_equal(b, alias):
        raise SystemExit("ERROR: rationally equivalent B fields differ on the pixel lattice")

    logic_rows = []
    high_band_peaks = {}
    for op in ("and", "xor", "or", "a-not-b"):
        values = load_gray(f"logic-{op}.pgm")
        summary = peak_summary(values)
        logic_rows.append({"operation": op, **summary, "occupancy": float(values.mean())})
        high_band_peaks[op] = peak_summary(values, low_limit=0.71, min_radius=0.20)

    xor_mask = np.logical_xor(a, b).astype(np.float64)
    nyquist_coarse = block_coverage(xor_mask, 16)
    # Nearest-neighbor enlargement is illustrative only; coarse values are the
    # actual 16x16 box means, not additional LCD resolution.
    coarse_u8 = np.clip(np.rint(nyquist_coarse * 255.0), 0, 255).astype(np.uint8)
    Image.fromarray(coarse_u8, mode="L").resize((WIDTH, HEIGHT), Image.Resampling.NEAREST).save(OUT / "nyquist-xor-block-coverage.png")
    predicted = np.empty_like(nyquist_coarse)
    block = 16
    for by in range(nyquist_coarse.shape[0]):
        for bx in range(nyquist_coarse.shape[1]):
            predicted[by, bx] = triangle_coverage(bx * block + (block - 1) / 2,
                                                  by * block + (block - 1) / 2)
    nyquist_center_mae = float(np.mean(np.abs(nyquist_coarse - predicted)))

    sub_xor = load_gray("subnyquist-xor.pgm") > 0.5
    sub_coarse = block_coverage(sub_xor.astype(np.float64), block)
    analytic_map = triangle_map(WIDTH, HEIGHT)
    analytic_coarse = block_coverage(analytic_map, block)
    # Directly supersample the continuous square-wave carriers inside each
    # 16x16 logical block at 8x per axis. Integer phase arithmetic uses units
    # of 1/1600 cycle, making strict quarter-cycle ties deterministic.
    supersampled = np.empty_like(sub_coarse)
    scale = 8
    samples_per_block = block * scale
    axis16 = np.arange(samples_per_block, dtype=np.int64) * 2 + 1
    qx, qy = np.meshgrid(axis16, axis16)
    for by in range(supersampled.shape[0]):
        for bx in range(supersampled.shape[1]):
            xx16 = bx * block * 16 + qx
            yy16 = by * block * 16 + qy
            phase_a = (40 * xx16) % 1600
            phase_b = (39 * xx16 + yy16) % 1600
            positive_a = (phase_a < 400) | (phase_a > 1200)
            positive_b = (phase_b < 400) | (phase_b > 1200)
            supersampled[by, bx] = np.logical_xor(positive_a, positive_b).mean()
    sampled_to_triangle = float(np.mean(np.abs(sub_coarse - analytic_coarse)))
    supersampled_to_triangle = float(np.mean(np.abs(supersampled - analytic_coarse)))
    sampled_to_supersampled = float(np.mean(np.abs(sub_coarse - supersampled)))
    for name, values in (("subnyquist-sampled-coverage.png", sub_coarse),
                         ("subnyquist-supersampled-coverage.png", supersampled)):
        image_u8 = np.clip(np.rint(values * 255.0), 0, 255).astype(np.uint8)
        Image.fromarray(image_u8, mode="L").resize((WIDTH, HEIGHT), Image.Resampling.NEAREST).save(OUT / name)
    sub_xor_peak = peak_summary(sub_xor.astype(np.float64))
    sub_xor_high_peak = peak_summary(sub_xor.astype(np.float64), low_limit=0.71, min_radius=0.20)

    phase_rows = []
    phase_images = []
    previous = None
    for phase in PHASES:
        img = load_rgb(f"shader-phase-{phase:02d}.ppm")
        if previous is None:
            diff_fraction, mean_abs = 0.0, 0.0
            corr = 1.0
        else:
            delta = np.abs(img.astype(np.int16) - previous.astype(np.int16))
            diff_fraction = float(np.any(delta != 0, axis=2).mean())
            mean_abs = float(delta.mean())
            corr = float(np.corrcoef(img.astype(np.float64).ravel(), previous.astype(np.float64).ravel())[0, 1])
        phase_rows.append({
            "phase_units_100th_cycle": phase,
            "changed_rgb565_pixel_fraction_vs_previous": diff_fraction,
            "mean_abs_rgb_channel_delta_0_255": mean_abs,
            "frame_pixel_correlation_vs_previous": corr,
            "unique_rgb_colors": int(np.unique(img.reshape(-1, 3), axis=0).shape[0]),
        })
        phase_images.append(Image.fromarray(img))
        previous = img

    # A simple temporal quality measure for this generated sequence: 2-D spatial
    # spectra are reported separately; no physical LCD response is simulated.
    if phase_images:
        phase_images[0].save(OUT / "mask-phase-sequence.gif", save_all=True,
                             append_images=phase_images[1:], duration=240, loop=0,
                             disposal=2, optimize=False)

    with (OUT / "spectrum.csv").open("w", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=list(logic_rows[0]))
        writer.writeheader(); writer.writerows(logic_rows)
    with (OUT / "temporal.csv").open("w", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=list(phase_rows[0]))
        writer.writeheader(); writer.writerows(phase_rows)

    predicted_lambda = 1.0 / np.hypot(*DELTA_K)
    actual = {row["operation"]: row for row in logic_rows}
    report = {
        "classification": "deterministic host simulation from native integer planes; not a physical display capture",
        "dimensions": [WIDTH, HEIGHT],
        "base_repository_commit": subprocess.check_output(
            ["git", "-C", str(ROOT.parents[3]), "rev-parse", "HEAD"], text=True
        ).strip(),
        "determinism": {
            "random_seed": None,
            "randomness": "none; rational integer phase maps and fixed phase list",
            "binary_threshold": "strict cos(phase)>0; rational phase units modulo 100; phases 25 and 75 are zero crossings and map false",
            "analog_examples": "host double-precision cosine, quantized to 8-bit grayscale; illustrative comparison only",
            "native_compiler": "LLVM clang 23.1.4, x86_64-pc-windows-msvc, -std=c++17 -O2 -Wall -Wextra -Werror",
            "analysis_runtime": {
                "python": sys.version,
                "numpy": np.__version__,
                "pillow": Image.__version__ if hasattr(Image, "__version__") else __import__("PIL").__version__,
                "platform": platform.platform(),
            },
        },
        "sample_format": "320x240 logical samples; binary fields then RGB565 mask kernel output",
        "carriers_cycles_per_pixel": {
            "A": [0.50, 0.0],
            "B": [0.49, 0.01],
            "B_alias": [0.51, -0.01],
        },
        "predicted_fundamental_difference_cycles_per_pixel": list(DELTA_K),
        "predicted_beat_wavelength_pixels": float(predicted_lambda),
        "sampled_alias_exact": bool(np.array_equal(b, alias)),
        "sampled_alias_pixel_differences": int(np.count_nonzero(b != alias)),
        "native_kernel_fast_reference": all(row["reference_fast_equal"] == "PASS" for row in native_checks),
        "native_phase_checks": native_checks,
        "low_band_boolean_spectra": logic_rows,
        "high_band_boolean_peaks": high_band_peaks,
        "nyquist_demodulation": {
            "sampled_A": "cos(2π·0.50x)>0; on the integer lattice, exactly (-1)^x",
            "sampled_B": "cos(2π·(0.49x+0.01y))>0",
            "xor_result": "binary baseband envelope after Nyquist-carrier cancellation; not continuous coverage",
            "observed_low_band_peak": actual["xor"],
            "center_triangle_mae_diagnostic_only": nyquist_center_mae,
        },
        "sub_nyquist_coverage_probe": {
            "A_cycles_per_pixel": [0.40, 0.0],
            "B_cycles_per_pixel": [0.39, 0.01],
            "delta_k_B_minus_A": [-0.01, 0.01],
            "sampled_XOR_low_band_peak": sub_xor_peak,
            "sampled_XOR_high_band_peak": sub_xor_high_peak,
            "coverage_block_pixels": block,
            "continuous_carrier_supersample_per_axis": scale,
            "supersample_threshold": "integer rational phase units modulo 1600; exact zero-crossing false",
            "sampled_block_mean_mae_vs_triangle_area_mean": sampled_to_triangle,
            "supersampled_block_mean_mae_vs_triangle_area_mean": supersampled_to_triangle,
            "sampled_vs_supersampled_block_mean_mae": sampled_to_supersampled,
            "interpretation": "host numerical comparison only; continuous-area integration is not an ILI9341 optical model",
        },
        "nyquist_block_diagnostic": {
            "block_size_pixels": 16,
            "cells": [int(nyquist_coarse.shape[1]), int(nyquist_coarse.shape[0])],
            "note": "A Nyquist-aligned integer-sampled XOR is a binary demodulated envelope, so center-sampled triangle coverage is intentionally not treated as its expected output",
        },
        "temporal_phase_sequence": phase_rows,
        "limits": [
            "Boolean low-frequency structure is a nonlinear beat/alias of sampled fields, not recovered source detail.",
            "The block coverage image is a host 16x16 box-average visualization, not an ILI9341 output mode.",
            "RGB565 values are exact software model outputs; optical pixel aperture, panel response, scanout and tearing are not simulated.",
            "No ESP32 instruction time, SRAM impact, DMA cost or target visual test is measured here.",
        ],
    }
    source_files = [ROOT / "generate_moire.cpp", ROOT / "analyze_moire.py",
                    ROOT.parents[1] / "src" / "mask_kernels.cpp",
                    ROOT.parents[1] / "src" / "mask_kernels.h"]
    report["source_sha256"] = {
        path.relative_to(ROOT.parents[1]).as_posix(): hashlib.sha256(path.read_bytes()).hexdigest()
        for path in source_files
    }
    make_contact_sheet()
    report["generated_sha256"] = {
        path.name: hashlib.sha256(path.read_bytes()).hexdigest()
        for path in sorted(OUT.iterdir()) if path.is_file() and path.name != "analysis.json"
    }
    (OUT / "analysis.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"out": str(OUT), "predicted_beat_px": predicted_lambda,
                      "sampled_alias_exact": report["sampled_alias_exact"],
                      "and_peak": actual["and"]["peak_wavelength_pixels"],
                      "xor_peak": actual["xor"]["peak_wavelength_pixels"],
                      "nyquist_center_triangle_diagnostic_mae": nyquist_center_mae,
                      "sub_sampled_vs_triangle_mae": sampled_to_triangle,
                      "sub_supersampled_vs_triangle_mae": supersampled_to_triangle,
                      "phase_tests": len(phase_rows)}, indent=2))


if __name__ == "__main__":
    main()
