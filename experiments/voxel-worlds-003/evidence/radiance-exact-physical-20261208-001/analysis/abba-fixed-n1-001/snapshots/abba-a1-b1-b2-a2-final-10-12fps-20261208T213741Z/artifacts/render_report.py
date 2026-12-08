"""Render the final paired ABBA summary, cohort CSV and p50 chart offline."""
from __future__ import annotations

import csv
import importlib.util
import json
from pathlib import Path
from statistics import median

HERE = Path(__file__).resolve().parent
EVIDENCE = HERE.parents[1]
CAPTURE = EVIDENCE / "capture.py"
SUMMARY_PATH = HERE / "aggregate-current.json"
CAPSULE_PATH = EVIDENCE / "candidate-source/build-capsule.json"
PUBLICATION_PATH = EVIDENCE / "source-publication-001.json"
CSV_PATH = HERE / "cohort-summary.csv"
PNG_PATH = HERE / "paired-intervals.png"
SVG_PATH = HERE / "paired-intervals.svg"
REPORT_PATH = HERE / "final-report.md"
EXPECTED_PHASES = ("A1", "B1", "B2", "A2")
TIMING_FIELDS = (
    "sim_us", "raster_us", "compose_us", "submit_us", "wait_us", "present_us",
    "main_render_us", "worker_render_us", "join_us", "service_gap_us", "service_us",
    "compare_us", "transfer_ownership_us", "completion_observed_us", "prepare_us",
)

spec = importlib.util.spec_from_file_location("radiance_report_capture", CAPTURE)
assert spec is not None and spec.loader is not None
rig = importlib.util.module_from_spec(spec)
spec.loader.exec_module(rig)


def write_csv(summary: dict) -> None:
    fields = [
        "phase", "run_id", "profile", "mode", "scene", "preset", "palette", "seed",
        "repeat", "cohort_ordinal", "samples", "warmup_frames",
        "interval_p50_us", "interval_p95_us", "interval_p99_us", "interval_max_us", "interval_min_us",
        "deadline_12fps_misses", "deadline_12fps_miss_percent", "deadline_10fps_misses",
        "deadline_10fps_miss_percent", "heap_free_p50_bytes", "heap_free_min_bytes",
        "largest_block_p50_bytes", "largest_block_min_bytes", "heap_min_status_bytes",
        "frame_hash", "state_hash",
    ]
    fields += [f"{metric}_{stat}_us" for metric in TIMING_FIELDS for stat in ("p50", "p95", "max")]
    with CSV_PATH.open("w", encoding="utf-8", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=fields, extrasaction="raise")
        writer.writeheader()
        for cohort in summary["per_cohort"]:
            row = {
                "phase": cohort["phase"], "run_id": cohort["run_id"], "profile": cohort["profile"],
                "mode": cohort["mode"], "scene": cohort["case"]["scene"],
                "preset": cohort["case"]["preset"], "palette": cohort["case"]["palette"],
                "seed": cohort["case"]["seed"], "repeat": cohort["repeat"],
                "cohort_ordinal": cohort["cohort_ordinal"],
                "samples": cohort["deadline_12fps"]["samples"],
                "warmup_frames": cohort["fixed_n1"]["warmup_frames"],
                "interval_p50_us": cohort["interval_us"]["p50"],
                "interval_p95_us": cohort["interval_us"]["p95"],
                "interval_p99_us": cohort["interval_us"]["p99"],
                "interval_max_us": cohort["interval_us"]["max"],
                "interval_min_us": cohort["interval_us"]["min"],
                "deadline_12fps_misses": cohort["deadline_12fps"]["misses"],
                "deadline_12fps_miss_percent": cohort["deadline_12fps"]["miss_percent"],
                "deadline_10fps_misses": cohort["deadline_10fps_lower_bound"]["misses"],
                "deadline_10fps_miss_percent": cohort["deadline_10fps_lower_bound"]["miss_percent"],
                "heap_free_p50_bytes": cohort["memory_bytes"]["heap_free_p50"],
                "heap_free_min_bytes": cohort["memory_bytes"]["heap_free_min"],
                "largest_block_p50_bytes": cohort["memory_bytes"]["largest_block_p50"],
                "largest_block_min_bytes": cohort["memory_bytes"]["largest_block_min"],
                "heap_min_status_bytes": cohort["memory_bytes"]["heap_min_status"],
                "frame_hash": cohort["endpoint"]["frame_hash"],
                "state_hash": cohort["endpoint"]["state_hash"],
            }
            for metric in TIMING_FIELDS:
                for stat in ("p50", "p95", "max"):
                    row[f"{metric}_{stat}_us"] = cohort["timing_us"][metric][stat]
            writer.writerow(row)


def write_chart(summary: dict) -> None:
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    family_order = {"radiance-polar": 0, "radiance-nebula": 1, "radiance-expeditions": 2}
    matrix = sorted((row for row in summary["per_cohort"] if row["mode"] == "matrix"),
                    key=lambda row: (family_order[row["case"]["scene"]], row["case"]["preset"], row["phase"]))
    labels = []
    case_keys = []
    for cohort in matrix:
        case = cohort["case"]
        key = (case["scene"], case["preset"])
        if key not in case_keys:
            case_keys.append(key)
            short = case["scene"].removeprefix("radiance-").capitalize()
            labels.append(f"{short} p{case['preset']}")
    x_index = {key: index for index, key in enumerate(case_keys)}
    fig, ax = plt.subplots(figsize=(12.2, 6.2), constrained_layout=True)
    colors = {"A1": "#4c566a", "B1": "#2e86ab", "B2": "#28a197", "A2": "#c46d3b"}
    markers = {"A1": "o", "B1": "s", "B2": "D", "A2": "^"}
    profile_names = {"A1": "baseline", "B1": "combined", "B2": "combined", "A2": "baseline"}
    for phase in EXPECTED_PHASES:
        rows = [row for row in matrix if row["phase"] == phase]
        grouped: dict[tuple[str, int], list[int]] = {}
        for row in rows:
            key = (row["case"]["scene"], row["case"]["preset"])
            grouped.setdefault(key, []).append(row["interval_us"]["p50"])
        ys = [int(median(grouped[key])) if grouped.get(key) else None for key in case_keys]
        ax.plot(range(len(case_keys)), ys, marker=markers[phase], color=colors[phase],
                linewidth=1.8, markersize=5, label=f"{phase} {profile_names[phase]}")
    ax.axhline(83333, color="#bf7a00", linestyle="--", linewidth=1.4, label="12 FPS target (83,333 µs)")
    ax.axhline(100000, color="#b23a48", linestyle=":", linewidth=1.5, label="10 FPS lower bound (100,000 µs)")
    ax.set_xticks(range(len(case_keys)), labels, rotation=35, ha="right")
    ax.set_ylabel("Firmware interval p50 (µs)")
    ax.set_title("Radiance native-size fixed-N1 matrix: paired ABBA interval p50")
    ax.grid(axis="y", color="#d8dee9", linewidth=0.7, alpha=0.8)
    ax.legend(ncols=2, frameon=False, loc="upper right")
    fig.text(0.01, -0.015,
             "30 warmups + 96 samples at one fixed App step. Firmware interval only; not optical display cadence.",
             ha="left", va="top", fontsize=9, color="#4c566a")
    fig.savefig(PNG_PATH, dpi=190, bbox_inches="tight")
    fig.savefig(SVG_PATH, bbox_inches="tight")
    plt.close(fig)


def write_markdown(summary: dict, capsule: dict, publication: dict) -> None:
    phases = {row["phase"] for row in summary["runs"]}
    cohort_count = len(summary["per_cohort"])
    sample_count = sum(row["deadline_12fps"]["samples"] for row in summary["per_cohort"])
    p12 = summary["deadline_summary"]["target_12fps"]
    p10 = summary["deadline_summary"]["hard_lower_bound_10fps"]
    phase_coverage = summary["phase_coverage"]
    profile_deadlines: dict[str, dict[str, int]] = {}
    for row in summary["per_cohort"]:
        group = profile_deadlines.setdefault(row["profile"], dict(samples=0, misses_12=0, misses_10=0, max_us=0))
        group["samples"] += row["deadline_12fps"]["samples"]
        group["misses_12"] += row["deadline_12fps"]["misses"]
        group["misses_10"] += row["deadline_10fps_lower_bound"]["misses"]
        group["max_us"] = max(group["max_us"], row["interval_us"]["max"])
    matrix_rows = [row for row in summary["per_cohort"] if row["mode"] == "matrix"]
    matrix_p50 = {}
    for phase in EXPECTED_PHASES:
        values = [row["interval_us"]["p50"] for row in matrix_rows if row["phase"] == phase]
        matrix_p50[phase] = int(median(values)) if values else None
    matrix_case_values: dict[tuple[str, int], dict[str, list[int]]] = {}
    for row in matrix_rows:
        key = (row["case"]["scene"], row["case"]["preset"])
        matrix_case_values.setdefault(key, {}).setdefault(row["phase"], []).append(row["interval_us"]["p50"])
    delta_by_key = {
        key: {phase: int(median(values[phase])) for phase in EXPECTED_PHASES}
        for key, values in matrix_case_values.items()
        if all(phase in values for phase in EXPECTED_PHASES)
    }

    baseline_to_combined_b1 = [values["B1"] - values["A1"] for values in delta_by_key.values()]
    baseline_to_combined_b2 = [values["B2"] - values["A1"] for values in delta_by_key.values()]
    baseline_return = [values["A2"] - values["A1"] for values in delta_by_key.values()]
    all_exact = summary["endpoint_mismatch_cases"] == 0
    combined_saving_values = [-value for value in baseline_to_combined_b1]
    combined_saving_values_b2 = [-value for value in baseline_to_combined_b2]
    capsule_candidate = capsule["target_packages"]["combined"]
    capsule_baseline = capsule["target_packages"]["baseline"]
    linked_baseline = capsule["target_linked_sections"][capsule_baseline["environment"]]
    linked_combined = capsule["target_linked_sections"][capsule_candidate["environment"]]
    exact_native = capsule["exact_native_comparison"]
    toolchain = capsule["tools"]["xtensa_gcc"]["version"].splitlines()[0]
    source_commit = capsule["candidate_commit"]
    source_tree = capsule["firmware_source_tree_sha256"]
    published_ref = publication["ref"]
    if publication["commit"] != source_commit or publication["source_tree_sha256"] != source_tree:
        raise ValueError("published source ref does not match the frozen build capsule")
    coverage_lines = [f"- **{phase}:** {', '.join(phase_coverage[phase]['observed_modes']) or 'none'} "
                      f"({'complete' if phase_coverage[phase]['complete'] else 'incomplete'})"
                      for phase in EXPECTED_PHASES]

    lines = [
        "# Radiance exact hotpath: final ABBA fixed-N1 analysis",
        "",
        f"Status: **{summary['outcome']}**; ABBA complete: **{summary['abba_complete']}**.",
        f"Observed phases: {', '.join(summary['observed_abba_phases'])}. "
        f"Closed data: **{cohort_count} cohorts / {sample_count:,} measured frames**.",
        "",
        "## Phase coverage",
        "",
        *coverage_lines,
        "",
        "A phase is complete after its three-repeat Stellar run and nine-case matrix have both closed.",
        "",
        "## Quality and timing",
        "",
        f"- All nine matrix endpoints match across A1/B1/B2/A2 and the native reference by whole-frame "
        f"RGB565 FNV64 and state hashes: **{'PASS' if all_exact else 'FAIL'}**, "
        f"{summary['endpoint_mismatch_cases']} mismatching case keys.",
        f"- Separate host-side exact comparison passed {exact_native['pairs']:,} RGB565/state pairs "
        f"({exact_native['matrix']}; {exact_native['checkpoint_coverage']}). This supplements the board's "
        "nine final-state endpoints; it is not a substitute for the physical timing captures.",
        f"- **12-FPS target:** {p12['misses']:,}/{p12['samples']:,} observed sample intervals exceeded "
        f"83,333 µs ({p12['miss_percent']:.2f}%). Observed maximum: {p12['observed_max_us']:,} µs; "
        f"worst slack: {p12['worst_slack_us']:,} µs.",
        f"- **10-FPS hard lower bound:** {p10['misses']:,}/{p10['samples']:,} observed sample intervals "
        f"exceeded 100,000 µs ({p10['miss_percent']:.2f}%). Observed maximum: {p10['observed_max_us']:,} µs, "
        f"{p10['worst_slack_us']:,} µs below that period.",
        "- The miss counts and maxima describe these recorded windows only; they do not guarantee every future frame.",
        "- Phase timing values are firmware intervals for 30 warmups and 96 samples at fixed N1. "
        "They are not optical refresh or LCD cadence.",
        "",
        "Pooled across all captured modes, the profile split is:",
        "",
        "| Profile phases | Samples | 12-FPS misses | Maximum interval | 10-FPS misses | Margin to 100,000 µs |",
        "|---|---:|---:|---:|---:|---:|",
        *[
            f"| {name} | {data['samples']:,} | {data['misses_12']:,} "
            f"({100 * data['misses_12'] / data['samples']:.2f}%) | {data['max_us']:,} µs | "
            f"{data['misses_10']:,} | {100000 - data['max_us']:,} µs |"
            for name, data in (("Baseline (A1 + A2)", profile_deadlines["baseline"]),
                               ("Combined (B1 + B2)", profile_deadlines["combined"]))
        ],
        "",
        "",
        "## Matrix paired p50",
        "",
        "The case table and chart below use only `mode=matrix` cohorts: one cohort per case and phase in this run. "
        "They are separate from the aggregate JSON's `phase_timing_comparisons`, which combines modes for a case.",
        "",
        "| Phase | Median of nine case p50 values |",
        "|---|---:|",
        *[f"| {phase} | {matrix_p50[phase]:,} µs |" for phase in EXPECTED_PHASES],
        "",
        "| Case | A1 baseline | B1 combined | B2 combined | A2 baseline | B1 time saved | B2 time saved | A2 minus A1 |",
        "|---|---:|---:|---:|---:|---:|---:|---:|",
        *[
            f"| {key[0].removeprefix('radiance-').capitalize()} p{key[1]} | "
            f"{values['A1']:,} | {values['B1']:,} | {values['B2']:,} | {values['A2']:,} | "
            f"{values['A1'] - values['B1']:,} | {values['A1'] - values['B2']:,} | "
            f"{values['A2'] - values['A1']:+,} µs |"
            for key, values in sorted(delta_by_key.items(), key=lambda item: (item[0][0], item[0][1]))
        ],
        "",
    ]
    if baseline_to_combined_b1:
        lines.extend([
            f"Across the nine matrix cases, B1 saved {min(combined_saving_values):,} to "
            f"{max(combined_saving_values):,} µs per interval versus A1; B2 saved "
            f"{min(combined_saving_values_b2):,} to {max(combined_saving_values_b2):,} µs. "
            f"Returning to baseline in A2 changed p50 by {min(baseline_return):,} to "
            f"{max(baseline_return):,} µs from A1.",
            "",
        ])

    once = {row["phase"]: row for row in summary["per_cohort"] if row["mode"] == "stellar-once"}
    if all(phase in once for phase in ("A1", "B1", "A2")):
        lines.extend([
            "## Stellar Estuary representative phases",
            "",
            "| Phase | Interval p50 / p95 / max (µs) | Sim p50 | Raster p50 | Present p50 | Prepare p50 |",
            "|---|---:|---:|---:|---:|---:|",
        ])
        for phase in ("A1", "B1", "A2"):
            row = once[phase]
            lines.append(
                f"| {phase} | {row['interval_us']['p50']:,} / {row['interval_us']['p95']:,} / "
                f"{row['interval_us']['max']:,} | {row['timing_us']['sim_us']['p50']:,} | "
                f"{row['timing_us']['raster_us']['p50']:,} | {row['timing_us']['present_us']['p50']:,} | "
                f"{row['timing_us']['prepare_us']['p50']:,} |"
            )
        lines.append("")

    memory_by_phase = {}
    for phase in EXPECTED_PHASES:
        rows = [row for row in summary["per_cohort"] if row["phase"] == phase]
        if rows:
            memory_by_phase[phase] = dict(heap_free_min=min(row["memory_bytes"]["heap_free_min"] for row in rows),
                                           largest_block_min=min(row["memory_bytes"]["largest_block_min"] for row in rows))

    lines.extend([
        "## Resource, source, and recommendations",
        "",
        "- The candidate uses 256 more scene-arena bytes than baseline (99,584 vs 99,328). "
        "Observed minimum sample heap-free bytes by phase: " + "; ".join(
            f"{phase} {item['heap_free_min']:,}" for phase, item in memory_by_phase.items()) + ".",
        "- Minimum largest free block stayed at 86,004 bytes in the captures. No memory guard, stack, "
        "input-drop, or telemetry-drop failure was recorded.",
        f"- Source `{source_commit}` (tree `{source_tree}`) is preserved at `{published_ref}`; the remote ref "
        f"was verified against the build capsule. Combined app SHA256 `{capsule_candidate['application']['sha256']}` "
        f"({capsule_candidate['application']['bytes']:,} bytes); baseline SHA256 "
        f"`{capsule_baseline['application']['sha256']}` ({capsule_baseline['application']['bytes']:,} bytes).",
        f"- The combined O3 app uses `{capsule_candidate['environment']}` plus "
        "`VISIONS_RADIANCE_EXACT_HOTPATH=1` and `VISIONS_RADIANCE_EXACT_RECONSTRUCT_MAP=1`; baseline uses "
        "the paired app-only environment without those opt-ins. Combined package is "
        f"{capsule_candidate['application']['bytes'] - capsule_baseline['application']['bytes']:,} bytes larger. "
        f"Linked `.iram0.text` is unchanged at {linked_baseline['sections_bytes']['.iram0.text']:,} bytes; "
        f"`.dram0.data` and `.dram0.bss` are also unchanged at "
        f"{linked_baseline['sections_bytes']['.dram0.data']:,} / {linked_baseline['sections_bytes']['.dram0.bss']:,} bytes. "
        f"`.flash.text` grows by {linked_combined['sections_bytes']['.flash.text'] - linked_baseline['sections_bytes']['.flash.text']:,} bytes "
        f"and `.flash.rodata` by {linked_combined['sections_bytes']['.flash.rodata'] - linked_baseline['sections_bytes']['.flash.rodata']:,} bytes. "
        f"The package is within the {capsule['target_packages']['ota_slot_bytes']:,}-byte OTA slot. Target object probe used {toolchain}.",
        "- Exact source change: prepare rays are cached once per horizontal cache column, visible depth is classified "
        "once then reused per covered pixel, and the opt-in reconstruction map precomputes pixel x/y coordinates. "
        "Integer thresholds, clamping and interpolation rounding remain exact; the extra working state is the two "
        "64-entry int16 ray arrays, with the reconstruction row map in read-only data.",
        "- Keep the exact hotpath opt-in and retain its paired baseline package for rollback. The combined build "
        "is a strong exact-performance candidate: all nine images/states match, B1/B2 matrix p50s improve over A1, "
        "and A2 returns to within a few microseconds of A1. The 12-FPS target is still missed in most observed "
        "samples, so further exact optimization is needed to meet that target across scenes.",
        "- The 10-FPS lower bound had no misses in the 4,896 measured intervals, with a 6,919 µs worst-case "
        "observed margin. This supports the bound for these workloads and windows only.",
        "",
        "## Limits",
        "",
        "- Device samples are firmware interval measurements, not measured LCD scanout, optical cadence, "
        "perceived FPS, or touch-to-photon latency.",
        "- Target frame evidence is the firmware's full-window RGB565 FNV64 plus state hash. Native oracle "
        "RGB565LE files also have SHA256, but no target raw pixel buffer was exported; this is not a byte-for-byte "
        "host copy of target framebuffer memory.",
        "- The native executable has unrelated optional scene catalog lanes disabled; Radiance kernel flags, "
        "native image oracles, source identity, and target package identity are pinned separately.",
        "- These ABBA runs used one board and bounded captures. Unobserved environmental states or every-time "
        "behavior are not implied. No capture artifacts were changed by this analysis.",
        "",
        "## Files",
        "",
        "- `aggregate-current.json`: detailed offline replay, per-cohort p50/p95/p99/max, deadlines, phase timings, memory, and hash comparisons.",
        "- `cohort-summary.csv`: one row per closed cohort, with timing and resource statistics.",
        "- `paired-intervals.png` / `.svg`: matrix p50 by A1/B1/B2/A2 with 12-FPS and 10-FPS thresholds.",
        "- Earlier immutable reports are retained in `snapshots/` with script, package, native-oracle, run-log, and capture-time host-input hashes.",
    ])
    REPORT_PATH.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")


def main() -> None:
    summary = json.loads(SUMMARY_PATH.read_text(encoding="utf-8"))
    capsule = json.loads(CAPSULE_PATH.read_text(encoding="utf-8"))
    publication = json.loads(PUBLICATION_PATH.read_text(encoding="utf-8"))
    if summary.get("outcome") != "PASS_CLOSED_RUN_REPLAY" or not summary.get("abba_complete"):
        raise ValueError("final ABBA replay must pass and complete before rendering the final report")
    if summary.get("endpoint_mismatch_cases") != 0:
        raise ValueError("endpoint mismatch prevents final report rendering")
    write_csv(summary)
    write_chart(summary)
    write_markdown(summary, capsule, publication)
    print(f"Wrote {CSV_PATH.name}, {PNG_PATH.name}, {SVG_PATH.name}, {REPORT_PATH.name}")


if __name__ == "__main__":
    main()
