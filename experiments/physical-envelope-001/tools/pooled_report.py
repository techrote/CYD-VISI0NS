#!/usr/bin/env python3
"""Pool independent, configuration-matched CYD campaign captures by group."""

from __future__ import annotations

import argparse
import csv
import json
from dataclasses import dataclass
from pathlib import Path
import sys
from typing import Any, Mapping, Sequence

import campaign_report as campaign


SCENE_TAGS = {"FR", "FRC", "FRW", "FRI", "FRB"}
SCENE_ORDER = ("plasma", "interference", "cellular", "feedback")
STRATEGY_ORDER = ("wait-each", "pipeline")
CPU_FLASH_FIELDS = ("model", "revision", "cores", "cpu_mhz", "flash_bytes", "flash_hz")


@dataclass(frozen=True)
class Capture:
    cohort: campaign.Cohort
    config_signature: tuple[tuple[tuple[str, str], ...], tuple[tuple[str, str], ...]]
    commands: tuple[str, ...]


class PooledReportError(RuntimeError):
    """Raised when captures are incomplete or cannot be pooled safely."""


def is_sha256(value: Any) -> bool:
    return isinstance(value, str) and len(value) == 64 and all(char in "0123456789abcdefABCDEF" for char in value)


def parse_group_arg(argument: str) -> tuple[str, Path]:
    if "=" not in argument:
        raise argparse.ArgumentTypeError("group must be LABEL=CAPTUREDIR")
    label, raw_path = argument.split("=", 1)
    if not label.strip() or not raw_path.strip():
        raise argparse.ArgumentTypeError("group label and capture directory must be non-empty")
    return label.strip(), Path(raw_path).expanduser()


def scene_config_signature(cohort: campaign.Cohort) -> tuple[tuple[tuple[str, str], ...], tuple[tuple[str, str], ...]]:
    """Return the complete raw MODE/SCENE_CONTEXT config from SCENES windows."""
    blocks: list[tuple[tuple[tuple[str, str], ...], tuple[tuple[str, str], ...]]] = []
    active = False
    mode_records: list[dict[str, str]] = []
    context_records: list[dict[str, str]] = []

    def close_block(line_number: int) -> None:
        mode_signatures = {tuple(sorted(fields.items())) for fields in mode_records}
        context_signatures = {tuple(sorted(fields.items())) for fields in context_records}
        if len(mode_signatures) != 1 or len(context_signatures) != 1:
            raise PooledReportError(
                f"{cohort.label}: SCENES block at line {line_number} must have one consistent MODE and SCENE_CONTEXT"
            )
        mode = next(iter(mode_signatures))
        context = next(iter(context_signatures))
        mode_fields = dict(mode)
        context_fields = dict(context)
        if mode_fields.get("rows") and context_fields.get("rows") and mode_fields["rows"] != context_fields["rows"]:
            raise PooledReportError(
                f"{cohort.label}: MODE rows={mode_fields['rows']} conflicts with SCENE_CONTEXT rows={context_fields['rows']}"
            )
        blocks.append((mode, context))

    for line_number, line in enumerate(cohort.lines, start=1):
        cells = line.split(",")
        if cells[0] == "BEGIN" and len(cells) > 1 and cells[1] == "SCENES":
            if active:
                raise PooledReportError(f"{cohort.label}: nested BEGIN,SCENES at line {line_number}")
            active = True
            mode_records = []
            context_records = []
            continue
        if not active:
            continue
        if cells[0] == "MODE":
            mode_records.append(campaign.parse_context_fields(cells))
        elif cells[0] == "SCENE_CONTEXT":
            context_records.append(campaign.parse_context_fields(cells))
        elif cells[0] == "END" and len(cells) > 1 and cells[1] == "SCENES":
            close_block(line_number)
            active = False

    if active:
        raise PooledReportError(f"{cohort.label}: BEGIN,SCENES has no matching END,SCENES")
    if not blocks:
        raise PooledReportError(f"{cohort.label}: no BEGIN,SCENES configuration found")
    if len(set(blocks)) != 1:
        raise PooledReportError(f"{cohort.label}: SCENES blocks contain different MODE/SCENE_CONTEXT configurations")
    return blocks[0]


def validate_reboot_sequence(cohort: campaign.Cohort) -> tuple[str, ...]:
    commands = cohort.receipt.get("commands")
    if not isinstance(commands, list) or not commands:
        raise PooledReportError(f"{cohort.label}: receipt has no command sequence")
    text_commands = tuple(str(command).strip() for command in commands)
    tokens = tuple(command.split(maxsplit=1)[0].upper() if command else "" for command in text_commands)
    scene_indices = [index for index, token in enumerate(tokens) if token == "SCENES"]
    if len(scene_indices) != 1:
        raise PooledReportError(f"{cohort.label}: expected exactly one SCENES command, found {len(scene_indices)}")
    scene_index = scene_indices[0]
    reboot_indices = [index for index, token in enumerate(tokens[:scene_index]) if token == "REBOOT"]
    if len(reboot_indices) != 1:
        raise PooledReportError(
            f"{cohort.label}: expected exactly one REBOOT before SCENES, found {len(reboot_indices)}"
        )
    if any(token == "STRESS" for token in tokens[:scene_index]):
        raise PooledReportError(f"{cohort.label}: STRESS command appears before SCENES")
    return text_commands


def accept_capture(label: str, path: Path) -> Capture:
    cohort = campaign.load_complete_cohort(label, path)
    if cohort is None:
        raise PooledReportError(f"{label}: incomplete receipt cannot enter pooled report")
    raw_hash = cohort.receipt.get("serial_rx_sha256")
    if not is_sha256(raw_hash):
        raise PooledReportError(f"{label}: missing serial capture SHA-256")
    firmware_hash = cohort.receipt.get("firmware_sha256")
    if not is_sha256(firmware_hash):
        raise PooledReportError(f"{label}: missing firmware SHA-256")
    if not is_sha256(cohort.provenance.get("source_digest")):
        raise PooledReportError(f"{label}: missing source digest")
    missing_identity = [field for field in CPU_FLASH_FIELDS if not cohort.identity.get(field)]
    if missing_identity:
        raise PooledReportError(f"{label}: missing CPU/flash identity fields: {missing_identity}")
    commands = validate_reboot_sequence(cohort)
    signature = scene_config_signature(cohort)
    return Capture(cohort=cohort, config_signature=signature, commands=commands)


def assert_group_compatible(label: str, captures: Sequence[Capture]) -> None:
    if not captures:
        raise PooledReportError(f"{label}: no captures supplied")
    if len(captures) > 1:
        paths = [str(capture.cohort.path.resolve()).casefold() for capture in captures]
        if len(set(paths)) != len(paths):
            raise PooledReportError(f"{label}: the same capture directory was supplied more than once")
        hashes = [capture.cohort.receipt.get("serial_rx_sha256") for capture in captures]
        if len(set(hashes)) != len(hashes):
            raise PooledReportError(f"{label}: captures are not independent; duplicate raw serial SHA-256")

    baseline = captures[0]
    firmware_sha = baseline.cohort.receipt["firmware_sha256"].lower()
    source_digest = baseline.cohort.provenance["source_digest"].lower()
    cpu_flash = tuple(baseline.cohort.identity[field] for field in CPU_FLASH_FIELDS)
    scene_config = baseline.config_signature
    for capture in captures[1:]:
        cohort = capture.cohort
        if str(cohort.receipt.get("firmware_sha256", "")).lower() != firmware_sha:
            raise PooledReportError(f"{label}: firmware SHA differs across captures; versions cannot be pooled")
        if cohort.provenance.get("source_digest", "").lower() != source_digest:
            raise PooledReportError(f"{label}: source digest differs across captures; versions cannot be pooled")
        other_cpu_flash = tuple(cohort.identity.get(field, "") for field in CPU_FLASH_FIELDS)
        if other_cpu_flash != cpu_flash:
            raise PooledReportError(f"{label}: CPU/flash configuration differs across captures")
        if capture.config_signature != scene_config:
            raise PooledReportError(f"{label}: MODE/SCENE_CONTEXT differs across captures")


def strategy_label(value: Any) -> str:
    strategy = str(value).strip().lower()
    if strategy in {"0", "wait-each", "wait_each", "wait"}:
        return "wait-each"
    if strategy in {"1", "pipeline", "pipelined"}:
        return "pipeline"
    return strategy or "unknown"


def aggregate_scene_samples(captures: Sequence[Capture]) -> dict[tuple[str, str, str], list[int]]:
    result: dict[tuple[str, str, str], list[int]] = {}
    for capture in captures:
        for (tag, scope), samples in campaign.grouped_samples(capture.cohort).items():
            if tag not in SCENE_TAGS:
                continue
            parts = scope.split("|")
            if len(parts) != 3:
                continue
            key = (tag, parts[1], parts[2])
            result.setdefault(key, []).extend(samples)
    return result


def stats_fields(prefix: str, values: Sequence[int]) -> dict[str, Any]:
    stats = campaign.summarize(values)
    return {f"{prefix}_{key}": value for key, value in stats.items()}


def make_scene_rows(label: str, captures: Sequence[Capture]) -> list[dict[str, Any]]:
    pooled = aggregate_scene_samples(captures)
    scenes = {(scene, strategy) for _, scene, strategy in pooled}
    cohort = captures[0].cohort
    config = cohort.scene_config
    rows: list[dict[str, Any]] = []
    for scene, strategy in sorted(scenes):
        row: dict[str, Any] = {
            "group": label,
            "scene": scene,
            "strategy": strategy_label(strategy),
            "capture_count": len(captures),
            "boot_count": len(captures),
            **config,
        }
        for prefix, tag in (
            ("frame", "FR"),
            ("compute", "FRC"),
            ("background", "FRB"),
            ("submit_wait", "FRW"),
            ("interpresent", "FRI"),
        ):
            row.update(stats_fields(prefix, pooled.get((tag, scene, strategy), [])))
        mean_interval = row.get("interpresent_mean_us", "")
        row["end_to_end_fps_mean_interval"] = (
            1_000_000 / mean_interval
            if isinstance(mean_interval, (int, float)) and mean_interval > 0
            else ""
        )
        rows.append(row)
    return rows


def make_kernel_rows(label: str, captures: Sequence[Capture]) -> list[dict[str, Any]]:
    pooled: dict[str, list[int]] = {}
    for capture in captures:
        for (tag, scope), samples in campaign.grouped_samples(capture.cohort).items():
            if tag == "KR":
                pooled.setdefault(scope, []).extend(samples)
    rows: list[dict[str, Any]] = []
    for scope, values in sorted(pooled.items()):
        parts = scope.split("|")
        rows.append(
            {
                "group": label,
                "capture_count": len(captures),
                "boot_count": len(captures),
                "kernel": parts[1] if len(parts) > 1 else "",
                "size_index": parts[2] if len(parts) > 2 else "",
                "rep": parts[3] if len(parts) > 3 else "",
                "scope": scope,
                **campaign.summarize(values),
            }
        )
    return rows


def make_group_rows(label: str, captures: Sequence[Capture]) -> list[dict[str, Any]]:
    first = captures[0].cohort
    return [
        {
            "group": label,
            "capture_count": len(captures),
            "boot_count": len(captures),
            "firmware_sha256": first.receipt.get("firmware_sha256", ""),
            "source_digest": first.provenance.get("source_digest", ""),
            **{field: first.identity.get(field, "") for field in CPU_FLASH_FIELDS},
            **first.scene_config,
        }
    ]


def create_markdown(
    group_rows: Sequence[Mapping[str, Any]],
    scene_rows: Sequence[Mapping[str, Any]],
    kernel_rows: Sequence[Mapping[str, Any]],
) -> str:
    group_headers = (
        "group", "capture_count", "boot_count", "firmware_sha256", "source_digest",
        "model", "revision", "cores", "cpu_mhz", "flash_bytes", "flash_hz",
        "mode", "rows", "dual_gen", "background_sim",
    )
    scene_headers = (
        "group", "scene", "strategy", "capture_count", "boot_count", "frame_n",
        "frame_median_us", "frame_p95_us", "compute_median_us", "background_median_us",
        "submit_wait_median_us", "interpresent_n", "interpresent_mean_us",
        "end_to_end_fps_mean_interval",
    )
    kernel_headers = ("group", "kernel", "size_index", "rep", "n", "median_us", "p95_us", "p99_us")
    return "\n".join(
        (
            "# Pooled physical envelope report",
            "",
            "Each group pools only distinct, complete, SHA-verified captures with one fresh REBOOT before SCENES and no STRESS before SCENES. Firmware SHA, source digest, CPU/flash identity, and full raw MODE/SCENE_CONTEXT must match within a group. Different group labels remain separate versions.",
            "",
            "Timing percentiles use nearest rank; p99 is blank until n ≥ 100. Scene FPS is 1,000,000 divided by the pooled mean FRI interval. FRB background span overlaps the retained frame and is not additive or a CPU occupancy measure.",
            "",
            "## Groups and provenance",
            "",
            campaign.markdown_table(group_headers, group_rows),
            "",
            "## Scene timings",
            "",
            campaign.markdown_table(scene_headers, scene_rows),
            "",
            "## Pooled isolated kernels",
            "",
            campaign.markdown_table(kernel_headers, kernel_rows),
            "",
            "The full pooled scope summaries are in `scenes.csv` and `kernels.csv`. `pipeline-cadence.png` plots mean-interval FPS for pipeline strategy across plasma, interference, cellular, and feedback.",
            "",
        )
    )


def write_csv(path: Path, fields: Sequence[str], rows: Sequence[Mapping[str, Any]]) -> None:
    with path.open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=fields, extrasaction="ignore")
        writer.writeheader()
        for row in rows:
            writer.writerow({key: campaign.csv_value(row.get(key, "")) for key in fields})


def make_pipeline_plot(path: Path, labels: Sequence[str], scene_rows: Sequence[Mapping[str, Any]]) -> None:
    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
        import numpy as np
    except ImportError as exc:
        raise PooledReportError("matplotlib and numpy are required to generate pipeline-cadence.png") from exc

    lookup = {
        (str(row["group"]), str(row["scene"])): row
        for row in scene_rows
        if strategy_label(row.get("strategy", "")) == "pipeline"
    }
    x = np.arange(len(SCENE_ORDER), dtype=float)
    count = max(1, len(labels))
    width = min(0.72 / count, 0.24)
    fig, ax = plt.subplots(figsize=(10, 5.5))
    fig.subplots_adjust(left=0.09, right=0.98, top=0.83, bottom=0.18)
    any_value = False
    for index, label in enumerate(labels):
        offset = (index - (count - 1) / 2) * width
        positions: list[float] = []
        values: list[float] = []
        for scene_index, scene in enumerate(SCENE_ORDER):
            row = lookup.get((label, scene))
            fps = row.get("end_to_end_fps_mean_interval", "") if row else ""
            if isinstance(fps, (int, float)) and fps > 0:
                positions.append(float(x[scene_index] + offset))
                values.append(float(fps))
        if positions:
            any_value = True
            ax.bar(positions, values, width=width * 0.9, label=label)

    ax.set_title("Pipeline mean-cadence comparison")
    ax.set_ylabel("FPS (1e6 / mean FRI interval)")
    ax.set_xticks(x, SCENE_ORDER)
    ax.grid(axis="y", alpha=0.25)
    handles, legend_labels = ax.get_legend_handles_labels()
    if handles:
        fig.legend(handles, legend_labels, loc="upper center", ncol=min(5, len(handles)), bbox_to_anchor=(0.5, 0.99), fontsize="small")
    if not any_value:
        ax.text(0.5, 0.5, "No pipeline FRI samples found", transform=ax.transAxes, ha="center", va="center")
    fig.savefig(path, dpi=160)
    plt.close(fig)


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--group", action="append", type=parse_group_arg, required=True,
                        metavar="LABEL=CAPTUREDIR", help="Capture directory; repeat labels to pool independent captures")
    parser.add_argument("--output", type=Path, required=True, help="Directory for pooled CSV, Markdown, and plot")
    args = parser.parse_args(argv)

    captures_by_group: dict[str, list[Capture]] = {}
    group_order: list[str] = []
    try:
        seen_serial_hashes: set[str] = set()
        for label, path in args.group:
            capture = accept_capture(label, path)
            serial_hash = str(capture.cohort.receipt["serial_rx_sha256"]).lower()
            if serial_hash in seen_serial_hashes:
                raise PooledReportError(f"{label}: serial capture SHA-256 was supplied more than once")
            seen_serial_hashes.add(serial_hash)
            if label not in captures_by_group:
                captures_by_group[label] = []
                group_order.append(label)
            captures_by_group[label].append(capture)

        scene_rows: list[dict[str, Any]] = []
        kernel_rows: list[dict[str, Any]] = []
        group_rows: list[dict[str, Any]] = []
        for label in group_order:
            captures = captures_by_group[label]
            assert_group_compatible(label, captures)
            scene_rows.extend(make_scene_rows(label, captures))
            kernel_rows.extend(make_kernel_rows(label, captures))
            group_rows.extend(make_group_rows(label, captures))

        output = args.output.expanduser()
        output.mkdir(parents=True, exist_ok=True)
        scene_fields = [
            "group", "scene", "strategy", "capture_count", "boot_count", "mode", "rows", "dual_gen", "background_sim",
            *[f"{prefix}_{key}" for prefix in ("frame", "compute", "background", "submit_wait", "interpresent")
              for key in ("n", "min_us", "median_us", "p95_us", "p99_us", "max_us", "mean_us")],
            "end_to_end_fps_mean_interval",
        ]
        kernel_fields = ["group", "capture_count", "boot_count", "kernel", "size_index", "rep", "scope",
                         "n", "min_us", "median_us", "p95_us", "p99_us", "max_us", "mean_us"]
        write_csv(output / "scenes.csv", scene_fields, scene_rows)
        write_csv(output / "kernels.csv", kernel_fields, kernel_rows)
        write_csv(output / "groups.csv", list(group_rows[0].keys()), group_rows)
        membership = [
            {"group": label, "capture": capture.cohort.path.as_posix(),
             "serial_rx_sha256": capture.cohort.receipt["serial_rx_sha256"]}
            for label in group_order for capture in captures_by_group[label]
        ]
        (output / "captures.json").write_text(json.dumps(membership, indent=2) + "\n", encoding="utf-8")
        (output / "report.md").write_text(create_markdown(group_rows, scene_rows, kernel_rows), encoding="utf-8")
        make_pipeline_plot(output / "pipeline-cadence.png", group_order, scene_rows)
    except (campaign.ReportError, PooledReportError) as exc:
        print(f"pooled_report: {exc}", file=sys.stderr)
        return 2
    except OSError as exc:
        print(f"pooled_report: output or input I/O error: {exc}", file=sys.stderr)
        return 2

    print(f"Wrote pooled report for {len(group_order)} group(s), {len(args.group)} independent capture(s) to {args.output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
