#!/usr/bin/env python3
"""Verify the retained PFX low-work candidate 002 physical evidence."""

from __future__ import annotations

import csv
import hashlib
import json
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
EVIDENCE = ROOT / "evidence" / "retro-pfx-lowwork-002"
FIRMWARE_SHA256 = "9cf57d3dd401e3621ee680fe119effbe59d5312d37f1d71f7fd7a71f0d35fefe"
BASE = {
    "phase": 0,
    "speed": 8,
    "hue": 128,
    "scale_q8": 512,
    "layers": 1,
    "blend": 3,
    "detail": 1,
}


def require(condition: bool, message: str) -> None:
    if not condition:
        raise ValueError(message)


def read_json(path: Path) -> dict:
    return json.loads(path.read_text(encoding="utf-8"))


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def csv_rows(path: Path) -> list[dict[str, str]]:
    with path.open(newline="", encoding="utf-8") as stream:
        return list(csv.DictReader(stream))


def verify_capture(name: str, repetitions: int, transport: dict) -> tuple[dict, list[dict[str, str]]]:
    directory = EVIDENCE / name
    receipt = read_json(directory / "receipt.json")
    summary = read_json(directory / "summary.json")
    rows = csv_rows(directory / "results.csv")
    require(receipt.get("status") == "complete", f"incomplete capture: {name}")
    require(receipt.get("port") == "COM28", f"wrong port: {name}")
    require(receipt.get("firmware_sha256") == FIRMWARE_SHA256, f"wrong receipt image: {name}")
    require(summary.get("firmware_sha256") == FIRMWARE_SHA256, f"wrong summary image: {name}")
    require(summary.get("target_fps") == 30, f"wrong FPS target: {name}")
    require(summary.get("transport") == transport, f"wrong transport: {name}")
    require(len(rows) == repetitions, f"wrong repeat count: {name}")
    require(summary.get("measurements") == repetitions, f"wrong summary repeat count: {name}")
    require(summary.get("raw_sample_count") == repetitions * 120, f"wrong sample count: {name}")
    require(sha256(directory / "serial-rx.bin") == summary.get("serial_rx_sha256"),
            f"serial capture hash mismatch: {name}")
    require(all(int(row["frames"]) == 120 for row in rows), f"wrong frame count: {name}")
    require(all(int(row["heap_integrity"]) == 1 for row in rows), f"heap-integrity error: {name}")
    require(int(summary.get("p95_passes", -1)) == sum(
        int(row["interval_p95_us"]) <= 1_000_000 // 30 for row in rows
    ), f"p95 pass count mismatch: {name}")
    snapshots = sorted((directory / "snapshots").glob("*.json"))
    require(int(summary.get("snapshot_count", -1)) == len(snapshots),
            f"snapshot count mismatch: {name}")
    for meta_path in snapshots:
        meta = read_json(meta_path)
        raw = directory / "snapshots" / meta["rgb565le"]
        png = directory / "snapshots" / meta["png"]
        require(sha256(raw) == meta.get("rgb565le_sha256"), f"GRAM hash mismatch: {raw}")
        require(sha256(png) == meta.get("png_sha256"), f"PNG hash mismatch: {png}")
        require(meta.get("classification") == "LCD controller GRAM readback; not a camera photograph",
                f"unexpected image classification: {meta_path}")
    return summary, rows


def verify_fixed_tuple(rows: list[dict[str, str]], **changes: int) -> None:
    expected = {**BASE, **changes}
    for row in rows:
        actual = {key: int(row[key]) for key in expected}
        require(actual == expected, f"unexpected parameters: {actual} != {expected}")


def verify_grouped_sweep(name: str, parameter: str, values: tuple[int, ...], per_value: int) -> dict:
    summary, rows = verify_capture(name, len(values) * per_value,
                                   {"transfer": "stream", "rows": 16, "pipe": 1})
    groups: dict[int, list[dict[str, str]]] = {value: [] for value in values}
    for row in rows:
        value = int(row[parameter])
        require(value in groups, f"unexpected {parameter} in {name}: {value}")
        expected = {**BASE, parameter: value}
        verify_fixed_tuple([row], **expected)
        groups[value].append(row)
    require(all(len(group) == per_value for group in groups.values()),
            f"repeat count differs by {parameter} in {name}")
    require(all(len({row["frame_hash"] for row in group}) == 1 for group in groups.values()),
            f"frame hash is unstable within a {parameter} value in {name}")
    require(len({group[0]["frame_hash"] for group in groups.values()}) == len(values),
            f"{parameter} values do not produce distinct images in {name}")
    return {
        "capture": name,
        "parameter": parameter,
        "values": list(values),
        "interval_p95_us": {
            str(value): [min(int(row["interval_p95_us"]) for row in groups[value]),
                         max(int(row["interval_p95_us"]) for row in groups[value])]
            for value in values
        },
        "frame_hashes": {str(value): groups[value][0]["frame_hash"] for value in values},
        "p95_passes": summary["p95_passes"],
    }


def verify_ab() -> dict:
    summary, rows = verify_capture("physical-ab-002", 5,
                                   {"transfer": "stream", "rows": 16, "pipe": 1})
    verify_fixed_tuple(rows)
    require(summary.get("p95_passes") == 5, "candidate A/B missed the 30 fps p95 target")
    require({row["frame_hash"] for row in rows} == {"9ec29442"}, "candidate frame differs from incumbent")
    snapshots = [read_json(path) for path in sorted((EVIDENCE / "physical-ab-002" / "snapshots").glob("*.json"))]
    require(len(snapshots) == 2 and {item.get("stage") for item in snapshots} == {"before", "after"},
            "candidate A/B needs paired GRAM captures")
    require(len({item.get("rgb565le_sha256") for item in snapshots}) == 1,
            "candidate before/after GRAM differs")
    baseline = [read_json(path) for path in sorted((EVIDENCE / "physical-baseline-post-reset-001" / "snapshots").glob("*.json"))]
    require(snapshots[0].get("rgb565le_sha256") == baseline[0].get("rgb565le_sha256"),
            "candidate GRAM differs from incumbent baseline")
    return {
        "repetitions": len(rows),
        "interval_p95_us": [min(int(row["interval_p95_us"]) for row in rows),
                             max(int(row["interval_p95_us"]) for row in rows)],
        "frame_hash": rows[0]["frame_hash"],
        "gram_sha256": snapshots[0]["rgb565le_sha256"],
        "raw_serial_sha256": summary["serial_rx_sha256"],
    }


def verify_post_soak() -> dict:
    summary, rows = verify_capture("post-soak-requalification-001", 20,
                                   {"transfer": "stream", "rows": 16, "pipe": 1})
    verify_fixed_tuple(rows)
    require(summary.get("p95_passes") == 20, "post-soak cohort missed the 30 fps p95 target")
    require({row["frame_hash"] for row in rows} == {"9ec29442"},
            "post-soak frame differs from the qualified output")
    snapshots = [read_json(path) for path in sorted(
        (EVIDENCE / "post-soak-requalification-001" / "snapshots").glob("*.json"))]
    require(len(snapshots) == 2 and {item.get("stage") for item in snapshots} == {"before", "after"},
            "post-soak cohort needs paired GRAM captures")
    require(len({item.get("rgb565le_sha256") for item in snapshots}) == 1,
            "post-soak before/after GRAM differs")
    return {
        "repetitions": len(rows),
        "interval_p95_us": [min(int(row["interval_p95_us"]) for row in rows),
                             max(int(row["interval_p95_us"]) for row in rows)],
        "p95_passes": summary["p95_passes"],
        "frame_hash": rows[0]["frame_hash"],
        "heap_free_bytes": sorted({int(row["heap_free"]) for row in rows}),
        "largest_heap_block_bytes": sorted({int(row["heap_largest"]) for row in rows}),
        "heap_min_free_bytes": sorted({int(row["heap_min_free"]) for row in rows}),
        "gram_sha256": snapshots[0]["rgb565le_sha256"],
        "raw_serial_sha256": summary["serial_rx_sha256"],
    }


def verify_transport_screens() -> list[dict]:
    screens = (
        ("transport-screen-stream4-pipe1-001", "stream", 4, 1, 30_893),
        ("transport-screen-stream8-pipe1-001", "stream", 8, 1, 30_813),
        ("transport-screen-stream16-pipe0-001", "stream", 16, 0, 32_080),
        ("transport-screen-direct16-pipe0-001", "direct", 16, 0, 32_121),
        ("transport-screen-legacy16-pipe0-001", "legacy", 16, 0, 45_559),
    )
    output = []
    for name, transfer, row_count, pipe, expected_p95 in screens:
        summary, rows = verify_capture(name, 3, {"transfer": transfer, "rows": row_count, "pipe": pipe})
        require(all(int(row["interval_p95_us"]) == expected_p95 for row in rows),
                f"transport p95 changed: {name}")
        require({row["frame_hash"] for row in rows} == {"9ec29442"},
                f"transport changed the rendered image: {name}")
        output.append({"capture": name, "interval_p95_us": expected_p95,
                       "p95_passes": summary["p95_passes"]})
    return output


def verify_live_soak() -> dict:
    directory = EVIDENCE / "physical-live-soak-600s-001"
    receipt = read_json(directory / "receipt.json")
    require(receipt.get("status") == "complete", "10-minute live-soak capture is incomplete")
    require(receipt.get("port") == "COM28", "wrong live-soak port")
    require(receipt.get("firmware_sha256") == FIRMWARE_SHA256, "wrong live-soak image")
    require(receipt.get("end_state") == "live_pfx", "PFX was not left active after soak")
    require(int(receipt.get("initial_params", {}).get("speed", -1)) == 8,
            "live soak did not run at speed 8")
    require(int(receipt.get("initial_params", {}).get("layers", -1)) == 1,
            "live soak did not use one layer")
    updates = receipt.get("live_updates", [])
    require(len(updates) == 1 and updates[0].get("name") == "phase" and updates[0].get("value") == 1,
            "unexpected live-soak control update")
    tick_delta = int(updates[0].get("settle_tick_delta", -1))
    require(18_000 <= tick_delta <= 20_400, f"unexpected ten-minute live tick advance: {tick_delta}")
    require(updates[0].get("settled", {}).get("active") == "1", "PFX stopped during live soak")
    require(sha256(directory / "serial-rx.bin") == receipt.get("serial_rx_sha256"),
            "live-soak serial hash mismatch")
    final = receipt.get("final_snapshot", {})
    require(final.get("stage") == "after", "live-soak final GRAM snapshot missing")
    return {"tick_delta": tick_delta, "final_tuple": final.get("params"),
            "gram_sha256": final.get("rgb565le_sha256"), "raw_serial_sha256": receipt["serial_rx_sha256"]}


def verify_live_modulation() -> dict:
    directory = EVIDENCE / "candidate-live-modulation-001"
    receipt = read_json(directory / "receipt.json")
    require(receipt.get("status") == "complete", "live modulation receipt is incomplete")
    require(receipt.get("port") == "COM28", "wrong live modulation port")
    require(receipt.get("firmware_sha256") == FIRMWARE_SHA256, "wrong live modulation image")
    require(receipt.get("end_state") == "live_pfx", "renderer was not left live after modulation")
    require(sha256(directory / "serial-rx.bin") == receipt.get("serial_rx_sha256"),
            "live modulation serial hash mismatch")
    expected = [("phase", 8192), ("hue", 240), ("scale_q8", 768), ("speed", 4)]
    updates = receipt.get("live_updates", [])
    require([(item.get("name"), item.get("value")) for item in updates] == expected,
            "live modulation sequence differs")
    gram_hashes = []
    for item in updates:
        require(item.get("after", {}).get("active") == "1", "renderer stopped after a live write")
        require(item.get("settled", {}).get("active") == "1", "renderer stopped during live settle")
        require(item.get("settle_tick_delta") == 33, "unexpected live modulation tick advance")
        require(item.get("ack", "").startswith("OK,PFX_SET,"), "missing live SET acknowledgment")
        require(float(item.get("set_round_trip_ms", 0)) > 0, "invalid live SET latency")
        snapshot = item.get("snapshot", {})
        raw = directory / "snapshots" / snapshot["rgb565le"]
        png = directory / "snapshots" / snapshot["png"]
        require(sha256(raw) == snapshot.get("rgb565le_sha256"), "live GRAM image hash mismatch")
        require(sha256(png) == snapshot.get("png_sha256"), "live GRAM PNG hash mismatch")
        gram_hashes.append(snapshot.get("rgb565le_sha256"))
    require(len(set(gram_hashes)) == len(expected), "live parameter updates did not produce distinct images")
    return {"updates": len(updates), "distinct_gram_images": len(set(gram_hashes)),
            "final_tuple": updates[-1]["settled"]["values"],
            "raw_serial_sha256": receipt["serial_rx_sha256"]}


def verify_candidate_parameter_controls() -> dict:
    scale = verify_grouped_sweep("candidate-scale-sweep-001", "scale_q8",
                                 (64, 304, 544, 784, 1024), 3)
    hue = verify_grouped_sweep("candidate-hue-sweep-001", "hue",
                               (0, 63, 126, 189, 252), 3)
    speed = verify_grouped_sweep("candidate-speed-sweep-001", "speed", (0, 4, 8), 3)
    require(scale["p95_passes"] == 15, "candidate scale sweep missed 30 fps")
    require(hue["p95_passes"] == 15, "candidate hue sweep missed 30 fps")
    require(speed["p95_passes"] == 9, "candidate speed sweep missed 30 fps")

    incumbent_rows = csv_rows(EVIDENCE / "physical-scale-sweep-post-reset-001" / "results.csv")
    incumbent_hashes = {
        str(value): next(row["frame_hash"] for row in incumbent_rows if int(row["scale_q8"]) == value)
        for value in (64, 304, 544, 784, 1024)
    }
    require(scale["frame_hashes"] == incumbent_hashes,
            "candidate scale output differs from incumbent on a tested scale")
    return {"scale": scale, "hue": hue, "speed": speed,
            "candidate_scale_matches_incumbent": True}


def main() -> None:
    firmware = EVIDENCE / "firmware-o3.bin"
    manifest = read_json(EVIDENCE / "build-manifest.json")
    require(sha256(firmware) == FIRMWARE_SHA256, "candidate image hash differs from build manifest")
    require(manifest.get("images", {}).get("O3", {}).get("sha256") == FIRMWARE_SHA256,
            "build manifest O3 image hash differs")
    archive = EVIDENCE / manifest["source_archive"]["file"]
    require(sha256(archive) == manifest["source_archive"]["sha256"],
            "source-input archive hash differs from build manifest")
    flash_log = (EVIDENCE / "flash-lowwork-002-guarded-002.log").read_text(encoding="utf-8", errors="replace")
    require("b8:bb:11:82:b2:24" in flash_log, "flash record does not show mission MAC")
    require("ESP32-D0WD-V3" in flash_log, "flash record does not identify classic ESP32")
    require("0x00010000" in flash_log and "Wrote 597856 bytes" in flash_log,
            "flash record is not the expected application-only write")
    require("Hash of data verified." in flash_log, "flash record lacks esptool hash verification")
    require(manifest.get("physical_ab", {}).get("frame_hash") == "9ec29442",
            "build manifest A/B record missing")
    result = {
        "candidate_ab": verify_ab(),
        "post_soak_requalification": verify_post_soak(),
        "transport": verify_transport_screens(),
        "layers": verify_grouped_sweep("workload-screen-layers-001", "layers", (1, 2, 3, 4), 5),
        "detail": verify_grouped_sweep("workload-screen-detail-001", "detail", (1, 2, 3, 4), 5),
        "blend": verify_grouped_sweep("workload-screen-blend-001", "blend", (0, 1, 2, 3), 5),
        "live_soak": verify_live_soak(),
        "live_modulation": verify_live_modulation(),
        "parameter_controls": verify_candidate_parameter_controls(),
        "result": "PASS",
    }
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
