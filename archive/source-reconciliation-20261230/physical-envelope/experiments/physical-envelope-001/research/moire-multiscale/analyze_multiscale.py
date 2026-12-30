#!/usr/bin/env python3
"""Analyze deterministic native multi-carrier Boolean fields; host only."""
from __future__ import annotations
import csv
import hashlib
import json
import math
from pathlib import Path
import platform
import sys

import numpy as np
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent
OUT = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "generated"
W, H = 320, 240
PHASES = (0, 37, 125, 250, 333, 500, 667, 777, 900)
CASES = ("beat-and", "beat-xor", "parity3", "and3", "or3", "combo-xor", "combo-and-xor", "combo-xor-or", "direct-target")
CARRIERS = {"beat_a": (0.48, 0.0), "beat_b": (0.47, 0.01),
            "beat_b_sample_alias": (0.53, -0.01),
            "high_a": (0.22, 0.09), "high_b": (0.21, -0.07), "high_c": (0.23, 0.05)}


def load_pgm(path: Path) -> np.ndarray:
    image = Image.open(path).convert("L")
    array = np.asarray(image, dtype=np.float64) / 255.0
    if array.shape != (H, W):
        raise ValueError(f"{path}: unexpected shape {array.shape}")
    return array


def load_ppm(path: Path) -> np.ndarray:
    image = Image.open(path).convert("RGB")
    array = np.asarray(image)
    if array.shape != (H, W, 3):
        raise ValueError(f"{path}: unexpected shape {array.shape}")
    return array


def signed_alias(f: float) -> float:
    return (f + 0.5) % 1.0 - 0.5


def vector_alias(v: tuple[float, float]) -> tuple[float, float]:
    x, y = signed_alias(v[0]), signed_alias(v[1])
    # A real sampled field is also invariant to simultaneous frequency reversal.
    if x < 0 or (x == 0 and y < 0):
        x, y = -x, -y
    return x, y


def spectral(array: np.ndarray) -> tuple[np.ndarray, np.ndarray, np.ndarray]:
    signal = np.array(array, dtype=np.float64, copy=True)
    signal -= signal.mean()
    window = np.outer(np.hanning(H), np.hanning(W))
    ft = np.fft.fftshift(np.fft.fft2(signal * window))
    power = np.abs(ft) ** 2
    fx = np.fft.fftshift(np.fft.fftfreq(W))
    fy = np.fft.fftshift(np.fft.fftfreq(H))
    xx, yy = np.meshgrid(fx, fy)
    return power, xx, yy


def peak_in(power: np.ndarray, xx: np.ndarray, yy: np.ndarray, lo: float, hi: float):
    radius = np.hypot(xx, yy)
    valid = ((radius > 0) if lo == 0 else (radius >= lo)) & (radius < hi)
    masked = np.where(valid, power, -1.0)
    iy, ix = np.unravel_index(np.argmax(masked), masked.shape)
    if masked[iy, ix] < 0:
        return {"fx": None, "fy": None, "period_px": None, "band_power_fraction": 0.0}
    total = float(power[valid].sum())
    peak = float(power[iy, ix])
    return {"fx": float(xx[iy, ix]), "fy": float(yy[iy, ix]),
            "period_px": float(1 / np.hypot(xx[iy, ix], yy[iy, ix])),
            "peak_power": peak,
            "band_power_fraction": peak / total if total else 0.0}


def component_evidence(array: np.ndarray, vector: tuple[float, float]):
    """Power near the predicted component at the nearest finite-image FFT bin."""
    power, _, _ = spectral(array)
    fx = np.fft.fftshift(np.fft.fftfreq(W))
    fy = np.fft.fftshift(np.fft.fftfreq(H))
    target = vector_alias(vector)
    samples = []
    for tx, ty in (target, (-target[0], -target[1])):
        ix = int(np.argmin(np.abs(fx - tx)))
        iy = int(np.argmin(np.abs(fy - ty)))
        samples.append((float(power[iy, ix]), float(fx[ix]), float(fy[iy]),
                        float(fx[ix] - tx), float(fy[iy] - ty)))
    peak, px, py, dx, dy = max(samples, key=lambda sample: sample[0])
    return {"raw_vector_xy": vector, "sampled_real_field_alias_xy": target,
            "nearest_fft_bin_xy": (px, py), "bin_error_xy": (dx, dy),
            "power_at_nearest_bin": peak}


def save_spectrum(path: Path, power: np.ndarray):
    logp = np.log1p(power)
    low, high = np.percentile(logp, (2, 99.8))
    img = np.clip((logp - low) / max(high - low, 1e-12) * 255, 0, 255).astype(np.uint8)
    img[H // 2 - 1:H // 2 + 2, W // 2 - 1:W // 2 + 2] = 255
    Image.fromarray(img, mode="L").resize((W * 2, H * 2), Image.Resampling.NEAREST).save(path)


def block_mean(array: np.ndarray, size: int) -> np.ndarray:
    h = H // size * size
    w = W // size * size
    return array[:h, :w].reshape(h // size, size, w // size, size).mean(axis=(1, 3))


def write_heat(array: np.ndarray, path: Path, scale: int = 12):
    values = np.clip(array * 255, 0, 255).astype(np.uint8)
    Image.fromarray(values, "L").resize((values.shape[1] * scale, values.shape[0] * scale), Image.Resampling.NEAREST).save(path)


def main():
    rows, arrays = [], {}
    for phase in PHASES:
        for name in CASES:
            a = load_pgm(OUT / f"{name}-phase-{phase}.pgm")
            arrays[(name, phase)] = a
            power, xx, yy = spectral(a)
            entry = {"case": name, "phase_units_1000": phase, "occupancy": float(a.mean())}
            for band, lo, hi in (("base", 0.0, 0.08), ("mid", 0.08, 0.20), ("high", 0.20, math.sqrt(0.5))):
                entry[band] = peak_in(power, xx, yy, lo, hi)
            entry["power_fraction_by_band"] = {}
            radius = np.hypot(xx, yy)
            total = float(power[radius > 0].sum())
            for band, lo, hi in (("base", 0, 0.08), ("mid", 0.08, 0.20), ("high", 0.20, math.sqrt(0.5))):
                valid = ((radius > 0) if lo == 0 else (radius >= lo)) & (radius < hi)
                entry["power_fraction_by_band"][band] = float(power[valid].sum() / total)
            rows.append(entry)
            if phase == 0:
                save_spectrum(OUT / f"spectrum-{name}.png", power)
                write_heat(block_mean(a, 16), OUT / f"block16-{name}.png", 16)

    phase_rows = []
    for case in CASES:
        for phase in PHASES[1:]:
            current = arrays[(case, phase)]
            phase_rows.append({"case": case, "phase_from": PHASES[0], "phase_to": phase,
                               "changed_pixels_vs_phase0": int(np.count_nonzero(current != arrays[(case, PHASES[0])])),
                               "fraction_changed_vs_phase0": float(np.mean(current != arrays[(case, PHASES[0])])),
                               "mean_occupancy": float(current.mean())})

    # Analytic signed-vector products for the fundamental component of a*b*c.
    ks = [CARRIERS[k] for k in ("high_a", "high_b", "high_c")]
    combinations = []
    for signs in ((1,1,1),(1,1,-1),(1,-1,1),(1,-1,-1),(-1,1,1),(-1,1,-1),(-1,-1,1),(-1,-1,-1)):
        raw = (sum(s*k[0] for s,k in zip(signs, ks)), sum(s*k[1] for s,k in zip(signs, ks)))
        alias = vector_alias(raw)
        combinations.append({"signs": signs, "raw_cycles_per_pixel_xy": raw,
                            "sampled_real_field_alias_xy": alias,
                            "alias_magnitude_cycles_per_pixel": math.hypot(*alias),
                            "alias_period_pixels": 1/math.hypot(*alias) if alias != (0,0) else None})

    beat_vector = (CARRIERS["beat_b"][0] - CARRIERS["beat_a"][0],
                   CARRIERS["beat_b"][1] - CARRIERS["beat_a"][1])
    component_checks = {
        "two_carrier_difference": component_evidence(arrays[("beat-xor", 0)], beat_vector),
        "three_carrier_fundamental_combinations": [
            {**combo, **component_evidence(arrays[("parity3", 0)], combo["raw_cycles_per_pixel_xy"])}
            for combo in combinations
        ],
    }

    alias_checks = []
    for phase in PHASES:
        b = load_pgm(OUT / f"carrier-beat-b-phase-{phase}.pgm")
        alias = load_pgm(OUT / f"carrier-beat-b-alias-phase-{phase}.pgm")
        different = int(np.count_nonzero(b != alias))
        if different:
            raise ValueError(f"sampled alias differs at phase {phase}: {different} pixels")
        alias_checks.append({"phase_units_1000": phase, "different_pixels": different,
                             "sha256_b": hashlib.sha256(b.tobytes()).hexdigest(),
                             "sha256_alias": hashlib.sha256(alias.tobytes()).hexdigest()})

    # Direct-analog comparisons: these inputs are references, not target outputs.
    y, x = np.mgrid[0:H, 0:W]
    analog = np.cos(2*np.pi*(ks[0][0]*x + ks[0][1]*y)) * np.cos(2*np.pi*(ks[1][0]*x + ks[1][1]*y)) * np.cos(2*np.pi*(ks[2][0]*x + ks[2][1]*y))
    analog_norm = (analog - analog.min()) / (analog.max() - analog.min())
    write_heat(analog_norm, OUT / "analog-product-triple.png", 2)
    for name in CASES:
        write_heat(arrays[(name, 0)], OUT / f"field-{name}.png", 2)
    for name in ("beat-xor", "parity3", "and3", "or3", "direct-target"):
        power, _, _ = spectral(arrays[(name, 0)])
        save_spectrum(OUT / f"spectrum-{name}-analysis.png", power)
    write_heat(block_mean(arrays[("beat-xor", 0)], 16), OUT / "block16-beat-xor-display.png", 32)
    write_heat(block_mean(arrays[("parity3", 0)], 16), OUT / "block16-parity3-display.png", 32)
    write_heat(block_mean(arrays[("direct-target", 0)], 16), OUT / "block16-direct-target-display.png", 32)

    # RGB565 screenshots are host math applied via the existing native library.
    shader_hashes = {}
    for phase in PHASES:
        data = load_ppm(OUT / f"shader-4phase-{phase}.ppm")
        shader_hashes[str(phase)] = hashlib.sha256(data.tobytes()).hexdigest()

    with (OUT / "spectral-metrics.csv").open("w", newline="", encoding="utf-8") as f:
        fields = ["case", "phase_units_1000", "occupancy", "base", "mid", "high", "power_fraction_by_band"]
        writer = csv.DictWriter(f, fieldnames=fields); writer.writeheader()
        for row in rows: writer.writerow({k: json.dumps(row[k], separators=(",", ":")) if isinstance(row[k], (dict, list)) else row[k] for k in fields})
    with (OUT / "phase-metrics.csv").open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=list(phase_rows[0])); writer.writeheader(); writer.writerows(phase_rows)

    # Three rows contrast raw sampled bits, local area averages and color/shader output.
    panels = [
        ("Two-field XOR, sampled pixels", OUT / "field-beat-xor.png"),
        ("16 x 16 local area mean, host visualization", OUT / "block16-beat-xor-display.png"),
        ("Two-field XOR, windowed spectrum", OUT / "spectrum-beat-xor.png"),
        ("Three-field parity, sampled pixels", OUT / "field-parity3.png"),
        ("Three-field parity, 16 x 16 local area mean", OUT / "block16-parity3-display.png"),
        ("Three-field parity, windowed spectrum", OUT / "spectrum-parity3.png"),
        ("Direct target component, sampled binary field", OUT / "field-direct-target.png"),
        ("Direct target, 16 x 16 local area mean", OUT / "block16-direct-target-display.png"),
        ("Direct target, windowed spectrum", OUT / "spectrum-direct-target.png"),
        ("AND of three fields", OUT / "field-and3.png"),
        ("OR of three fields", OUT / "field-or3.png"),
        ("Four ordered RGB565 modifiers, phase zero", OUT / "shader-4phase-0.ppm"),
    ]
    sheet = Image.new("RGB", (1920, 2032), (12, 14, 18))
    for index, (label, image_path) in enumerate(panels):
        col, row = index % 3, index // 3
        x0, y0 = col * 640, row * 508
        heading = Image.new("RGB", (640, 28), (22, 24, 30))
        ImageDraw.Draw(heading).text((8, 7), label, fill=(245, 245, 245))
        image = Image.open(image_path).convert("RGB").resize((640, 480), Image.Resampling.NEAREST)
        sheet.paste(heading, (x0, y0)); sheet.paste(image, (x0, y0 + 28))
    sheet.save(OUT / "multiscale-overview.png")

    report = {
        "status": "PASS", "scope": "host-only deterministic rational samples; no target capture",
        "grid": {"width": W, "height": H, "sample_count": W*H},
        "threshold": "cos-positive on integer phase units modulo1000; quarter-cycle ties false; no random state",
        "carriers_cycles_per_pixel_xy": CARRIERS,
        "phase_units_modulo": 1000, "phases": PHASES,
        "fundamental_signed_combinations_high_three_carrier_product": combinations,
        "fft_component_checks": component_checks,
        "exact_sampled_alias_checks": alias_checks,
        "interpretation": [
            "Boolean sign operations introduce DC, carrier, sum/difference and odd-harmonic terms; product-form algebra predicts candidate vectors, not measured amplitude.",
            "Vectors are sampled modulo the pixel lattice; the result is newly synthesized raster structure, not recovered input detail or extra resolution.",
            "The direct-target binary field isolates one aliased fundamental for comparison with the three-carrier parity texture; their bit patterns are not equivalent.",
            "The finite Hann-window FFT has bin leakage and only approximates the rational analytic vectors.",
            "Host RGB565 outputs exercise current reference/fast mask kernels and a synthetic gradient; no ESP32 instruction time, heap, DMA, panel aperture, optical scanout or flicker is modeled."
        ],
        "spectral_samples": rows,
        "phase_differences": phase_rows,
        "rgb565_shader_sha256_by_phase": shader_hashes,
        "sources_sha256": {str(p): hashlib.sha256(p.read_bytes()).hexdigest() for p in (ROOT/"generate_multiscale.cpp", ROOT/"analyze_multiscale.py", ROOT.parents[1]/"src/mask_kernels.cpp", ROOT.parents[1]/"src/mask_kernels.h")},
        "outputs_sha256": {p.name: hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(OUT.iterdir()) if p.is_file() and p.name != "analysis.json"},
        "environment": {"python": sys.version, "numpy": np.__version__, "platform": platform.platform(), "pillow": Image.__version__ if hasattr(Image,"__version__") else None}
    }
    (OUT/"analysis.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    print(json.dumps({"status":"PASS","spectral_rows":len(rows),"phase_pairs":len(phase_rows),"alias_vectors":len(combinations),"target":"NOT RUN","overview":str(OUT/"multiscale-overview.png")},indent=2))

if __name__ == "__main__": main()
