#!/usr/bin/env python3
"""Assemble native-size previews from material_trench_check PPM output."""

import argparse
import hashlib
import json
import re
from pathlib import Path

from PIL import Image


def ppm_rgb565_hash(image):
    value = 2166136261
    pixels = image.convert("RGB").tobytes()
    for offset in range(0, len(pixels), 3):
        red, green, blue = pixels[offset:offset + 3]
        pixel = ((red >> 3) << 11) | ((green >> 2) << 5) | (blue >> 3)
        value = ((value ^ (pixel & 255)) * 16777619) & 0xFFFFFFFF
        value = ((value ^ (pixel >> 8)) * 16777619) & 0xFFFFFFFF
    return f"{value:08x}"


def sha256(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--frames", type=Path, required=True,
                        help="directory containing trench-tNNN.ppm files")
    parser.add_argument("--output", type=Path, required=True,
                        help="candidate evidence output directory")
    parser.add_argument("--samples", type=Path,
                        help="optional directory with representative sample PPMs")
    parser.add_argument("--duration-ms", type=int, default=133)
    args = parser.parse_args()

    args.output.mkdir(parents=True, exist_ok=True)
    files = sorted(args.frames.glob("trench-t*.ppm"),
                   key=lambda path: int(re.search(r"t(\d+)\.ppm$", path.name).group(1)))
    if not files:
        parser.error("no trench-tNNN.ppm files found")

    images = [Image.open(path).convert("RGB") for path in files]
    if any(image.size != (320, 240) for image in images):
        parser.error("all source frames must be native 320x240")
    ticks = [int(re.search(r"t(\d+)\.ppm$", path.name).group(1)) for path in files]

    png_path = args.output / "trench-flight-frame17.png"
    images[0].save(png_path, optimize=True)
    gif_path = args.output / "trench-flight-motion.gif"
    images[0].save(gif_path, save_all=True, append_images=images[1:],
                   duration=args.duration_ms, loop=0, optimize=False)

    representative_ticks = {"far": 17, "mid": 61, "near": 109}
    representative = {}
    by_tick = {int(re.search(r"t(\d+)\.ppm$", path.name).group(1)): path
               for path in files}
    for label, tick in representative_ticks.items():
        if tick not in by_tick:
            parser.error(f"{label} representative tick {tick} is missing")
        marker_path = args.output / f"trench-flight-{label}.png"
        Image.open(by_tick[tick]).convert("RGB").save(marker_path, optimize=True)
        representative[label] = {
            "tick": tick,
            "rgb565_fnv1a": ppm_rgb565_hash(Image.open(by_tick[tick])),
            "png": marker_path.name,
            "png_sha256": sha256(marker_path),
        }

    sample_files = files
    if args.samples is not None:
        sample_files = sorted(args.samples.glob("trench-t*.ppm"),
                              key=lambda path: int(re.search(r"t(\d+)\.ppm$", path.name).group(1)))
        if not sample_files:
            parser.error("no representative sample PPMs found")
    metadata = {
        "classification": "native-host RGB565 preview; not physical evidence",
        "size": [320, 240],
        "ticks": ticks,
        "gif_duration_ms": args.duration_ms,
        "representative_frames": representative,
        "frame_rgb565_fnv1a": {
            re.search(r"t(\d+)\.ppm$", path.name).group(1):
                ppm_rgb565_hash(Image.open(path))
            for path in sample_files
        },
        "input_ppm_sha256": {path.name: sha256(path) for path in files},
        "png_sha256": sha256(png_path),
        "gif_sha256": sha256(gif_path),
    }
    metadata_path = args.output / "trench-flight-preview.json"
    metadata_path.write_text(json.dumps(metadata, indent=2) + "\n",
                             encoding="utf-8")
    print(f"PREVIEW frames={len(images)} size=320x240 duration_ms={args.duration_ms}")
    print(f"PNG {png_path}")
    print(f"GIF {gif_path}")
    for label, info in representative.items():
        print(f"{label.upper()} tick={info['tick']} rgb565_fnv1a={info['rgb565_fnv1a']} png={info['png']}")
    print(f"META {metadata_path}")
    for tick, value in metadata["frame_rgb565_fnv1a"].items():
        print(f"RGB565_FNV1A tick={tick} hash={value}")


if __name__ == "__main__":
    main()
