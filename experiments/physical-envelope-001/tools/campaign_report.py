#!/usr/bin/env python3
"""Build reproducible, per-cohort reports from complete CYD lab captures.

Only receipts marked complete are admitted. Their serial capture must match the
receipt SHA-256 before any measurements are parsed. Repetition samples are
pooled within a cohort and scope, never across cohort labels.
"""

from __future__ import annotations

import argparse
import csv
from dataclasses import dataclass
import hashlib
import json
import math
from pathlib import Path
import sys
from typing import Any, Iterable, Mapping, Sequence


RAW_TAGS = {"KR", "LCR", "PRAW", "FR", "FRC", "FRB", "FRW", "FRI", "COR", "SCR"}
SCENE_TAGS = ("FR", "FRC", "FRB", "FRW", "FRI")
RESOURCE_TAGS = {"HEAP", "FRAGMENT", "HEAP_INTEGRITY", "MEM_CONTEXT"}
STRESS_TAGS = {"STRESS", "STRESS_END", "STRESS_SCENE"}


class ReportError(RuntimeError):
    """Raised when an admitted cohort is malformed or fails integrity checks."""


@dataclass(frozen=True)
class RawRecord:
    tag: str
    cells: tuple[str, ...]
    samples: tuple[int, ...]
    line_number: int


@dataclass
class Cohort:
    label: str
    path: Path
    receipt: dict[str, Any]
    identity: dict[str, str]
    provenance: dict[str, str]
    scene_config: dict[str, str]
    lines: tuple[str, ...]
    records: list[RawRecord]


def parse_key_values(text: str | None) -> dict[str, str]:
    if not text:
        return {}
    fields: dict[str, str] = {}
    for cell in text.split(",")[1:]:
        if "=" in cell:
            key, value = cell.split("=", 1)
            fields[key] = value
    return fields


def load_complete_cohort(label: str, path: Path) -> Cohort | None:
    """Load one complete, hash-verified cohort; return None for incomplete."""
    receipt_path = path / "receipt.json"
    if not receipt_path.is_file():
        raise ReportError(f"{label}: missing receipt.json in {path}")
    try:
        receipt = json.loads(receipt_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ReportError(f"{label}: cannot read {receipt_path}: {exc}") from exc

    status = str(receipt.get("status", "")).lower()
    if status != "complete":
        # Deliberately do not open serial-rx.bin for an incomplete receipt.
        return None

    commands = receipt.get("commands")
    completed = receipt.get("completed")
    if isinstance(commands, list) and isinstance(completed, list):
        # A complete receipt must have acknowledged every requested command,
        # including duplicates such as repeated ID/SELFTEST checks.
        remaining = list(completed)
        missing: list[str] = []
        for command in commands:
            try:
                remaining.remove(command)
            except ValueError:
                missing.append(str(command))
        if missing:
            raise ReportError(f"{label}: status is complete but commands are missing: {missing}")

    expected_hash = receipt.get("serial_rx_sha256")
    if not isinstance(expected_hash, str) or len(expected_hash) != 64:
        raise ReportError(f"{label}: complete receipt has no valid serial_rx_sha256")
    raw_path = path / "serial-rx.bin"
    try:
        raw_bytes = raw_path.read_bytes()
    except OSError as exc:
        raise ReportError(f"{label}: cannot read {raw_path}: {exc}") from exc
    actual_hash = hashlib.sha256(raw_bytes).hexdigest()
    if actual_hash.lower() != expected_hash.lower():
        raise ReportError(
            f"{label}: raw serial SHA-256 mismatch: receipt={expected_hash}, actual={actual_hash}"
        )

    records, lines = parse_raw_records(label, raw_bytes)
    scene_config = parse_scene_config(label, lines)
    return Cohort(
        label=label,
        path=path,
        receipt=receipt,
        identity=parse_key_values(receipt.get("identity")),
        provenance=parse_key_values(receipt.get("provenance")),
        scene_config=scene_config,
        lines=lines,
        records=records,
    )


def parse_raw_records(label: str, raw_bytes: bytes) -> tuple[list[RawRecord], tuple[str, ...]]:
    try:
        text = raw_bytes.decode("utf-8", errors="strict")
    except UnicodeDecodeError as exc:
        raise ReportError(f"{label}: serial-rx.bin is not valid UTF-8: {exc}") from exc

    lines = tuple(text.splitlines())
    records: list[RawRecord] = []
    for line_number, line in enumerate(lines, start=1):
        if not line:
            continue
        cells = tuple(line.split(","))
        tag = cells[0]
        if tag not in RAW_TAGS:
            continue
        if len(cells) < 6:
            raise ReportError(f"{label}: malformed {tag} record at line {line_number}: fewer than 6 fields")
        try:
            count = int(cells[5])
        except ValueError as exc:
            raise ReportError(f"{label}: bad sample count for {tag} at line {line_number}") from exc
        if count < 1:
            raise ReportError(f"{label}: nonpositive sample count for {tag} at line {line_number}")
        if len(cells) != 6 + count:
            raise ReportError(
                f"{label}: {tag} line {line_number} declares {count} samples, has {len(cells) - 6}"
            )
        try:
            samples = tuple(int(value) for value in cells[6:])
        except ValueError as exc:
            raise ReportError(f"{label}: non-integer timing in {tag} line {line_number}") from exc
        if any(value < 0 for value in samples):
            raise ReportError(f"{label}: negative timing in {tag} line {line_number}")
        records.append(RawRecord(tag=tag, cells=cells, samples=samples, line_number=line_number))
    return records, lines


def parse_context_fields(cells: Sequence[str]) -> dict[str, str]:
    """Parse key/value cells, retaining comma-separated SCENE_CONTEXT strategies."""
    fields: dict[str, str] = {}
    active_key = ""
    for cell in cells[1:]:
        if "=" in cell:
            active_key, value = cell.split("=", 1)
            fields[active_key] = value
        elif active_key == "strategies":
            fields[active_key] += "," + cell
    return fields


def parse_scene_config(label: str, lines: Sequence[str]) -> dict[str, str]:
    """Read effective MODE and SCENE_CONTEXT records inside SCENES command windows."""
    blocks: list[tuple[dict[str, str], dict[str, str]]] = []
    active = False
    mode_records: list[dict[str, str]] = []
    context_records: list[dict[str, str]] = []

    def finish_block(line_number: int) -> None:
        mode_signatures = {tuple(sorted(record.items())) for record in mode_records}
        context_signatures = {tuple(sorted(record.items())) for record in context_records}
        if len(mode_signatures) > 1 or len(context_signatures) > 1:
            raise ReportError(f"{label}: conflicting MODE or SCENE_CONTEXT records inside SCENES at line {line_number}")
        mode_fields = mode_records[-1] if mode_records else {}
        context_fields = context_records[-1] if context_records else {}
        mode_rows = mode_fields.get("rows", "")
        context_rows = context_fields.get("rows", "")
        if mode_rows and context_rows and mode_rows != context_rows:
            raise ReportError(
                f"{label}: MODE rows={mode_rows} conflicts with SCENE_CONTEXT rows={context_rows}"
            )
        blocks.append((mode_fields, context_fields))

    for line_number, line in enumerate(lines, start=1):
        cells = line.split(",")
        if not cells:
            continue
        if cells[0] == "BEGIN" and len(cells) > 1 and cells[1] == "SCENES":
            if active:
                raise ReportError(f"{label}: nested BEGIN,SCENES at line {line_number}")
            active = True
            mode_records = []
            context_records = []
            continue
        if not active:
            continue
        if cells[0] == "MODE":
            mode_records.append(parse_context_fields(cells))
        elif cells[0] == "SCENE_CONTEXT":
            context_records.append(parse_context_fields(cells))
        elif cells[0] == "END" and len(cells) > 1 and cells[1] == "SCENES":
            finish_block(line_number)
            active = False

    if active:
        raise ReportError(f"{label}: BEGIN,SCENES has no matching END,SCENES")
    if not blocks:
        return {"mode": "", "rows": "", "dual_gen": "", "background_sim": ""}

    signatures = {
        (tuple(sorted(mode_fields.items())), tuple(sorted(context_fields.items())))
        for mode_fields, context_fields in blocks
    }
    if len(signatures) > 1:
        summary = [
            {
                "mode": mode_fields.get("id", ""),
                "rows": context_fields.get("rows", mode_fields.get("rows", "")),
                "dual_gen": mode_fields.get("dual_gen", mode_fields.get("dual", "")),
                "background_sim": mode_fields.get("background_sim", ""),
                "MODE": mode_fields,
                "SCENE_CONTEXT": context_fields,
            }
            for mode_fields, context_fields in blocks
        ]
        raise ReportError(f"{label}: refusing to pool SCENES records from different configurations: {summary}")

    mode_fields, context_fields = blocks[-1]
    return {
        "mode": mode_fields.get("id", ""),
        "rows": context_fields.get("rows", mode_fields.get("rows", "")),
        "dual_gen": mode_fields.get("dual_gen", mode_fields.get("dual", "")),
        "background_sim": mode_fields.get("background_sim", ""),
    }


def scope_for(record: RawRecord) -> str:
    """Mirror tools/analyze.py scope keys while pooling repetitions."""
    if record.tag in SCENE_TAGS:
        width = 3  # tag, scene, strategy
    elif record.tag == "COR":
        width = 2  # tag, single/dual
    else:
        width = 4  # tag and the three workload descriptors
    return "|".join(record.cells[:width])


def nearest_rank(sorted_values: Sequence[int], q: float) -> int:
    return sorted_values[max(0, math.ceil(len(sorted_values) * q) - 1)]


def summarize(values: Iterable[int]) -> dict[str, int | float | str]:
    ordered = sorted(values)
    n = len(ordered)
    if not n:
        return {"n": 0, "min_us": "", "median_us": "", "p95_us": "", "p99_us": "", "max_us": "", "mean_us": ""}
    return {
        "n": n,
        "min_us": ordered[0],
        "median_us": nearest_rank(ordered, 0.50),
        "p95_us": nearest_rank(ordered, 0.95),
        "p99_us": nearest_rank(ordered, 0.99) if n >= 100 else "",
        "max_us": ordered[-1],
        "mean_us": sum(ordered) / n,
    }


def grouped_samples(cohort: Cohort) -> dict[tuple[str, str], list[int]]:
    groups: dict[tuple[str, str], list[int]] = {}
    for record in cohort.records:
        groups.setdefault((record.tag, scope_for(record)), []).extend(record.samples)
    return groups


def csv_value(value: Any) -> Any:
    if isinstance(value, float):
        return f"{value:.3f}"
    return value


def write_csv(path: Path, fieldnames: Sequence[str], rows: Iterable[Mapping[str, Any]]) -> None:
    with path.open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=fieldnames, extrasaction="ignore")
        writer.writeheader()
        for row in rows:
            writer.writerow({key: csv_value(row.get(key, "")) for key in fieldnames})


def make_timing_rows(cohorts: Sequence[Cohort]) -> list[dict[str, Any]]:
    rows: list[dict[str, Any]] = []
    for cohort in cohorts:
        for (tag, scope), values in sorted(grouped_samples(cohort).items()):
            rows.append({"cohort": cohort.label, "tag": tag, "scope": scope, **summarize(values)})
    return rows


def make_scene_rows(cohorts: Sequence[Cohort]) -> list[dict[str, Any]]:
    rows: list[dict[str, Any]] = []
    for cohort in cohorts:
        groups = grouped_samples(cohort)
        scene_strategies = {
            (record.cells[1], record.cells[2])
            for record in cohort.records
            if record.tag in SCENE_TAGS and len(record.cells) >= 3
        }
        for scene, strategy in sorted(scene_strategies):
            # Analyzer scopes retain the tag prefix, so each timing type has
            # its own key, e.g. FR|plasma|0 and FRC|plasma|0.
            frame = summarize(groups.get(("FR", f"FR|{scene}|{strategy}"), []))
            compute = summarize(groups.get(("FRC", f"FRC|{scene}|{strategy}"), []))
            background = summarize(groups.get(("FRB", f"FRB|{scene}|{strategy}"), []))
            submit_wait = summarize(groups.get(("FRW", f"FRW|{scene}|{strategy}"), []))
            present = summarize(groups.get(("FRI", f"FRI|{scene}|{strategy}"), []))
            present_mean = present["mean_us"]
            e2e_fps = 1_000_000 / present_mean if isinstance(present_mean, (int, float)) and present_mean > 0 else ""
            rows.append(
                {
                    "cohort": cohort.label,
                    "scene": scene,
                    "strategy": strategy,
                    **cohort.scene_config,
                    "frame_n": frame["n"],
                    "frame_min_us": frame["min_us"],
                    "frame_median_us": frame["median_us"],
                    "frame_p95_us": frame["p95_us"],
                    "frame_p99_us": frame["p99_us"],
                    "frame_max_us": frame["max_us"],
                    "frame_mean_us": frame["mean_us"],
                    "compute_median_us": compute["median_us"],
                    "background_median_us": background["median_us"],
                    "submit_wait_median_us": submit_wait["median_us"],
                    "interpresent_n": present["n"],
                    "interpresent_min_us": present["min_us"],
                    "interpresent_median_us": present["median_us"],
                    "interpresent_p95_us": present["p95_us"],
                    "interpresent_p99_us": present["p99_us"],
                    "interpresent_max_us": present["max_us"],
                    "interpresent_mean_us": present_mean,
                    "end_to_end_fps_mean_interval": e2e_fps,
                }
            )
    return rows


def make_scene_frame_rows(scene_rows: Sequence[Mapping[str, Any]]) -> list[dict[str, Any]]:
    columns = (
        "cohort", "scene", "strategy", "mode", "rows", "dual_gen", "background_sim", "frame_n", "frame_min_us", "frame_median_us",
        "frame_p95_us", "frame_p99_us", "frame_max_us", "frame_mean_us",
        "compute_median_us", "background_median_us", "submit_wait_median_us",
    )
    return [{key: row.get(key, "") for key in columns} for row in scene_rows if row.get("frame_n", 0)]


def make_interpresent_rows(scene_rows: Sequence[Mapping[str, Any]]) -> list[dict[str, Any]]:
    columns = (
        "cohort", "scene", "strategy", "mode", "rows", "dual_gen", "background_sim", "interpresent_n", "interpresent_min_us",
        "interpresent_median_us", "interpresent_p95_us", "interpresent_p99_us",
        "interpresent_max_us", "interpresent_mean_us", "end_to_end_fps_mean_interval",
    )
    return [{key: row.get(key, "") for key in columns} for row in scene_rows if row.get("interpresent_n", 0)]


def make_kernel_rows(cohorts: Sequence[Cohort]) -> list[dict[str, Any]]:
    rows: list[dict[str, Any]] = []
    for cohort in cohorts:
        for (tag, scope), values in sorted(grouped_samples(cohort).items()):
            if tag != "KR":
                continue
            parts = scope.split("|")
            rows.append(
                {
                    "cohort": cohort.label,
                    "kernel": parts[1] if len(parts) > 1 else "",
                    "size_index": parts[2] if len(parts) > 2 else "",
                    "scope": scope,
                    **summarize(values),
                }
            )
    return rows


def make_core_rows(cohorts: Sequence[Cohort]) -> list[dict[str, Any]]:
    rows: list[dict[str, Any]] = []
    for cohort in cohorts:
        for (tag, scope), values in sorted(grouped_samples(cohort).items()):
            if tag != "COR":
                continue
            parts = scope.split("|")
            rows.append({"cohort": cohort.label, "mode": parts[1] if len(parts) > 1 else "", "scope": scope, **summarize(values)})
    return rows


def make_scroll_rows(cohorts: Sequence[Cohort]) -> list[dict[str, Any]]:
    rows: list[dict[str, Any]] = []
    for cohort in cohorts:
        for (tag, scope), values in sorted(grouped_samples(cohort).items()):
            if tag != "SCR":
                continue
            parts = scope.split("|")
            rows.append(
                {
                    "cohort": cohort.label,
                    "command": parts[1] if len(parts) > 1 else "",
                    "scroll_height": parts[2] if len(parts) > 2 else "",
                    "step_px": parts[3] if len(parts) > 3 else "",
                    "scope": scope,
                    **summarize(values),
                }
            )
    return rows


def lcd_frame_bytes(cohort: Cohort) -> dict[tuple[str, str], int]:
    result: dict[tuple[str, str], int] = {}
    for line_number, line in enumerate(cohort.lines, start=1):
        cells = line.split(",")
        if not cells or cells[0] != "LCD":
            continue
        if len(cells) < 11:
            raise ReportError(f"{cohort.label}: malformed LCD summary at line {line_number}")
        try:
            frame_size = int(cells[10])
        except ValueError as exc:
            raise ReportError(f"{cohort.label}: bad frame byte count at LCD line {line_number}") from exc
        key = (cells[1], cells[2])
        previous = result.setdefault(key, frame_size)
        if previous != frame_size:
            raise ReportError(f"{cohort.label}: inconsistent frame byte count for {key}")
    return result


def make_lcd_rows(cohorts: Sequence[Cohort]) -> list[dict[str, Any]]:
    rows: list[dict[str, Any]] = []
    for cohort in cohorts:
        groups = grouped_samples(cohort)
        full_sizes = lcd_frame_bytes(cohort)
        for (tag, scope), values in sorted(groups.items()):
            if tag != "LCR":
                continue
            parts = scope.split("|")
            if len(parts) < 4:
                continue
            strategy, strip_rows, strip_bytes = parts[1], int(parts[2]), int(parts[3])
            stats = summarize(values)
            frame_size = full_sizes.get((strategy, str(strip_rows)), "")
            mean_us = stats["mean_us"]
            rows.append(
                {
                    "cohort": cohort.label,
                    "strategy": strategy,
                    "strip_rows": strip_rows,
                    "strip_bytes": strip_bytes,
                    "full_frame_bytes": frame_size,
                    "scope": scope,
                    **stats,
                    "effective_payload_MB_s": frame_size / mean_us if isinstance(frame_size, (int, float)) and isinstance(mean_us, (int, float)) and mean_us > 0 else "",
                }
            )
    return rows


def make_partial_rows(cohorts: Sequence[Cohort]) -> list[dict[str, Any]]:
    rows: list[dict[str, Any]] = []
    for cohort in cohorts:
        for (tag, scope), values in sorted(grouped_samples(cohort).items()):
            if tag != "PRAW":
                continue
            parts = scope.split("|")
            if len(parts) < 4:
                continue
            width, height = int(parts[2]), int(parts[3])
            rows.append(
                {
                    "cohort": cohort.label,
                    "strategy": parts[1],
                    "width": width,
                    "height": height,
                    "bytes": width * height * 2,
                    "scope": scope,
                    **summarize(values),
                }
            )
    return rows


def parse_record_fields(cells: Sequence[str]) -> tuple[str, dict[str, str]]:
    """Extract a leading scope and subsequent key/value fields."""
    scope = ""
    fields: dict[str, str] = {}
    for cell in cells[1:]:
        if "=" in cell:
            key, value = cell.split("=", 1)
            fields[key] = value
        elif not scope:
            scope = cell
    return scope, fields


def make_stress_rows(cohorts: Sequence[Cohort]) -> list[dict[str, Any]]:
    rows: list[dict[str, Any]] = []
    for cohort in cohorts:
        for line_number, line in enumerate(cohort.lines, start=1):
            cells = line.split(",")
            if not cells or cells[0] not in STRESS_TAGS:
                continue
            fields = {key: value for cell in cells[1:] if "=" in cell for key, value in [cell.split("=", 1)]}
            scene = cells[1] if cells[0] == "STRESS_SCENE" and len(cells) > 1 else ""
            if "avg_fps_x100" in fields:
                try:
                    fields["avg_fps"] = f"{int(fields['avg_fps_x100']) / 100:.2f}"
                except ValueError as exc:
                    raise ReportError(f"{cohort.label}: malformed stress FPS at line {line_number}") from exc
            rows.append({"cohort": cohort.label, "record": cells[0], "line_number": line_number, "scene": scene, **fields})
    return rows


def make_resource_rows(cohorts: Sequence[Cohort]) -> list[dict[str, Any]]:
    rows: list[dict[str, Any]] = []
    for cohort in cohorts:
        for line_number, line in enumerate(cohort.lines, start=1):
            cells = line.split(",")
            if not cells or cells[0] not in RESOURCE_TAGS:
                continue
            scope, fields = parse_record_fields(cells)
            rows.append({"cohort": cohort.label, "record": cells[0], "scope": scope, "line_number": line_number, **fields})
    return rows


def make_cohort_rows(cohorts: Sequence[Cohort]) -> list[dict[str, Any]]:
    rows: list[dict[str, Any]] = []
    for cohort in cohorts:
        start = cohort.receipt.get("start_unix")
        end = cohort.receipt.get("end_unix")
        duration = end - start if isinstance(start, (int, float)) and isinstance(end, (int, float)) else ""
        rows.append(
            {
                "cohort": cohort.label,
                "path": str(cohort.path),
                "status": cohort.receipt.get("status", ""),
                "duration_s": duration,
                "firmware_sha256": cohort.receipt.get("firmware_sha256", ""),
                "serial_rx_sha256": cohort.receipt.get("serial_rx_sha256", ""),
                "source_digest": cohort.provenance.get("source_digest", ""),
                "sketch_md5": cohort.provenance.get("sketch_md5", ""),
                "build": cohort.provenance.get("build", ""),
                "model": cohort.identity.get("model", ""),
                "revision": cohort.identity.get("revision", ""),
                **cohort.scene_config,
                "cpu_mhz": cohort.identity.get("cpu_mhz", ""),
                "flash_bytes": cohort.identity.get("flash_bytes", ""),
                "flash_hz": cohort.identity.get("flash_hz", ""),
                "psram_api_bytes": cohort.identity.get("psram_api_bytes", ""),
                "display": cohort.identity.get("display", ""),
                "write_hz": cohort.identity.get("write_hz", ""),
                "profile": cohort.identity.get("profile", ""),
                "opt": cohort.identity.get("opt", ""),
                "idf": cohort.identity.get("idf", ""),
                "completed_commands": " | ".join(str(command) for command in cohort.receipt.get("completed", [])),
            }
        )
    return rows


def markdown_cell(value: Any) -> str:
    if value is None or value == "":
        return "—"
    return str(csv_value(value)).replace("|", "\\|").replace("\n", " ")


def markdown_table(headers: Sequence[str], rows: Iterable[Mapping[str, Any]]) -> str:
    lines = ["| " + " | ".join(headers) + " |", "| " + " | ".join("---" for _ in headers) + " |"]
    found = False
    for row in rows:
        found = True
        lines.append("| " + " | ".join(markdown_cell(row.get(header, "")) for header in headers) + " |")
    if not found:
        lines.append("| " + " | ".join("—" for _ in headers) + " |")
    return "\n".join(lines)


def create_markdown(
    cohorts: Sequence[Cohort], skipped: Sequence[tuple[str, Path]],
    scene_rows: Sequence[Mapping[str, Any]],
    kernel_rows: Sequence[Mapping[str, Any]], lcd_rows: Sequence[Mapping[str, Any]],
    partial_rows: Sequence[Mapping[str, Any]], stress_rows: Sequence[Mapping[str, Any]],
    core_rows: Sequence[Mapping[str, Any]],
    scroll_rows: Sequence[Mapping[str, Any]],
) -> str:
    cohort_headers = ["cohort", "model", "revision", "mode", "rows", "dual_gen", "background_sim", "cpu_mhz", "flash_bytes", "flash_hz", "psram_api_bytes", "display", "opt", "firmware_sha256", "serial_rx_sha256", "source_digest", "build"]
    kernel_headers = ["cohort", "kernel", "size_index", "n", "min_us", "median_us", "p95_us", "p99_us", "max_us", "mean_us"]
    lcd_headers = ["cohort", "strategy", "strip_rows", "strip_bytes", "full_frame_bytes", "n", "min_us", "median_us", "p95_us", "p99_us", "max_us", "mean_us", "effective_payload_MB_s"]
    partial_headers = ["cohort", "width", "height", "bytes", "n", "min_us", "median_us", "p95_us", "p99_us", "max_us", "mean_us"]
    core_headers = ["cohort", "mode", "n", "median_us", "p95_us", "p99_us", "max_us"]
    scroll_headers = ["cohort", "command", "scroll_height", "step_px", "n", "median_us", "p95_us", "p99_us", "max_us"]
    stress_headers = ["cohort", "record", "scene", "frames", "render_us", "elapsed_s", "avg_fps", "stopped", "free", "largest", "lowwater", "heap_free", "heap_largest", "heap_lowwater", "stack_free_bytes"]

    parts = [
        "# Physical envelope campaign report",
        "",
        "Raw timings are parsed from SHA-256-verified `serial-rx.bin` captures whose receipt status is `complete`. Repetitions are pooled only within the same cohort and workload scope. The raw timing summary covers the capture analyzer scopes `KR`, `LCR`, `FR`, `FRC`, `FRB`, `FRW`, `FRI`, `COR`, `SCR`, and `PRAW`; p99 is reported only when pooled n ≥ 100.",
        "",
        "`mode`, `rows`, `dual_gen`, and `background_sim` come from the effective `MODE` and `SCENE_CONTEXT` records within each raw `BEGIN,SCENES` block. Missing raw context remains blank; cohort labels and pre-reboot identity records are not used to infer scene settings. A cohort with SCENES blocks carrying different configurations is rejected to avoid pooling unlike workloads.",
        "",
        "## Cohorts",
        "",
        markdown_table(cohort_headers, make_cohort_rows(cohorts)),
        "",
        "## Scene frame-call timings",
        "",
        markdown_table(["cohort", "scene", "strategy", "mode", "rows", "dual_gen", "background_sim", "frame_n", "frame_min_us", "frame_median_us", "frame_p95_us", "frame_p99_us", "frame_max_us", "frame_mean_us", "compute_median_us", "background_median_us", "submit_wait_median_us"], make_scene_frame_rows(scene_rows)),
        "",
        "`FR` is the retained frame-call time and includes the worker join in the next-state prefetch variant. `FRC` measures main-thread generation plus initial preparation in that variant. `FRB` is the measured background-worker span per frame (zero for non-state modes); it overlaps `FR` and is not additive to `FR` or `FRC`, and a worker span is not a CPU-occupancy measurement. `FRW` is the firmware's API-submission-plus-explicit-wait interval. Exact timing boundaries, checksum work, and yield handling are build-specific; compare source identities before comparing timings. `FRI` is the firmware-reported interval between completed presents and may include scheduler yield and instrumentation according to that source revision. End-to-end FPS is calculated as 1,000,000 / mean raw `FRI` interval; it is not the reciprocal of the median. `FRW` is not pure wire time, and these records do not measure CPU occupancy.",
        "",
        "## Inter-present intervals",
        "",
        markdown_table(["cohort", "scene", "strategy", "mode", "rows", "dual_gen", "background_sim", "interpresent_n", "interpresent_min_us", "interpresent_median_us", "interpresent_p95_us", "interpresent_p99_us", "interpresent_max_us", "interpresent_mean_us", "end_to_end_fps_mean_interval"], make_interpresent_rows(scene_rows)),
        "",
        "## Isolated kernels",
        "",
        markdown_table(kernel_headers, kernel_rows),
        "",
        "Kernel timings are raw `KR` samples pooled across repetitions within each cohort. `size_index` distinguishes the two firmware workload sizes; consult each capture's `KERNEL_CONTEXT` and source revision for dimensions and workload parameters.",
        "",
        "## Single-core and dual-core rendering kernel",
        "",
        markdown_table(core_headers, core_rows),
        "",
        "`COR` is a compute-only 320×64 render comparison. The dual-core interval includes worker notification and join; it does not measure displayed-frame speedup or per-core occupancy.",
        "",
        "## Full-frame LCD transfer sweep",
        "",
        markdown_table(lcd_headers, lcd_rows),
        "",
        "Each LCD sample is a full-frame call path using the listed strip height and strategy. `strip_bytes` is the bytes in one strip; `full_frame_bytes` is the reported frame payload. Effective payload MB/s is derived as full-frame bytes / mean elapsed microseconds; it includes API and completion overhead and is not a separately measured SPI wire rate.",
        "",
        "## Partial display updates",
        "",
        markdown_table(partial_headers, partial_rows),
        "",
        "## Hardware scroll command timing",
        "",
        markdown_table(scroll_headers, scroll_rows),
        "",
        "`SCR` measures ILI9341 scroll-register command completion. It does not establish visible scroll smoothness or general panel scanout timing.",
        "",
        "## Sustained workload checkpoints",
        "",
        markdown_table(stress_headers, stress_rows),
        "",
        "Stress `STRESS` rows are cumulative checkpoints; `STRESS_END` is the final cumulative result. Reported heap and stack values are the values captured at those checkpoints. `STRESS_SCENE` rows preserve each scene's completed-frame count and accumulated render time when emitted.",
        "",
        "## Memory capability and fragmentation records",
        "",
        "Raw `HEAP`, `FRAGMENT`, `HEAP_INTEGRITY`, and `MEM_CONTEXT` records are retained in [`resources.csv`](resources.csv). These include requested capability flags and sampled free/largest/minimum values; they describe each probe window, not a general allocation guarantee.",
        "",
        "## Timing CSV",
        "",
        "All timing scopes and pooled raw-sample summaries are in [`timing_summary.csv`](timing_summary.csv). Specialized tables are in [`scene_frames.csv`](scene_frames.csv), [`interpresent.csv`](interpresent.csv), [`scenes.csv`](scenes.csv), [`kernels.csv`](kernels.csv), [`cores.csv`](cores.csv), [`lcd.csv`](lcd.csv), [`partial.csv`](partial.csv), [`scroll.csv`](scroll.csv), and [`stress.csv`](stress.csv). The scene comparison figure is [`scene-comparison.png`](scene-comparison.png).",
        "",
        "## Receipt exclusions",
        "",
    ]
    if skipped:
        parts.append("Incomplete receipts were excluded before their raw serial captures were opened:")
        parts.append("")
        parts.extend(f"- `{label}` — `{path}`" for label, path in skipped)
    else:
        parts.append("No incomplete cohorts were supplied.")
    parts.extend(["", "## Method limitations", "", "This report summarizes exact serial timing samples; it does not infer CPU cycles, core utilization, display scanout timing, or physical wire occupancy. Different firmware/source identities remain separate cohort rows. Keep each receipt, raw capture, binary identity, and source digest with the report.", ""])
    return "\n".join(parts)


def make_scene_plot(path: Path, cohorts: Sequence[Cohort], scene_rows: Sequence[Mapping[str, Any]]) -> None:
    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
        import numpy as np
    except ImportError as exc:
        raise ReportError("matplotlib and numpy are required to generate scene-comparison.png") from exc

    def strategy_label(value: Any) -> str:
        strategy = str(value).strip().lower()
        if strategy in {"0", "wait-each", "wait_each", "wait"}:
            return "wait-each"
        if strategy in {"1", "pipeline", "pipelined"}:
            return "pipeline"
        return strategy or "unknown"

    scene_order = {scene: index for index, scene in enumerate(("plasma", "interference", "cellular", "feedback"))}
    strategy_order = {strategy: index for index, strategy in enumerate(("wait-each", "pipeline"))}
    observed_categories = {
        (str(row.get("scene", "")), strategy_label(row.get("strategy", "")))
        for row in scene_rows
        if row.get("scene") and row.get("strategy") is not None
    }
    categories = sorted(
        observed_categories,
        key=lambda item: (scene_order.get(item[0], len(scene_order)), item[0], strategy_order.get(item[1], len(strategy_order)), item[1]),
    )
    category_labels = [f"{scene}\n{strategy}" for scene, strategy in categories]
    fig, (ax_frame, ax_cadence) = plt.subplots(2, 1, figsize=(13, 8))
    fig.subplots_adjust(left=0.08, right=0.99, top=0.86, bottom=0.17, hspace=0.2)
    series_by_cohort: dict[str, dict[tuple[str, str], Mapping[str, Any]]] = {}
    for row in scene_rows:
        key = (str(row["scene"]), strategy_label(row["strategy"]))
        series_by_cohort.setdefault(str(row["cohort"]), {})[key] = row
    plotted = False
    cohort_count = max(1, len(cohorts))
    group_width = 0.82
    bar_width = min(0.24, group_width / cohort_count)
    x = np.arange(len(categories), dtype=float)

    for cohort_index, cohort in enumerate(cohorts):
        rows = series_by_cohort.get(cohort.label, {})
        offset = (cohort_index - (cohort_count - 1) / 2) * bar_width
        frame_positions: list[float] = []
        frame_values: list[float] = []
        frame_p95_delta: list[float] = []
        cadence_positions: list[float] = []
        cadence_values: list[float] = []
        for index, category in enumerate(categories):
            row = rows.get(category)
            if not row:
                continue
            median = row.get("frame_median_us")
            p95 = row.get("frame_p95_us")
            e2e = row.get("end_to_end_fps_mean_interval")
            if isinstance(median, (int, float)):
                frame_positions.append(float(x[index] + offset))
                frame_values.append(float(median) / 1000.0)
                frame_p95_delta.append(max(0.0, (float(p95) - float(median)) / 1000.0) if isinstance(p95, (int, float)) else 0.0)
            if isinstance(e2e, (int, float)):
                cadence_positions.append(float(x[index] + offset))
                cadence_values.append(float(e2e))
        if frame_positions or cadence_positions:
            plotted = True
        if frame_positions:
            ax_frame.bar(frame_positions, frame_values, width=bar_width * 0.88, label=cohort.label)
            ax_frame.errorbar(frame_positions, frame_values, yerr=[np.zeros(len(frame_positions)), frame_p95_delta], fmt="none", ecolor="black", capsize=2, linewidth=0.8)
        if cadence_positions:
            ax_cadence.bar(cadence_positions, cadence_values, width=bar_width * 0.88, label=cohort.label)

    ax_frame.set_ylabel("Median scene frame call (ms)")
    ax_frame.set_title("Displayed scene cost and observed end-to-end cadence")
    ax_frame.set_xticks(x, category_labels)
    ax_frame.grid(axis="y", alpha=0.25)
    handles, labels = ax_frame.get_legend_handles_labels()
    if handles:
        fig.legend(handles, labels, loc="upper center", ncol=min(5, len(labels)),
                   bbox_to_anchor=(0.5, 0.995), fontsize="small")
    ax_cadence.set_ylabel("End-to-end FPS (1e6 / mean FRI)")
    ax_cadence.set_xticks(x, category_labels)
    ax_cadence.grid(axis="y", alpha=0.25)
    if not any(isinstance(row.get("frame_median_us"), (int, float)) for row in scene_rows):
        ax_frame.text(0.5, 0.5, "No complete scene frame timing records were supplied", transform=ax_frame.transAxes, ha="center", va="center")
    if not any(isinstance(row.get("end_to_end_fps_mean_interval"), (int, float)) for row in scene_rows):
        ax_cadence.text(0.5, 0.5, "End-to-end FPS requires FRI raw samples", transform=ax_cadence.transAxes, ha="center", va="center")
    fig.text(0.01, 0.025, "Whiskers show p95 above median. FRI boundaries follow the source revision recorded for each cohort; derived FPS uses 1e6 / mean FRI interval. Neither plot is CPU occupancy or pure wire time.", fontsize=8)
    fig.savefig(path, dpi=160)
    plt.close(fig)


def parse_cohort_arg(argument: str) -> tuple[str, Path]:
    if "=" not in argument:
        raise argparse.ArgumentTypeError("cohort must be LABEL=PATH")
    label, raw_path = argument.split("=", 1)
    if not label.strip() or not raw_path.strip():
        raise argparse.ArgumentTypeError("cohort label and path must be non-empty")
    return label.strip(), Path(raw_path).expanduser()


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cohort", action="append", type=parse_cohort_arg, required=True, metavar="LABEL=PATH", help="Complete capture directory; repeat to compare cohorts")
    parser.add_argument("--output", type=Path, required=True, help="Directory for derived CSV, Markdown, and PNG reports")
    args = parser.parse_args(argv)

    labels = [label for label, _ in args.cohort]
    if len(set(labels)) != len(labels):
        parser.error("cohort labels must be unique")

    cohorts: list[Cohort] = []
    skipped: list[tuple[str, Path]] = []
    try:
        for label, path in args.cohort:
            cohort = load_complete_cohort(label, path)
            if cohort is None:
                skipped.append((label, path))
                print(f"Skipped incomplete cohort {label}: {path}", file=sys.stderr)
            else:
                cohorts.append(cohort)
        if not cohorts:
            raise ReportError("no complete cohorts were supplied; no raw captures were admitted")

        output = args.output.expanduser()
        output.mkdir(parents=True, exist_ok=True)
        timing_rows = make_timing_rows(cohorts)
        scene_rows = make_scene_rows(cohorts)
        scene_frame_rows = make_scene_frame_rows(scene_rows)
        interpresent_rows = make_interpresent_rows(scene_rows)
        kernel_rows = make_kernel_rows(cohorts)
        core_rows = make_core_rows(cohorts)
        scroll_rows = make_scroll_rows(cohorts)
        lcd_rows = make_lcd_rows(cohorts)
        partial_rows = make_partial_rows(cohorts)
        stress_rows = make_stress_rows(cohorts)
        resource_rows = make_resource_rows(cohorts)
        cohort_rows = make_cohort_rows(cohorts)

        write_csv(output / "timing_summary.csv", ["cohort", "tag", "scope", "n", "min_us", "median_us", "p95_us", "p99_us", "max_us", "mean_us"], timing_rows)
        write_csv(output / "scene_frames.csv", ["cohort", "scene", "strategy", "mode", "rows", "dual_gen", "background_sim", "frame_n", "frame_min_us", "frame_median_us", "frame_p95_us", "frame_p99_us", "frame_max_us", "frame_mean_us", "compute_median_us", "background_median_us", "submit_wait_median_us"], scene_frame_rows)
        write_csv(output / "interpresent.csv", ["cohort", "scene", "strategy", "mode", "rows", "dual_gen", "background_sim", "interpresent_n", "interpresent_min_us", "interpresent_median_us", "interpresent_p95_us", "interpresent_p99_us", "interpresent_max_us", "interpresent_mean_us", "end_to_end_fps_mean_interval"], interpresent_rows)
        write_csv(output / "scenes.csv", ["cohort", "scene", "strategy", "mode", "rows", "dual_gen", "background_sim", "frame_n", "frame_min_us", "frame_median_us", "frame_p95_us", "frame_p99_us", "frame_max_us", "frame_mean_us", "compute_median_us", "background_median_us", "submit_wait_median_us", "interpresent_n", "interpresent_mean_us", "end_to_end_fps_mean_interval"], scene_rows)
        write_csv(output / "kernels.csv", ["cohort", "kernel", "size_index", "scope", "n", "min_us", "median_us", "p95_us", "p99_us", "max_us", "mean_us"], kernel_rows)
        write_csv(output / "cores.csv", ["cohort", "mode", "scope", "n", "min_us", "median_us", "p95_us", "p99_us", "max_us", "mean_us"], core_rows)
        write_csv(output / "lcd.csv", ["cohort", "strategy", "strip_rows", "strip_bytes", "full_frame_bytes", "scope", "n", "min_us", "median_us", "p95_us", "p99_us", "max_us", "mean_us", "effective_payload_MB_s"], lcd_rows)
        write_csv(output / "partial.csv", ["cohort", "strategy", "width", "height", "bytes", "scope", "n", "min_us", "median_us", "p95_us", "p99_us", "max_us", "mean_us"], partial_rows)
        write_csv(output / "scroll.csv", ["cohort", "command", "scroll_height", "step_px", "scope", "n", "min_us", "median_us", "p95_us", "p99_us", "max_us", "mean_us"], scroll_rows)
        stress_fields = ["cohort", "record", "line_number", "scene", "frames", "render_us", "elapsed_s", "avg_fps_x100", "avg_fps", "stopped", "free", "largest", "lowwater", "heap_free", "heap_largest", "heap_lowwater", "stack_free_bytes"]
        write_csv(output / "stress.csv", stress_fields, stress_rows)
        resource_key_fields = ["cohort", "record", "scope", "line_number"]
        resource_fields = resource_key_fields + sorted(
            {key for row in resource_rows for key in row}.difference(resource_key_fields)
        )
        write_csv(output / "resources.csv", resource_fields, resource_rows)
        write_csv(output / "cohorts.csv", list(cohort_rows[0].keys()) if cohort_rows else [], cohort_rows)

        markdown = create_markdown(cohorts, skipped, scene_rows, kernel_rows, lcd_rows, partial_rows, stress_rows, core_rows, scroll_rows)
        (output / "report.md").write_text(markdown, encoding="utf-8")
        make_scene_plot(output / "scene-comparison.png", cohorts, scene_rows)
    except ReportError as exc:
        print(f"campaign_report: {exc}", file=sys.stderr)
        return 2
    except OSError as exc:
        print(f"campaign_report: output or input I/O error: {exc}", file=sys.stderr)
        return 2

    print(f"Wrote campaign report for {len(cohorts)} complete cohort(s) to {args.output}")
    if skipped:
        print(f"Excluded {len(skipped)} incomplete cohort(s)", file=sys.stderr)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
