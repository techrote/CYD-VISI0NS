"""Validate and summarize physical one-stream/two-stream portrait steam A/B data."""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import capture


TAGS = {
    "one_stream": {"S1P": "prepare", "S1R": "raster", "S1W": "submit_wait",
                   "S1T": "full_frame", "S1I": "completion_interval"},
    "two_streams": {"S2P": "prepare", "S2R": "raster", "S2W": "submit_wait",
                    "S2T": "full_frame", "S2I": "completion_interval"},
}


def percentile(values: list[int], pct: int) -> int:
    ordered = sorted(values)
    return ordered[max(1, (pct * len(ordered) + 99) // 100) - 1]


def summarize(values: list[int]) -> dict[str, int | float]:
    return {"samples": len(values), "min_us": min(values),
            "median_us": percentile(values, 50), "p95_us": percentile(values, 95),
            "p99_us": percentile(values, 99), "max_us": max(values)}


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    receipt_path = args.capture / "receipt.json"
    raw_path = args.capture / "serial-rx.bin"
    receipt = json.loads(receipt_path.read_text(encoding="utf-8"))
    raw = raw_path.read_bytes()
    if (receipt.get("status") != "complete"
            or hashlib.sha256(raw).hexdigest() != receipt.get("serial_rx_sha256")
            or "STEAMAB" not in receipt.get("completed", [])):
        raise ValueError("Capture is incomplete, changed, or lacks STEAMAB")
    lines = raw.decode("utf-8", errors="replace").splitlines()
    capture.validate_material_records("STEAMAB", lines)
    context = next(line for line in lines if line.startswith("STEAMAB_CONTEXT,"))
    context_fields = dict(item.split("=", 1) for item in context.split(",")[1:])

    records: dict[str, dict[tuple[str, ...], list[int]]] = {
        tag: {} for mapping in TAGS.values() for tag in mapping
    }
    for line in lines:
        parsed = capture.raw_record(line)
        if parsed and parsed[0] in records:
            tag, key, values = parsed
            records[tag][key] = values

    summary: dict[str, dict[str, dict[str, int | float]]] = {}
    raw_rows: list[dict[str, int | str]] = []
    for variant, mapping in TAGS.items():
        summary[variant] = {}
        for tag, metric in mapping.items():
            pooled: list[int] = []
            rep_values: dict[str, list[int]] = {}
            for rep in range(3):
                key = ("steam-one" if variant == "one_stream" else "steam-two",
                       "0", "0", str(rep))
                values = records[tag][key]
                pooled.extend(values)
                rep_values[str(rep)] = values
                raw_rows.extend({"variant": variant, "metric": metric,
                                 "repetition": rep, "sample": sample,
                                 "microseconds": value}
                                for sample, value in enumerate(values))
            result = summarize(pooled)
            result["repetitions"] = {
                rep: summarize(values) for rep, values in rep_values.items()
            }
            if metric == "completion_interval":
                result["interval_reciprocal_hz"] = round(1_000_000 / result["median_us"], 3)
            summary[variant][metric] = result

    one = summary["one_stream"]
    two = summary["two_streams"]
    delta: dict[str, dict[str, float]] = {}
    for metric in ("raster", "full_frame", "completion_interval"):
        one_median = float(one[metric]["median_us"])
        two_median = float(two[metric]["median_us"])
        delta[metric] = {
            "one_stream_us_saved": two_median - one_median,
            "one_stream_percent_faster": (two_median - one_median) * 100.0 / two_median,
            "two_streams_over_one_stream_ratio": two_median / one_median,
        }

    out = args.output if args.output.is_absolute() else Path.cwd() / args.output
    out.mkdir(parents=True, exist_ok=False)
    report = {
        "schema": 1,
        "classification": "Physical COM28 portrait LCD full-frame comparison; completion interval includes between-frame yield and is not optical panel cadence.",
        "capture": str(args.capture.resolve()),
        "firmware_sha256": receipt["firmware_sha256"],
        "serial_rx_sha256": hashlib.sha256(raw).hexdigest(),
        "identity": receipt.get("identity", ""),
        "provenance": receipt.get("provenance", ""),
        "context": context_fields,
        "timing_scope": {
            "prepare": "rebuild same portrait vapour field on every timed frame; ticks differ to prevent cache reuse",
            "raster": "CPU paint all 240x320 RGB565 pixels into the same row-4 ping-pong tiles; only the second steam envelope is skipped in one-stream mode",
            "submit_wait": "same full-frame DMA submit and drain path in both variants",
            "full_frame": "prepare plus CPU raster and DMA transfer/drain",
            "completion_interval": "includes explicit 1ms yield; reciprocal is a relative service-rate indicator, not measured panel refresh",
            "ordering": "one/two ordering alternates per measured pair; 120 full frames per variant, pooled from 3 repetitions",
        },
        "variants": summary,
        "one_stream_delta_vs_two_streams": delta,
        "heap": next(line for line in lines if line.startswith("STEAMAB_HEAP,")),
    }
    (out / "summary.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    with (out / "samples.csv").open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=("variant", "metric", "repetition", "sample", "microseconds"))
        writer.writeheader()
        writer.writerows(raw_rows)

    rows = []
    for metric in ("prepare", "raster", "submit_wait", "full_frame", "completion_interval"):
        one_m = one[metric]
        two_m = two[metric]
        rows.append(f"| {metric.replace('_', ' ')} | {one_m['median_us']:,} / {one_m['p95_us']:,} | "
                    f"{two_m['median_us']:,} / {two_m['p95_us']:,} | "
                    f"{delta.get(metric, {}).get('one_stream_percent_faster', 0):+.2f}% | "
                    f"{one_m.get('interval_reciprocal_hz', '—')} / {two_m.get('interval_reciprocal_hz', '—')} |")
    readme = f'''# Portrait steam stream-count A/B

Physical COM28 capture, firmware SHA-256 `{receipt['firmware_sha256']}`.<br>
Serial evidence SHA-256 `{report['serial_rx_sha256']}`.<br>
{report['identity']}<br>
{report['provenance']}

Both variants rendered the same 240×320 RGB565 steam field through row-4 DMA
tiles. The single-stream variant removes the second plume envelope test while
keeping the field, palette, color/glint work, pixel count, tile schedule, and LCD
transfer path. The benchmark alternates execution order and rebuilds the same
field per sample with changing ticks. Results pool 120 timed frames per mode.

| Phase | One stream median / p95 (µs) | Two streams median / p95 (µs) | One-stream change vs two | Interval reciprocal Hz, one / two |
| --- | ---: | ---: | ---: | ---: |
{chr(10).join(rows)}

The interval reciprocal includes the 1 ms scheduling yield. Treat it as a
relative completed-frame service-rate estimate, not measured optical refresh.
`prepare` should remain similar; the gain should primarily appear in `raster`.
Heap integrity and the complete raw sample series are retained in
`summary.json` and `samples.csv`. Visual acceptability requires the paired LCD
captures and owner review; this report alone does not choose a new default.
'''
    (out / "README.md").write_text(readme, encoding="utf-8")
    print(out / "README.md")


if __name__ == "__main__":
    main()
