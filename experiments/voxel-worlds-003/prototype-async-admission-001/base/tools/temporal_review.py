#!/usr/bin/env python3
"""Inspect actual gallery sequences without treating visual statistics as taste."""
from __future__ import annotations
import argparse
import csv
import hashlib
import json
import math
from pathlib import Path
from PIL import Image, ImageChops, ImageDraw, ImageFont


def difference(previous: Image.Image, current: Image.Image) -> dict:
    delta = ImageChops.difference(previous, current)
    histogram = delta.histogram()
    values = [sum(histogram[channel*256+value] for channel in range(3)) for value in range(256)]
    channels = current.width * current.height * 3
    maximum = max(value for value, count in enumerate(values) if count)
    r, g, b = delta.split()
    changed = ImageChops.lighter(ImageChops.lighter(r, g), b).histogram()
    return {"rgb_mean_absolute_change": sum(value*count for value,count in enumerate(values))/channels,
            "rgb_rms_change": math.sqrt(sum(value*value*count for value,count in enumerate(values))/channels),
            "maximum_channel_change": maximum,
            "changed_pixel_fraction": 1-changed[0]/(current.width*current.height)}


def review(gallery: Path, output: Path) -> dict:
    manifest = json.loads((gallery/"manifest.json").read_text(encoding="utf-8"))
    output.mkdir(parents=True, exist_ok=True)
    observations, summaries, strips = [], [], []
    for animation in manifest["animations"]:
        path = (gallery/animation["file"]).resolve()
        if not path.is_relative_to(gallery.resolve()): raise ValueError("Invalid gallery animation path")
        if hashlib.sha256(path.read_bytes()).hexdigest() != animation["sha256"]:
            raise ValueError("Animation differs from gallery manifest")
        # Reconstruct original chronological samples, including duplicates that
        # the lossless encoder combined. A stored RGB digest identifies pixels,
        # not a lossy palette or an animation loop boundary.
        unique = {}
        with Image.open(path) as animated:
            for index in range(animated.n_frames):
                animated.seek(index)
                frame = animated.convert("RGB")
                unique[hashlib.sha256(frame.tobytes()).hexdigest()] = frame
        frames = [unique[digest] for digest in animation["frame_rgb_sha256"]]
        if len(frames) != animation["frames_generated"] or len(frames) < 2:
            raise ValueError("Missing chronological source frames")
        if any(frame.size != (320,240) for frame in frames):
            raise ValueError("Unexpected renderer dimensions")
        rows = []
        for index in range(1,len(frames)):
            row = {"scene":animation["scene"],"sample":index,
                   "model_steps_since_previous":animation["simulation_stride"],
                   **difference(frames[index-1],frames[index])}
            rows.append(row)
        observations.extend(rows)
        summary = {"scene":animation["scene"],"source_samples":len(frames),
                   "successive_pairs":len(rows),
                   "unchanged_pairs":sum(row["changed_pixel_fraction"] == 0 for row in rows),
                   "mean_rgb_absolute_change":sum(row["rgb_mean_absolute_change"] for row in rows)/len(rows),
                   "max_rgb_absolute_change":max(row["rgb_mean_absolute_change"] for row in rows),
                   "max_changed_pixel_fraction":max(row["changed_pixel_fraction"] for row in rows),
                   "max_channel_change":max(row["maximum_channel_change"] for row in rows)}
        summaries.append(summary)
        selected = [round(index*(len(frames)-1)/4) for index in range(5)]
        strips.append((animation["scene"], selected, [frames[index] for index in selected]))
    sheet = Image.new("RGB",(860,70+len(strips)*158),"#080d17")
    draw=ImageDraw.Draw(sheet)
    try:
        font=ImageFont.truetype("DejaVuSans.ttf",15)
        small=ImageFont.truetype("DejaVuSans.ttf",12)
    except OSError:
        font=small=ImageFont.load_default()
    draw.text((16,12),"CYD-VISI0NS / chronological native sequence review",font=font,fill="#a5f2d5")
    draw.text((16,37),"Five samples per scene; nearest-neighbour half-size thumbnails. No loop-back pair is measured.",font=small,fill="#9cb1c4")
    for row,(scene,indices,frames) in enumerate(strips):
        y=70+row*158
        draw.text((16,y),scene.upper(),font=font,fill="#e5f2f5")
        for col,(index,frame) in enumerate(zip(indices,frames)):
            x=16+col*168
            sheet.paste(frame.resize((160,120),Image.Resampling.NEAREST),(x,y+24))
            draw.text((x+4,y+124),str(index),font=small,fill="#ffffff",stroke_width=1,stroke_fill="#000000")
    sheet_path=output/"chronological-contact-sheet.png"
    sheet.save(sheet_path)
    with (output/"successive-frames.csv").open("w",newline="",encoding="utf-8") as stream:
        if observations:
            writer=csv.DictWriter(stream,fieldnames=list(observations[0]))
            writer.writeheader();writer.writerows(observations)
    result={"schema":1,"evidence":"native-rendered-sequence-observations",
            "source":manifest["source"],"source_dirty":manifest["source_dirty"],
            "physical_qualification":"NOT-RUN","scenes":summaries,
            "review_image":sheet_path.name,"review_image_sha256":hashlib.sha256(sheet_path.read_bytes()).hexdigest(),
            "scope":["All chronological pairs of the gallery's first-preset sequences; sampled motion, not every model step.",
                     "Statistics operate on gamma-encoded 8-bit RGB expanded from RGB565; they are not photometric luminance.",
                     "The jump from a clip's end back to its start is deliberately excluded.",
                     "High or low frame differences can both be intentional; these observations do not certify aesthetics, flicker freedom, target cadence or physical panel quality."]}
    (output/"temporal-review.json").write_text(json.dumps(result,indent=2)+"\n",encoding="utf-8")
    return result


def main() -> None:
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--gallery",type=Path,required=True)
    parser.add_argument("--out",type=Path,required=True)
    args=parser.parse_args()
    result=review(args.gallery.resolve(),args.out.resolve())
    print(json.dumps({"scenes":len(result["scenes"]),"chronological_pairs":sum(s["successive_pairs"] for s in result["scenes"]),
                      "source":result["source"],"physical_qualification":"NOT-RUN"}))


if __name__ == "__main__": main()
