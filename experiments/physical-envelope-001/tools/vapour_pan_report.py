"""Validate and summarize physical fullscreen smoke/steam pan A/B captures."""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
from pathlib import Path


SCENES = ("smoke", "steam")
VARIANTS = ("pan", "fixed")
METRICS = ("prepare_us", "raster_us", "submit_wait_us", "full_frame_us",
           "completion_interval_us")


def percentile(values: list[int], pct: int) -> int:
    ordered = sorted(values)
    return ordered[max(1, (pct * len(ordered) + 99) // 100) - 1]


def summarize(values: list[int]) -> dict[str, int | float]:
    return {"samples": len(values), "min_us": min(values),
            "median_us": percentile(values, 50),
            "p95_us": percentile(values, 95), "max_us": max(values)}


def load_capture(root: Path) -> tuple[dict, list[dict[str, str]]]:
    receipt = json.loads((root / "receipt.json").read_text(encoding="utf-8"))
    raw = (root / "serial-rx.bin").read_bytes()
    if (receipt.get("status") != "complete"
            or "VAPOURPAN" not in receipt.get("completed", [])
            or hashlib.sha256(raw).hexdigest() != receipt.get("serial_rx_sha256")):
        raise ValueError("Capture is incomplete, changed, or lacks VAPOURPAN")
    lines = raw.decode("ascii", errors="replace").splitlines()
    contexts = [line for line in lines if line.startswith("VAPOURPAN_CONTEXT,")]
    heaps = [line for line in lines if line.startswith("VAPOURPAN_HEAP,")]
    if len(contexts) != 1 or len(heaps) != 1:
        raise ValueError("Capture must contain one context and heap record")
    context = dict(cell.split("=", 1) for cell in contexts[0].split(",")[1:])
    if any(context.get(key) != value for key, value in {
            "width": "240", "height": "320", "samples": "40",
            "repetitions": "3", "scenes": "smoke|steam",
            "variants": "pan|fixed", "output": "native_rgb565",
            "layout": "native_portrait", "order": "alternating_per_repetition"}.items()):
        raise ValueError("Unexpected VAPOURPAN timing context")
    heap = dict(cell.split("=", 1) for cell in heaps[0].split(",")[1:])
    if (heap.get("integrity") != "1" or int(heap["largest"]) > int(heap["free"])):
        raise ValueError("Heap integrity/accounting failed")
    samples: list[dict[str, str]] = []
    seen: set[tuple[str, str, int, int]] = set()
    for line in lines:
        if not line.startswith("VAPOURPAN_SAMPLE,"):
            continue
        fields = dict(cell.split("=", 1) for cell in line.split(",")[1:])
        key = (fields.get("scene", ""), fields.get("variant", ""),
               int(fields.get("rep", "-1")), int(fields.get("sample", "-1")))
        if (key[0] not in SCENES or key[1] not in VARIANTS
                or key[2] not in range(3) or key[3] not in range(40)
                or key in seen):
            raise ValueError("Invalid or duplicate VAPOURPAN sample key")
        seen.add(key)
        for metric in METRICS:
            value = int(fields[metric])
            if value < 0:
                raise ValueError("Negative VAPOURPAN timing")
        if int(fields["full_frame_us"]) > int(fields["completion_interval_us"]):
            raise ValueError("Completion interval is shorter than full-frame work")
        samples.append(fields)
    if len(seen) != 2 * 2 * 3 * 40:
        raise ValueError(f"Expected 480 distinct samples, received {len(seen)}")
    return {"receipt": receipt, "raw_sha256": hashlib.sha256(raw).hexdigest(),
            "identity": receipt.get("identity", ""),
            "provenance": receipt.get("provenance", ""),
            "context": context, "heap": heap}, samples


def build_report(capture_path: Path) -> dict:
    source, samples = load_capture(capture_path)
    results: dict[str, dict[str, dict[str, int | float]]] = {}
    for scene in SCENES:
        results[scene] = {}
        for variant in VARIANTS:
            records = [row for row in samples
                       if row["scene"] == scene and row["variant"] == variant]
            metrics: dict[str, dict[str, int | float]] = {}
            for metric in METRICS:
                values = [int(row[metric]) for row in records]
                metrics[metric.removesuffix("_us")] = summarize(values)
            interval = int(metrics["completion_interval"]["median_us"])
            metrics["completion_interval"]["reciprocal_hz"] = round(1_000_000 / interval, 3)
            results[scene][variant] = metrics
    deltas = {}
    for scene in SCENES:
        deltas[scene] = {}
        for metric in ("prepare", "raster", "full_frame", "completion_interval"):
            pan = int(results[scene]["pan"][metric]["median_us"])
            fixed = int(results[scene]["fixed"][metric]["median_us"])
            deltas[scene][metric] = {"us_saved": pan - fixed,
                                     "fixed_field_percent_faster": round((pan - fixed) * 100 / pan, 3)}
    return {"schema": 1,
            "classification": "Physical COM28 fullscreen portrait O3 comparison; completion intervals include the explicit 1 ms between-frame yield and are not optical refresh.",
            "capture": str(capture_path.resolve()),
            "firmware_sha256": source["receipt"]["firmware_sha256"],
            "serial_rx_sha256": source["raw_sha256"],
            "identity": source["identity"], "provenance": source["provenance"],
            "context": source["context"], "heap": source["heap"],
            "timing_scope": {
                "pan": "full 240x320 RGB565 field regenerated at changing ticks, then color/particle work and the same row-tile LCD path",
                "fixed": "camera and base field stay anchored while a bounded two-axis Q8 domain warp deforms the cached field in place; isolated soot/glint particles are disabled; field prepared once after warmup; same broad color and LCD path",
                "completion_interval": "includes full render-through-DMA completion plus explicit 1 ms delay; reciprocal is a service-rate indicator, not optical panel cadence",
                "ordering": "scrolling and fixed cohorts alternate order by repetition; warmup is excluded; 120 timed frames per scene and variant"
            },
            "results": results, "fixed_delta_vs_pan": deltas}


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    report = build_report(args.capture)
    _, samples = load_capture(args.capture)
    output = args.output if args.output.is_absolute() else Path.cwd() / args.output
    output.mkdir(parents=True, exist_ok=False)
    (output / "summary.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    with (output / "samples.csv").open("w", newline="", encoding="utf-8") as stream:
        fields = ("scene", "variant", "rep", "sample", *METRICS)
        writer = csv.DictWriter(stream, fieldnames=fields)
        writer.writeheader()
        writer.writerows({key: row[key] for key in fields} for row in samples)
    rows = []
    for scene in SCENES:
        for metric in ("prepare", "raster", "submit_wait", "full_frame", "completion_interval"):
            pan = report["results"][scene]["pan"][metric]
            fixed = report["results"][scene]["fixed"][metric]
            delta = report["fixed_delta_vs_pan"][scene].get(metric, {})
            rows.append(f"| {scene} | {metric.replace('_', ' ')} | {pan['median_us']:,} / {pan['p95_us']:,} | "
                        f"{fixed['median_us']:,} / {fixed['p95_us']:,} | "
                        f"{delta.get('fixed_field_percent_faster', 0):+.2f}% |")
    readme = f'''# Fullscreen smoke/steam moving versus fixed field A/B

Physical COM28 O3 capture, firmware SHA-256 `{report['firmware_sha256']}`.<br>
Serial evidence SHA-256 `{report['serial_rx_sha256']}`.<br>
{report['identity']}<br>
{report['provenance']}

Both variants render native 240×320 RGB565 fullscreen portrait frames through
row-{report['context'].get('rows')} ping-pong DMA tiles. The fixed-camera variant
keeps the base field anchored and deforms its coordinates in place with a
bounded two-axis Q8 domain warp. It suppresses isolated soot/glint particles
and keeps the broad palette, pixel count and display path. The cached base field
is prepared once after warmup; the moving variant rebuilds the field at each
changing tick. Three repetitions of 40 timed frames per scene and variant were
collected with alternating cohort order.

| Scene | Phase | Moving median / p95 (µs) | Fixed-camera swirl median / p95 (µs) | Fixed-camera swirl change |
| --- | --- | ---: | ---: | ---: |
{chr(10).join(rows)}

The completion interval includes the explicit 1 ms yield; reciprocal throughput
is only a relative completed-frame service-rate indicator, not LCD scanout.
Exact samples, build identity, source digest, and heap status are retained in
`summary.json` and `samples.csv`. Review the accompanying LCD GRAM snapshots and
live audition before choosing the fixed-field treatment for the visual default.
'''
    (output / "README.md").write_text(readme, encoding="utf-8")
    print(output / "README.md")


if __name__ == "__main__":
    main()
