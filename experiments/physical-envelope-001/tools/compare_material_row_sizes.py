"""Compare complete all-material physical reports at rows 4, 8, and 16."""
import argparse
import json
from pathlib import Path
import statistics


def load(path: Path, expected_rows: int) -> dict:
    summary = json.loads((path / "summary.json").read_text(encoding="utf-8"))
    context_line = summary["context"]
    context = dict(cell.split("=", 1) for cell in context_line.split(",")[1:])
    if int(context["rows"]) != expected_rows:
        raise ValueError(f"{path}: expected row count {expected_rows}, got {context['rows']}")
    return summary


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--row4", type=Path, required=True)
    parser.add_argument("--row8", type=Path, required=True)
    parser.add_argument("--row16", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    summaries = {4: load(args.row4, 4), 8: load(args.row8, 8), 16: load(args.row16, 16)}
    firmware = {item["firmware_sha256"] for item in summaries.values()}
    source = {item["provenance"].split("source_digest=", 1)[1].split(",", 1)[0]
              for item in summaries.values()}
    effects = [entry["effect"] for entry in summaries[4]["effects"]]
    if len(firmware) != 1 or len(source) != 1:
        raise ValueError("Row reports must use the exact same firmware and source digest")
    if any([entry["effect"] for entry in item["effects"]] != effects
           for item in summaries.values()):
        raise ValueError("Effect set/order differs between row reports")

    metrics = {row: {entry["effect"]: entry for entry in item["effects"]}
               for row, item in summaries.items()}
    row_summary = {}
    for row, values in metrics.items():
        frame_medians = [values[name]["total"]["median_us"] for name in effects]
        frame_p95s = [values[name]["total"]["p95_us"] for name in effects]
        interval_medians = [values[name]["interval"]["median_us"] for name in effects]
        slowest = max(effects, key=lambda name: values[name]["total"]["median_us"])
        row_summary[str(row)] = {
            "effects": len(effects),
            "across_effects_median_full_frame_us": int(statistics.median(frame_medians)),
            "across_effects_mean_full_frame_us": round(statistics.mean(frame_medians), 1),
            "across_effects_median_full_frame_p95_us": int(statistics.median(frame_p95s)),
            "worst_effect_full_frame_p95_us": max(frame_p95s),
            "slowest_effect": slowest,
            "slowest_full_frame_median_us": values[slowest]["total"]["median_us"],
            "slowest_full_frame_p95_us": values[slowest]["total"]["p95_us"],
            "slowest_completion_interval_median_us": values[slowest]["interval"]["median_us"],
            "across_effects_median_completion_interval_us": int(statistics.median(interval_medians)),
        }
    fastest_row = min((4, 8, 16), key=lambda row: row_summary[str(row)]["across_effects_median_full_frame_us"])
    fastest = row_summary[str(fastest_row)]["across_effects_median_full_frame_us"]
    for row in (4, 8, 16):
        value = row_summary[str(row)]["across_effects_median_full_frame_us"]
        row_summary[str(row)]["median_full_frame_delta_vs_fastest_percent"] = round(
            (value - fastest) * 100 / fastest, 3)

    output = args.output if args.output.is_absolute() else Path.cwd() / args.output
    output.mkdir(parents=True, exist_ok=False)
    report = {
        "classification": "Matched O3 physical COM28 material frame cohorts; completion interval includes 1ms yield and is not optical FPS.",
        "firmware_sha256": next(iter(firmware)),
        "source_digest": next(iter(source)),
        "effects": effects,
        "rows": row_summary,
        "per_effect": {
            name: {
                str(row): {
                    "prepare_median_us": metrics[row][name]["prepare"]["median_us"],
                    "raster_median_us": metrics[row][name]["raster"]["median_us"],
                    "submit_wait_median_us": metrics[row][name]["submit_wait"]["median_us"],
                    "full_frame_median_us": metrics[row][name]["total"]["median_us"],
                    "full_frame_p95_us": metrics[row][name]["total"]["p95_us"],
                    "completion_interval_median_us": metrics[row][name]["interval"]["median_us"],
                    "interval_reciprocal_hz": metrics[row][name]["completion_interval_hz_equivalent"],
                } for row in (4, 8, 16)
            } for name in effects
        },
    }
    (output / "summary.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    lines = [
        "# Matched DMA tile row-size sweep", "",
        f"O3 firmware SHA-256 `{report['firmware_sha256']}`; source digest `{report['source_digest']}`.",
        "All three cohorts use the same image, mode 0, the same 26 effects, and 3×40 timed frames.",
        "Completion interval includes a 1 ms yield and is not optical panel refresh.", "",
        "| Tile rows | Median of 26 effect frame p50s (µs) | Mean of effect p50s (µs) | Median of effect p95s (µs) | Slowest effect p50 / p95 (µs) | Median completion interval (µs) | Delta vs fastest |",
        "| ---: | ---: | ---: | ---: | --- | ---: | ---: |",
    ]
    for row in (4, 8, 16):
        item = row_summary[str(row)]
        lines.append(f"| {row} | {item['across_effects_median_full_frame_us']:,} | "
                     f"{item['across_effects_mean_full_frame_us']:,.1f} | "
                     f"{item['across_effects_median_full_frame_p95_us']:,} | {item['slowest_effect']} "
                     f"{item['slowest_full_frame_median_us']:,} / {item['slowest_full_frame_p95_us']:,} | "
                     f"{item['across_effects_median_completion_interval_us']:,} | "
                     f"{item['median_full_frame_delta_vs_fastest_percent']:+.3f}% |")
    lines += ["", "Full per-effect phase medians and p95 full-frame times are in `summary.json`.",
              "The broad material set has equal effect weighting here; production selection should also consider target scenes and heap/timing tail margin.", ""]
    (output / "README.md").write_text("\n".join(lines), encoding="utf-8")
    print(output / "README.md")


if __name__ == "__main__":
    main()
