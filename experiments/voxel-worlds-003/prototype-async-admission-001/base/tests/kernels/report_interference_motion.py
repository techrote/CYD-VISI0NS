#!/usr/bin/env python3
"""Validate motion observations and render native worst-case replay images."""
from __future__ import annotations

import argparse
import hashlib
import json
import math
import re
import subprocess
from pathlib import Path

from PIL import Image, ImageDraw

VARIANTS = ("reference", "grid4-selected", "patch4-hard", "patch4-feather", "grid3-compensated")
NAMES = ("DOUBLE", "SELECTED", "HARD R4", "FEATHER R4", "GRID 3PX")
METRICS = ("spatial", "temporal", "boundary")


def sha(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def key(row: dict) -> tuple:
    return tuple(row[name] for name in ("preset", "seed", "frequency", "contrast", "window"))


def ion_palette(root: Path) -> list[int]:
    line = next(line for line in (root / "src/app/palette.cpp").read_text().splitlines() if '{"Ion"' in line)
    anchors = [tuple(map(int, values)) for values in re.findall(r"\{(\d+),(\d+),(\d+)\}", line)]
    if len(anchors) != 6:
        raise ValueError("Unexpected native Ion palette definition")
    palette = []
    for index in range(256):
        segment = min(index // 51, 4)
        fraction = index - segment * 51
        rgb = [(a * (51 - fraction) + b * fraction + 25) // 51
               for a, b in zip(anchors[segment], anchors[segment + 1])]
        packed = ((rgb[0] & 248) << 8) | ((rgb[1] & 252) << 3) | (rgb[2] >> 3)
        palette.extend((((packed >> 11) & 31) * 255 // 31,
                        ((packed >> 5) & 63) * 255 // 63, (packed & 31) * 255 // 31))
    return palette


def read_image(path: Path, palette: list[int] | None = None) -> Image.Image:
    with Image.open(path) as original:
        result = original.convert("L")
    if result.size != (320, 240):
        raise ValueError("Unexpected native replay dimensions")
    if palette is not None:
        result.putpalette(palette)
        return result.convert("RGB")
    return result


def validate_animation(path: Path, frames: list[Image.Image], durations: list[int]) -> dict:
    """Bind decoded, composited RGB and its full timeline to native previews.

    GIF writers may coalesce identical adjacent images. Comparing canonical
    RGB runs accepts that lossless change while rejecting any changed pixel or
    duration. Hashes are receipts; the qualification compares complete bytes.
    """
    if not frames or len(frames) != len(durations) or any(value <= 0 for value in durations):
        raise ValueError("Invalid native animation timeline")
    size = frames[0].size
    expected = [(frame.convert("RGB").tobytes(), duration) for frame, duration in zip(frames, durations)]
    if any(frame.size != size for frame in frames):
        raise ValueError("Inconsistent native animation dimensions")
    decoded = []
    with Image.open(path) as animation:
        if animation.format != "GIF" or animation.info.get("loop") != 0 or animation.size != size:
            raise ValueError("Unexpected animation format, loop or dimensions")
        for index in range(animation.n_frames):
            animation.seek(index)
            duration = animation.info.get("duration")
            if not isinstance(duration, int) or duration <= 0 or animation.size != size:
                raise ValueError("Invalid decoded animation frame")
            decoded.append((animation.convert("RGB").tobytes(), duration))
    def runs(sequence: list[tuple[bytes, int]]) -> list[tuple[bytes, int]]:
        result: list[tuple[bytes, int]] = []
        for pixels, duration in sequence:
            if result and result[-1][0] == pixels:
                result[-1] = (pixels, result[-1][1] + duration)
            else:
                result.append((pixels, duration))
        return result
    if runs(decoded) != runs(expected):
        raise ValueError("Decoded GIF RGB or presentation timeline differs from native frames")
    def receipt(sequence: list[tuple[bytes, int]]) -> list[dict]:
        return [{"rgb_sha256": hashlib.sha256(pixels).hexdigest(), "duration_ms": duration}
                for pixels, duration in sequence]
    return {"bytes": path.stat().st_size, "sha256": sha(path), "size": list(size), "loop": 0,
            "input_frames": len(expected), "decoded_frames": len(decoded),
            "total_duration_ms": sum(durations), "final_input_pause_ms": durations[-1],
            "decoded_rgb_and_timeline_exact": True, "comparison": "complete composited RGB bytes and canonical duration runs",
            "input_frame_bindings": receipt(expected), "decoded_frame_bindings": receipt(decoded)}


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--raw", type=Path, required=True)
    parser.add_argument("--sanitized", type=Path, required=True)
    parser.add_argument("--exe", type=Path, required=True)
    parser.add_argument("--work", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--source-hashes", type=Path)
    parser.add_argument("--sanitizer-description", default="ASan/UBSan/float-cast-overflow; executing environment sets LeakSanitizer policy")
    args = parser.parse_args()
    records = [json.loads(line) for line in args.raw.read_text().splitlines()]
    sanitized = [json.loads(line) for line in args.sanitized.read_text().splitlines()]
    if records != sanitized or records[-1].get("pass") is not True or records[-1].get("trajectories") != 270:
        raise ValueError("Full optimized and sanitizer motion observations must agree exactly")
    quality = [record for record in records if record["kind"] == "motion_quality"]
    baseline = {key(row): row for row in quality if row["candidate"] == "grid4-selected"}
    if len(quality) != 1080 or len(baseline) != 270:
        raise ValueError("Incomplete motion cohort")
    for row in quality:
        for metric, array in zip(METRICS, ("frame", "temporal", "boundary")):
            observed = row[metric]
            if observed["squared"] != sum(row[f"{array}_squared"]) or observed["maximum"] != max(row[f"{array}_maximum"]):
                raise ValueError("Trajectory totals differ from frame observations")
            if not math.isclose(observed["rms"], math.sqrt(observed["squared"] / observed["count"]), rel_tol=1e-10, abs_tol=1e-12):
                raise ValueError("Incorrect motion RMS")
    args.output.mkdir(parents=True, exist_ok=True)
    args.work.mkdir(parents=True, exist_ok=True)
    root = Path(__file__).resolve().parents[2]
    palette = ion_palette(root)
    summaries, worst = [], []
    for name in VARIANTS[2:]:
        rows = [row for row in quality if row["candidate"] == name]
        summary = {"candidate": name, "trajectories": len(rows)}
        for metric, array in zip(METRICS, ("frame", "temporal", "boundary")):
            differences = [row[metric]["squared"] - baseline[key(row)][metric]["squared"] for row in rows]
            frame_differences = [a - b for row in rows for a, b in zip(
                row[f"{array}_maximum"], baseline[key(row)][f"{array}_maximum"])]
            item = max(rows, key=lambda row: row[f"{metric}_regression"]["maximum_delta"])
            regression = item[f"{metric}_regression"]
            summary[metric] = {
                "rms_improved": sum(value < 0 for value in differences),
                "rms_equal": sum(value == 0 for value in differences),
                "rms_worsened": sum(value > 0 for value in differences),
                "maximum_frame_peak_regression": max(frame_differences),
                "frame_peaks_worsened": sum(value > 0 for value in frame_differences),
                "maximum_same_sample_regression": regression["maximum_delta"],
                "samples_worsened": sum(row[f"{metric}_regression"]["worsened"] for row in rows),
                "samples_compared": sum(row[f"{metric}_regression"]["count"] for row in rows),
            }
            worst.append({"candidate": name, "metric": metric, "cohort": item,
                          "sample": regression, "update": item["first_update"] + regression["frame"]})
        summaries.append(summary)

    replay_cache: dict[tuple, Path] = {}
    def replay(row: dict, update: int) -> Path:
        identity = (row["preset"], row["seed"], row["frequency"], row["contrast"], update)
        if identity not in replay_cache:
            destination = args.work / ("replay-" + "-".join(str(value) for value in identity))
            result = subprocess.run([str(args.exe.resolve()), str(destination), "--motion-frame", *(str(value) for value in identity)],
                                    text=True, capture_output=True, check=True, timeout=30)
            if json.loads(result.stdout).get("pass") is not True:
                raise ValueError("Native replay failed")
            replay_cache[identity] = destination
        return replay_cache[identity]

    sheet = Image.new("RGB", (960, len(worst) * 236 + 30), "#0c0f18")
    draw = ImageDraw.Draw(sheet)
    for column, name in enumerate(NAMES):
        draw.text((column * 192 + 8, 10), name, fill="#dce6f5")
    for index, item in enumerate(worst):
        row, sample = item["cohort"], item["sample"]
        directory = replay(row, item["update"])
        pixels = {variant: read_image(directory / f"current-{variant}.pgm").tobytes() for variant in VARIANTS}
        pixel, neighbor = sample["pixel"], sample["neighbor"]
        def error(variant: str) -> int:
            value = pixels[variant][pixel] - pixels["reference"][pixel]
            if item["metric"] == "boundary":
                value -= pixels[variant][neighbor] - pixels["reference"][neighbor]
            elif item["metric"] == "temporal":
                before = read_image(directory / f"previous-{variant}.pgm").tobytes()
                original = read_image(directory / "previous-reference.pgm").tobytes()
                value -= before[pixel] - original[pixel]
            return value
        if error(item["candidate"]) != sample["candidate_signed_error"] or error("grid4-selected") != sample["baseline_signed_error"]:
            raise ValueError("Native worst-case replay does not reproduce the measured same-sample error")
        x, y = pixel % 320, pixel // 320
        left, top = min(max(x - 24, 0), 272), min(max(y - 24, 0), 192)
        box = (left, top, left + 48, top + 48)
        line_y = 30 + index * 236
        draw.text((8, line_y), f"{item['candidate']} / {item['metric']} | P{row['preset']} seed {row['seed']:08x} | controls {row['frequency']}/{row['contrast']} | update {item['update']}", fill="#dce6f5")
        draw.text((8, line_y + 16), f"Same-sample absolute error +{sample['maximum_delta']}: {abs(sample['baseline_signed_error'])} -> {abs(sample['candidate_signed_error'])}; pixel ({x},{y}); native RGB565 Ion, nearest 4x", fill="#a7b7cc")
        for column, variant in enumerate(VARIANTS):
            image = read_image(directory / f"current-{variant}.pgm", palette).crop(box).resize((192, 192), Image.Resampling.NEAREST)
            sheet.paste(image, (column * 192, line_y + 38))
            px, py = column * 192 + (x - left) * 4, line_y + 38 + (y - top) * 4
            draw.rectangle((px - 1, py - 1, px + 4, py + 4), outline="#ffffff")
    sheet.save(args.output / "interference-motion-worst.png")

    animations = []
    for selected in (worst[2], worst[3], worst[7]):
        row, sample = selected["cohort"], selected["sample"]
        x, y = sample["pixel"] % 320, sample["pixel"] // 320
        left, top = min(max(x - 32, 0), 256), min(max(y - 32, 0), 176)
        frames = []
        for frame in range(24):
            directory = replay(row, row["first_update"] + frame)
            canvas = Image.new("P", (640, 162), 0); canvas.putpalette(palette)
            draw = ImageDraw.Draw(canvas)
            for column, (variant, name) in enumerate(zip(VARIANTS, NAMES)):
                image = read_image(directory / f"current-{variant}.pgm").crop((left, top, left + 64, top + 64))
                image = image.resize((128, 128), Image.Resampling.NEAREST); image.putpalette(palette)
                canvas.paste(image, (column * 128, 34)); draw.text((column * 128 + 4, 3), name, fill=255)
            draw.text((4, 18), f"SLOW REVIEW | UPDATE {row['first_update'] + frame} | LOOP RESTARTS AFTER 24 SAMPLES", fill=255)
            frames.append(canvas)
        filename = f"interference-motion-{selected['candidate']}-{selected['metric']}.gif"
        durations = [80] * 23 + [600]
        frames[0].save(args.output / filename, save_all=True, append_images=frames[1:], loop=0,
                       duration=durations, optimize=False, disposal=2)
        validation = validate_animation(args.output / filename, frames, durations)
        animations.append({"file": filename, **validation,
                           "cohort": {name: row[name] for name in ("preset", "seed", "frequency", "contrast", "first_update")},
                           "display": "nearest 2x; 80ms/sample slow review; final600ms pause then restart"})
    paths = ["tests/kernels/compare_interference.cpp", "tests/kernels/interference_motion.inc", "src/app/palette.cpp",
             "src/kernel_scenes/internal.h", "src/kernels/math.cpp", "src/kernels/fractal.cpp", "src/kernels/sine_table.cpp",
             "include/visions/scene.h", "include/visions/compute.h", "include/visions/build.h",
             "include/visions/kernels/math.h", "include/visions/kernels/fractal.h"]
    paths += [str(path.relative_to(root)) for path in sorted((root / "src/kernel_scenes").glob("*.cpp"))]
    source_hashes = json.loads(args.source_hashes.read_text()) if args.source_hashes else {path: sha(root / path) for path in paths}
    report = {
        "schema": 1, "scope": "HOST_NATIVE_RECONSTRUCTION_MOTION", "physical": "NOT-RUN",
        "default_changed": False, "qualification": records[-1], "sanitizer": args.sanitizer_description,
        "raw_sha256": sha(args.raw), "sanitized_sha256": sha(args.sanitized),
        "source_sha256": source_hashes, "replay_binary_sha256": sha(args.exe),
        "replay_source_sha256": {path: sha(root / path) for path in paths}, "report_sha256": sha(Path(__file__)),
        "metrics": "8-bit intensity before palette; temporal is error in consecutive frame differences; boundary is error across fixed hard-patch perimeter pairs",
        "decision": "Retain selected default. Aggregate improvements coexist with local spatial, temporal and boundary regressions.",
        "candidates": summaries, "worst_replays": worst, "animated_reviews": animations,
    }
    (args.output / "interference-motion-summary.json").write_text(json.dumps(report, indent=2) + "\n")


if __name__ == "__main__":
    main()
