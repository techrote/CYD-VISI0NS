#!/usr/bin/env python3
"""Host-only ordered/blue-noise/error-diffusion dither comparison for CYD formats.

This measures image error and spatial/tile behavior. Host wall time is not an
ESP32 performance result, and this program never opens serial.
"""
from __future__ import annotations

import csv
import hashlib
import json
from pathlib import Path
import platform
import sys

import numpy as np
from PIL import Image, ImageDraw

OUT = Path(__file__).resolve().parent / "generated"
ASSET = Path(__file__).resolve().parent / "assets" / "blue-noise-64.png"
WIDTH, HEIGHT = 320, 240
TILE_ROWS = (4, 8, 16)
METHODS = ("nearest", "bayer8", "blue64", "floyd_steinberg")
PALETTES = {"rgb565": (5, 6, 5), "rgb222": (2, 2, 2)}
BLUE_REPO_COMMIT = "a64e300dcd96b5f8c42494c5e452c1eb409b0efb"
BLUE_REPO_PATH = "64_64/LDR_LLL1_0.png"
BLUE_PNG_SHA256 = "140c55bd97c21b9b22008d7054b492333fec67fbfc1a1b266e5b0209b647eed4"
BLUE_PNG_GIT_BLOB_SHA1 = "d1920c63aab8bcee44df5a8f9f98cdf361b11a80"


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def bayer(n: int) -> np.ndarray:
    matrix = np.array([[0]], dtype=np.int32)
    while matrix.shape[0] < n:
        matrix = np.block([[4 * matrix, 4 * matrix + 2],
                           [4 * matrix + 3, 4 * matrix + 1]])
    return matrix


def sources() -> dict[str, np.ndarray]:
    y, x = np.mgrid[0:HEIGHT, 0:WIDTH]
    xf, yf = x.astype(np.float64), y.astype(np.float64)
    gradient = np.empty((HEIGHT, WIDTH, 3), dtype=np.float64)
    gradient[..., 0] = 255.0 * xf / (WIDTH - 1)
    gradient[..., 1] = 255.0 * yf / (HEIGHT - 1)
    gradient[..., 2] = 127.5 + 105.0 * np.sin(2 * np.pi * (xf / 137.0 + yf / 193.0))
    wave = np.empty_like(gradient)
    wave[..., 0] = 127.5 + 110.0 * np.sin(2 * np.pi * (xf / 83.0 + 0.20 * np.sin(yf / 19.0)))
    wave[..., 1] = 127.5 + 110.0 * np.sin(2 * np.pi * (yf / 91.0 + xf / 257.0))
    wave[..., 2] = 127.5 + 110.0 * np.cos(2 * np.pi * (xf / 111.0 - yf / 71.0))
    return {"gradient": np.clip(gradient, 0, 255), "wavefield": np.clip(wave, 0, 255)}


def channel_levels(palette: str, channel: int) -> np.ndarray:
    if palette == "rgb222":
        code = np.array([0, 21, 42, 63] if channel == 1 else [0, 10, 21, 31],
                        dtype=np.float64)
        maximum = 63 if channel == 1 else 31
        # Displayed 8-bit value of the exact RGB565 code emitted by expandRgb222.
        return np.rint(code * 255.0 / maximum)
    bits = PALETTES[palette][channel]
    maximum = (1 << bits) - 1
    return np.arange(maximum + 1, dtype=np.float64) * (255.0 / maximum)


def choose_nearest(v: np.ndarray, levels: np.ndarray) -> np.ndarray:
    return levels[np.abs(v[..., None] - levels).argmin(axis=-1)]


def ordered_quantize(v: np.ndarray, levels: np.ndarray, rank: np.ndarray,
                     denominator: float) -> np.ndarray:
    lo = np.searchsorted(levels, v, side="right") - 1
    lo = np.clip(lo, 0, len(levels) - 1)
    hi = np.minimum(lo + 1, len(levels) - 1)
    low, high = levels[lo], levels[hi]
    frac = np.divide(v - low, high - low, out=np.zeros_like(v), where=high != low)
    threshold = (rank.astype(np.float64) + 0.5) / denominator
    return np.where((frac > threshold) & (hi > lo), high, low)


def fs_quantize(v: np.ndarray, levels: np.ndarray,
                reset_rows: int | None = None) -> np.ndarray:
    """Serpentine Floyd-Steinberg in float64 source units; optional tile resets."""
    h, w = v.shape
    out = np.empty((h, w), dtype=np.float64)
    current = np.zeros(w + 2, dtype=np.float64)
    following = np.zeros(w + 2, dtype=np.float64)
    for y in range(h):
        if reset_rows is not None and y % reset_rows == 0:
            current.fill(0.0)
            following.fill(0.0)
        reverse = bool(y & 1)
        xs = range(w - 1, -1, -1) if reverse else range(w)
        direction = -1 if reverse else 1
        for x in xs:
            adjusted = min(255.0, max(0.0, v[y, x] + current[x + 1]))
            q = levels[np.abs(levels - adjusted).argmin()]
            out[y, x] = q
            error = adjusted - q
            current[x + 1 + direction] += error * (7.0 / 16.0)
            following[x + 1 - direction] += error * (3.0 / 16.0)
            following[x + 1] += error * (5.0 / 16.0)
            following[x + 1 + direction] += error * (1.0 / 16.0)
        current, following = following, current
        following.fill(0.0)
    return out


def ranks_for(h: int, w: int, bayer_rank: np.ndarray,
              blue_rank: np.ndarray, y_override: np.ndarray | None):
    if y_override is None:
        return bayer_rank[:h, :w], blue_rank[:h, :w]
    xx = np.arange(w)[None, :]
    yy = y_override[:, None]
    return bayer_rank[yy % 8, xx % 8], blue_rank[yy % 64, xx % 64]


def quantize(image: np.ndarray, palette: str, method: str,
             bayer_rank: np.ndarray, blue_rank: np.ndarray,
             y_override: np.ndarray | None = None) -> np.ndarray:
    h, w, _ = image.shape
    rb, rn = ranks_for(h, w, bayer_rank, blue_rank, y_override)
    result = np.empty_like(image)
    for c in range(3):
        levels = channel_levels(palette, c)
        if method == "nearest":
            result[..., c] = choose_nearest(image[..., c], levels)
        elif method == "bayer8":
            result[..., c] = ordered_quantize(image[..., c], levels, rb, 64.0)
        elif method == "blue64":
            result[..., c] = ordered_quantize(image[..., c], levels, rn, 256.0)
        elif method == "floyd_steinberg":
            result[..., c] = fs_quantize(image[..., c], levels)
        else:
            raise ValueError(method)
    return result


def block_rmse(out: np.ndarray, src: np.ndarray, block: int = 8) -> float:
    h, w = src.shape[:2]
    h0, w0 = h // block * block, w // block * block
    shape = (h0 // block, block, w0 // block, block) + src.shape[2:]
    a, b = out[:h0, :w0].reshape(shape), src[:h0, :w0].reshape(shape)
    axes = (1, 3)
    return float(np.sqrt(np.mean((a.mean(axis=axes) - b.mean(axis=axes)) ** 2)))


def lowband_error_fraction(out: np.ndarray, src: np.ndarray, cutoff: float = 0.12) -> float:
    err = np.asarray(out, dtype=np.float64) - np.asarray(src, dtype=np.float64)
    if err.ndim == 3:
        spectrum = np.fft.fftshift(np.fft.fft2(err, axes=(0, 1)), axes=(0, 1))
        power = (np.abs(spectrum) ** 2).sum(axis=2)
        h, w = err.shape[:2]
    else:
        power = np.abs(np.fft.fftshift(np.fft.fft2(err))) ** 2
        h, w = err.shape
    fy = np.fft.fftshift(np.fft.fftfreq(h))[:, None]
    fx = np.fft.fftshift(np.fft.fftfreq(w))[None, :]
    radius = np.sqrt(fx * fx + fy * fy)
    total = power[radius > 0].sum()
    return float(power[(radius > 0) & (radius < cutoff)].sum() / total) if total else 0.0


def metrics_for(out: np.ndarray, src: np.ndarray) -> dict[str, float]:
    error = np.asarray(out, dtype=np.float64) - np.asarray(src, dtype=np.float64)
    return {"bias_mean_code": float(error.mean()),
            "rmse_code": float(np.sqrt(np.mean(error ** 2))),
            "mae_code": float(np.mean(np.abs(error))),
            "block8_mean_rmse_code": block_rmse(out, src),
            "error_lowband_power_fraction_r_lt_0_12": lowband_error_fraction(out, src)}


def radial_coverage() -> np.ndarray:
    y, x = np.mgrid[0:HEIGHT, 0:WIDTH]
    radius = 75.0 + 12.0 * np.sin(x / 33.0) * np.cos(y / 41.0)
    distance = np.sqrt((x - 160.0) ** 2 + (y - 120.0) ** 2)
    feather = 8.0
    return np.clip((radius + feather - distance) * (255.0 / (2.0 * feather)), 0.0, 255.0)


def mask_quantize(coverage: np.ndarray, method: str, bayer_rank: np.ndarray,
                  blue_rank: np.ndarray, y_override: np.ndarray | None = None) -> np.ndarray:
    h, w = coverage.shape
    if method == "nearest":
        return (coverage >= 127.5).astype(np.uint8) * 255
    rb, rn = ranks_for(h, w, bayer_rank, blue_rank, y_override)
    if method == "bayer8":
        return (coverage * 64.0 > (rb + 0.5) * 255.0).astype(np.uint8) * 255
    if method == "blue64":
        return (coverage * 256.0 > (rn + 0.5) * 255.0).astype(np.uint8) * 255
    if method == "floyd_steinberg":
        return fs_quantize(coverage, np.array([0.0, 255.0])).astype(np.uint8)
    raise ValueError(method)


def write_png(path: Path, image: np.ndarray) -> None:
    array = np.clip(np.rint(image), 0, 255).astype(np.uint8)
    mode = "L" if array.ndim == 2 else "RGB"
    Image.fromarray(array, mode=mode).save(path)


def compose_gallery() -> None:
    labels = METHODS
    panel_w, panel_h, header = 160, 120, 22
    sheet = Image.new("RGB", (panel_w * 4, header + (panel_h + 24) * 3), (22, 24, 29))
    draw = ImageDraw.Draw(sheet)
    draw.text((8, 4), "RGB565 / RGB222 quantized gradient and 1bpp soft-mask detail crops, 2x nearest enlargement", fill="white")
    for idx, method in enumerate(labels):
        x0 = idx * panel_w
        for row, (prefix, crop) in enumerate((
                ("rgb565_gradient", (100, 72, 180, 152)),
                ("rgb222_gradient", (100, 72, 180, 152)),
                ("mask", (196, 80, 276, 160)))):
            y0 = header + row * (panel_h + 24)
            if idx == 0:
                label = ("RGB565, " if row == 0 else
                         "RGB222, " if row == 1 else "1bpp, ") + method
                draw.text((x0 + 4, y0 + 3), label, fill=(255, 230, 150))
            im = Image.open(OUT / f"{prefix}_{method}.png").crop(crop).resize(
                (panel_w, panel_h), Image.Resampling.NEAREST)
            sheet.paste(im, (x0, y0 + 22))
    sheet.save(OUT / "gallery.png")


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    if sha256(ASSET.read_bytes()) != BLUE_PNG_SHA256:
        raise RuntimeError("Pinned 64x64 CC0 blue-noise asset hash differs")
    git_blob = hashlib.sha1(b"blob " + str(ASSET.stat().st_size).encode() + b"\0" + ASSET.read_bytes()).hexdigest()
    if git_blob != BLUE_PNG_GIT_BLOB_SHA1:
        raise RuntimeError("Pinned blue-noise Git blob differs")
    rgba = np.asarray(Image.open(ASSET).convert("RGBA"), dtype=np.uint8)
    blue_raw = rgba[..., 0]
    if blue_raw.shape != (64, 64) or len(np.unique(blue_raw)) != 256:
        raise RuntimeError("Expected pinned 64x64 8-bit blue-noise rank tile")
    histogram = np.bincount(blue_raw.ravel(), minlength=256)
    if not np.all(histogram == 16):
        raise RuntimeError("Pinned blue-noise channel is not exactly uniform")
    blue = np.tile(blue_raw, (HEIGHT // 64 + 1, WIDTH // 64 + 1))[:HEIGHT, :WIDTH]
    b8 = np.tile(bayer(8), (HEIGHT // 8, WIDTH // 8))
    metric_rows: list[dict[str, object]] = []
    metadata = {
        "classification": "host-only image-quality/tiling comparison; target timings NOT RUN",
        "size": [WIDTH, HEIGHT],
        "coordinate_convention": "screen anchored, top-left origin",
        "methods": METHODS,
        "palette_codes": {
            "rgb565": "5/6/5 bit uniform code levels",
            "rgb222": "expandRgb222 code values R/B=[0,10,21,31], G=[0,21,42,63]",
            "quantizer": "upper iff fractional position > (rank+0.5)/rank_count; endpoints clamp; nearest ties lower",
        },
        "floyd_steinberg": "serpentine 7/16,3/16,5/16,1/16; float64 host oracle; clamp to [0,255]",
        "inputs": "deterministic analytic 8-bit gradient and wavefield; no RNG",
        "blue_noise_asset": {
            "repository": "https://github.com/Calinou/free-blue-noise-textures",
            "upstream_commit": BLUE_REPO_COMMIT,
            "path": BLUE_REPO_PATH,
            "file_sha256": BLUE_PNG_SHA256,
            "git_blob_sha1": BLUE_PNG_GIT_BLOB_SHA1,
            "license": "CC0-1.0",
            "channel": "R; 64x64; all 256 ranks appear 16 times",
        },
        "tile_row_cases": (4, 8, 16),
        "host": {"python": sys.version, "platform": platform.platform(),
                 "numpy": np.__version__, "pillow": Image.__version__},
    }
    for input_name, source in sources().items():
        for palette in ("rgb565", "rgb222"):
            full_outputs = {}
            for method in METHODS:
                out = quantize(source, palette, method, b8, blue)
                full_outputs[method] = out
                metric_rows.append({"kind": "rgb", "input": input_name,
                                    "palette": palette, "method": method,
                                    **metrics_for(out, source)})
                if input_name == "gradient":
                    write_png(OUT / f"{palette}_{input_name}_{method}.png", out)
                for rows in TILE_ROWS:
                    if method == "floyd_steinberg":
                        tiled = np.stack([
                            fs_quantize(source[..., c], channel_levels(palette, c), reset_rows=rows)
                            for c in range(3)], axis=-1)
                    else:
                        local_y = np.arange(HEIGHT) % rows
                        tiled = quantize(source, palette, method, b8, blue, y_override=local_y)
                    metric_rows.append({
                        "kind": "tile_sensitivity", "input": input_name,
                        "palette": palette, "method": method, "rows": rows,
                        "changed_pixel_fraction": float(np.any(tiled != out, axis=2).mean()),
                        "block8_mean_rmse_code": block_rmse(tiled, source),
                    })
    coverage = radial_coverage()
    mask_full: dict[str, np.ndarray] = {}
    for method in METHODS:
        mask = mask_quantize(coverage, method, b8, blue)
        mask_full[method] = mask
        metric_rows.append({"kind": "mask", "input": "soft_radial_coverage",
                            "palette": "1bpp", "method": method,
                            **metrics_for(mask, coverage),
                            "coverage_on_fraction": float((mask > 0).mean())})
        write_png(OUT / f"mask_{method}.png", mask)
        for rows in TILE_ROWS:
            if method == "floyd_steinberg":
                tiled = fs_quantize(coverage, np.array([0.0, 255.0]), reset_rows=rows).astype(np.uint8)
            else:
                tiled = mask_quantize(coverage, method, b8, blue,
                                      y_override=np.arange(HEIGHT) % rows)
            metric_rows.append({"kind": "mask_tile_sensitivity",
                                "input": "soft_radial_coverage", "palette": "1bpp",
                                "method": method, "rows": rows,
                                "changed_pixel_fraction": float((tiled != mask).mean()),
                                "block8_mean_rmse_code": block_rmse(tiled, coverage)})
    for method, image in mask_full.items():
        bits = (image > 0).astype(np.uint8)
        packed = np.packbits(bits, axis=1, bitorder="little").tobytes()
        if len(packed) != 9600:
            raise RuntimeError(f"Packed mask payload {len(packed)} != 9600")
        (OUT / f"mask_{method}.1bpp").write_bytes(packed)
    compose_gallery()
    with (OUT / "metrics.csv").open("w", newline="", encoding="utf-8") as stream:
        columns = sorted({key for row in metric_rows for key in row})
        writer = csv.DictWriter(stream, fieldnames=columns)
        writer.writeheader()
        writer.writerows(metric_rows)
    metadata["metric_rows"] = len(metric_rows)
    metadata["analysis_source_sha256"] = sha256(Path(__file__).read_bytes())
    metadata["outputs"] = {}
    for path in sorted(OUT.iterdir()):
        if path.is_file() and path.name != "manifest.json":
            metadata["outputs"][path.name] = {"bytes": path.stat().st_size,
                                               "sha256": sha256(path.read_bytes())}
    metadata["mask1bpp_sha256"] = {
        method: sha256((OUT / f"mask_{method}.1bpp").read_bytes()) for method in METHODS}
    metadata["metrics_sha256"] = sha256((OUT / "metrics.csv").read_bytes())
    (OUT / "manifest.json").write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"status": "PASS", "output": OUT.as_posix(),
                      "metric_rows": len(metric_rows), "mask_bytes": 9600,
                      "blue_histogram_minmax": [int(histogram.min()), int(histogram.max())],
                      "manifest_sha256": sha256((OUT / "manifest.json").read_bytes())}, indent=2))


if __name__ == "__main__":
    main()
