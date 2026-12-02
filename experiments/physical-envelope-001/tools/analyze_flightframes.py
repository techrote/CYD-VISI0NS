#!/usr/bin/env python3
"""Summarize raw FLIGHTFRAMES UART records from a capture.py evidence folder."""

import argparse
import json
import math
from pathlib import Path


TAGS = ("DVT", "DVR", "DVW", "DVI")
LABELS = {
    "DVT": "full frame pipeline",
    "DVR": "raster computation",
    "DVW": "DMA submit and completion wait",
    "DVI": "completion-to-completion interval (includes 1 ms delay)",
}


def percentile(values, fraction):
    ordered = sorted(values)
    return ordered[max(0, math.ceil(fraction * len(ordered)) - 1)]


def stats(values):
    return {
        "n": len(values),
        "min_us": min(values),
        "median_us": percentile(values, 0.5),
        "mean_us": sum(values) / len(values),
        "p95_us": percentile(values, 0.95),
        "max_us": max(values),
    }


def parse_capture(capture_dir):
    source = capture_dir / "events.jsonl"
    if not source.is_file():
        raise FileNotFoundError(f"missing raw event log: {source}")
    by_scene_tag = {}
    by_rep = {}
    heap = None
    context = None
    for line_number, raw in enumerate(source.read_text(encoding="utf-8").splitlines(), 1):
        if not raw.strip():
            continue
        event = json.loads(raw)
        rx = event.get("rx", "")
        if rx.startswith("FLIGHT_CONTEXT,"):
            context = rx
        if rx.startswith("FLIGHT_HEAP,"):
            heap = dict(item.split("=", 1) for item in rx.split(",")[1:] if "=" in item)
        tag = rx.split(",", 1)[0]
        if tag not in TAGS:
            continue
        fields = rx.split(",")
        if len(fields) < 7:
            raise ValueError(f"malformed {tag} record at line {line_number}")
        _, scene, _a, _b, rep_text, count_text, *sample_text = fields
        rep, count = int(rep_text), int(count_text)
        samples = [int(value) for value in sample_text]
        if len(samples) != count or not samples:
            raise ValueError(f"{tag} record at line {line_number}: expected {count} values, got {len(samples)}")
        by_scene_tag.setdefault((scene, tag), []).extend(samples)
        by_rep.setdefault((scene, tag, rep), []).extend(samples)

    scenes = sorted({scene for scene, _tag in by_scene_tag})
    if not scenes:
        raise ValueError("no DVT/DVR/DVW/DVI records found")
    output = {"capture": str(capture_dir), "context": context, "heap": heap, "scenes": {}}
    for scene in scenes:
        scene_out = {"metrics": {}, "repetitions": {}}
        for tag in TAGS:
            values = by_scene_tag.get((scene, tag), [])
            if values:
                scene_out["metrics"][tag] = stats(values)
            reps = {}
            for key in sorted(k[2] for k in by_rep if k[0] == scene and k[1] == tag):
                reps[str(key)] = stats(by_rep[(scene, tag, key)])
            if reps:
                scene_out["repetitions"][tag] = reps
        total = scene_out["metrics"].get("DVT", {}).get("median_us")
        raster = scene_out["metrics"].get("DVR", {}).get("median_us")
        wait = scene_out["metrics"].get("DVW", {}).get("median_us")
        interval = scene_out["metrics"].get("DVI", {}).get("median_us")
        scene_out["median_frame_fps_from_interval"] = (1_000_000 / interval) if interval else None
        scene_out["median_render_share"] = (raster / total) if raster and total else None
        scene_out["median_submit_wait_share"] = (wait / total) if wait and total else None
        output["scenes"][scene] = scene_out
    return output


def markdown(result):
    lines = [
        "# CYD flight-frame timing summary",
        "",
        f"Raw UART evidence: `{result['capture']}/events.jsonl`.",
        "",
        "Rates use the median completion interval. The interval includes the benchmark's 1 ms delay; it is not an uncapped render-loop FPS. Raster and DMA columns are median microseconds per frame.",
        "",
        "| Scene | Interval FPS | Frame pipeline p50 / p95 (ms) | Raster p50 (ms) | DMA submit/wait p50 (ms) | Raster share | DMA wait share |",
        "|---|---:|---:|---:|---:|---:|---:|",
    ]
    for scene, data in result["scenes"].items():
        metric = data["metrics"]
        total = metric.get("DVT", {})
        interval_fps = data.get("median_frame_fps_from_interval")
        render_share = data.get("median_render_share")
        wait_share = data.get("median_submit_wait_share")
        lines.append(
            f"| {scene} | {interval_fps:.2f} | "
            f"{total.get('median_us', 0)/1000:.2f} / {total.get('p95_us', 0)/1000:.2f} | "
            f"{metric.get('DVR', {}).get('median_us', 0)/1000:.2f} | "
            f"{metric.get('DVW', {}).get('median_us', 0)/1000:.2f} | "
            f"{render_share:.1%} | {wait_share:.1%} |"
        )
    lines += ["", "## Metric definitions", ""]
    for tag in TAGS:
        lines.append(f"- `{tag}`: {LABELS[tag]}.")
    if result.get("heap"):
        lines += ["", "## Heap check", "", "```text", json.dumps(result["heap"], indent=2), "```"]
    lines.append("")
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path, help="capture.py evidence folder")
    parser.add_argument("--json", type=Path, help="summary JSON path (default: capture/flightframes-summary.json)")
    parser.add_argument("--markdown", type=Path, help="Markdown path (default: capture/flightframes-summary.md)")
    args = parser.parse_args()
    result = parse_capture(args.capture)
    json_path = args.json or args.capture / "flightframes-summary.json"
    markdown_path = args.markdown or args.capture / "flightframes-summary.md"
    json_path.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    markdown_path.write_text(markdown(result), encoding="utf-8")
    print(markdown(result), end="")


if __name__ == "__main__":
    main()
