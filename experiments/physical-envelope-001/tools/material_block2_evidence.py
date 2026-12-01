"""Validate BLOCK2 against full RGB565 references and create host-only evidence.

No serial or board access. GIF playback speed is an illustration, not a result.
"""

import argparse
from collections import defaultdict
import csv
import hashlib
import json
import math
from pathlib import Path
import shutil

import numpy as np
from PIL import Image, ImageDraw


EFFECTS = ("ice", "mercury", "lava")
TICKS = tuple(17 + sample * 12 for sample in range(24))


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def decode(data):
    if len(data) != 153600:
        raise ValueError("Expected a complete 320x240 RGB565 frame")
    return np.frombuffer(data, dtype="<u2").reshape(240, 320)


def channels(frame):
    return np.stack(((frame >> 11) & 31, (frame >> 5) & 63, frame & 31), axis=2)


def preview(frame):
    rgb = channels(frame).astype(np.uint16)
    rgb = (rgb * 255 + np.array([15, 31, 15])) // np.array([31, 63, 31])
    return Image.fromarray(rgb.astype(np.uint8))


def summary(values):
    ordered = sorted(values)
    def pct(p):
        return ordered[max(0, math.ceil(p * len(ordered) / 100) - 1)]
    return {"samples": len(ordered), "median": pct(50), "p95": pct(95),
            "p99": pct(99), "worst": max(ordered), "min": min(ordered)}


def timing_report(path):
    groups = defaultdict(list)
    per_rep = defaultdict(list)
    seen = set()
    with path.open(newline="") as file:
        rows = list(csv.DictReader(file))
    for row in rows:
        key = (row["effect"], row["quality"], int(row["rows"]))
        identity = (*key, int(row["rep"]), int(row["sample"]))
        if identity in seen:
            raise ValueError(f"Duplicate timing sample: {identity}")
        seen.add(identity)
        if row["effect"] not in EFFECTS or row["quality"] not in ("full", "block2") or int(row["rows"]) not in (4, 8, 16):
            raise ValueError("Unexpected timing cohort")
        groups[key].append(row)
        per_rep[(*key, int(row["rep"]))].append(row)
    if len(groups) != 18:
        raise ValueError("Incomplete scene/quality/rows timing grid")
    fields = tuple(name for name in rows[0] if name.endswith("_us"))
    output = []
    for key, values in sorted(groups.items()):
        if len(values) != 160:
            raise ValueError(f"Expected 4x40 measured samples: {key}")
        repetitions = []
        for rep in range(4):
            subset = per_rep[(*key, rep)]
            if sorted(int(row["sample"]) for row in subset) != list(range(40)):
                raise ValueError(f"Missing repetition samples: {key}, rep={rep}")
            repetitions.append({"rep": rep, **{name: summary([float(row[name]) for row in subset]) for name in fields}})
        output.append({"effect": key[0], "quality": key[1], "rows": key[2],
                       "metrics": {name: summary([float(row[name]) for row in values]) for name in fields},
                       "repetitions": repetitions})
    return {"csv_sha256": sha256(path.read_bytes()), "cohorts": output}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--full", type=Path, required=True, help="Frozen full-quality frame directory")
    parser.add_argument("--block2", type=Path, required=True, help="BLOCK2 oracle-generated frame directory")
    parser.add_argument("--timing", action="append", default=[], help="LABEL=CSV; repeat for distinct source/optimizer cohorts")
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    contact = Image.new("RGB", (664, 3 * 274 + 28), "#111722")
    draw = ImageDraw.Draw(contact)
    draw.text((12, 8), "FULL QUALITY (default)", fill="white")
    draw.text((344, 8), "BLOCK2 (explicit quality tradeoff)", fill="white")
    records = []
    for index, effect in enumerate(EFFECTS):
        animation = []
        for tick in TICKS:
            full_bytes = (args.full / f"{effect}-t{tick:03}.rgb565le").read_bytes()
            block_bytes = (args.block2 / f"{effect}-block2-t{tick:03}.rgb565le").read_bytes()
            full, block = decode(full_bytes), decode(block_bytes)
            oracle = full[::2, ::2].repeat(2, axis=0).repeat(2, axis=1)
            if not np.array_equal(oracle, block):
                raise ValueError(f"BLOCK2 is not the specified even-coordinate replication: {effect}/{tick}")
            error = np.abs(channels(full).astype(np.int32) - channels(block).astype(np.int32))
            records.append({"effect": effect, "tick": tick, "width": 320, "height": 240,
                            "rgb565le_bytes": len(block_bytes), "full_sha256": sha256(full_bytes),
                            "block2_sha256": sha256(block_bytes),
                            "different_pixels": int(np.count_nonzero(full != block)),
                            "mean_abs_channel_code_error_r5_g6_b5": error.mean(axis=(0, 1)).tolist(),
                            "max_abs_channel_code_error_r5_g6_b5": error.max(axis=(0, 1)).tolist()})
            pair = Image.new("RGB", (640, 260), "#111722")
            pair.paste(preview(full), (0, 20))
            pair.paste(preview(block), (320, 20))
            pd = ImageDraw.Draw(pair)
            pd.text((6, 4), f"{effect}: full | tick {tick} | host samples", fill="white")
            pd.text((326, 4), "block2 | illustrative playback", fill="white")
            animation.append(pair)
            if tick == 17:
                contact.paste(preview(full), (6, 50 + index * 274))
                contact.paste(preview(block), (338, 50 + index * 274))
                draw.text((6, 32 + index * 274), effect.upper(), fill="white")
                (args.output / f"{effect}-block2-t017.rgb565le").write_bytes(block_bytes)
                preview(block).save(args.output / f"{effect}-block2-t017.png")
        animation[0].save(args.output / f"{effect}-full-block2.gif", save_all=True,
                          append_images=animation[1:], duration=120, loop=0)
    contact.save(args.output / "full-vs-block2-contact.png")
    report = {"schema": 1, "classification": "Host-only BLOCK2 quality and speed proxy; physical target NOT RUN",
              "specification": "Each output pixel (x,y) repeats the full-quality pixel at (2*floor(x/2),2*floor(y/2)); fields and ticks unchanged",
              "quality_default": "full", "supported_effects": list(EFFECTS), "wire_bytes_per_frame": 153600,
              "display_timing": "No display/API/DMA/optical measurement in this host benchmark",
              "timing_scope": {"wall_us": "steady-clock elapsed time on host, including scheduling noise",
                               "process_cpu_us": "std::clock process CPU time for the single-thread benchmark"},
              "gif_scope": "24 deterministic ticks 17+12*n; 120ms preview duration is illustrative, not a measured cadence",
              "frames": records, "timings": {}}
    for argument in args.timing:
        label, filename = argument.split("=", 1)
        if not label or any(c not in "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_" for c in label):
            raise ValueError("Unsafe timing label")
        path = Path(filename)
        report["timings"][label] = timing_report(path)
        shutil.copyfile(path, args.output / f"{label}.csv")
    (args.output / "block2-evidence.json").write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps({"frames": len(records), "timing_sets": list(report["timings"]), "output": str(args.output)}))


if __name__ == "__main__":
    main()
