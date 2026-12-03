#!/usr/bin/env python3
"""Validate the retained COM28 post-reset PFX baseline and scale cohort."""

from __future__ import annotations

import csv
import hashlib
import json
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
EVIDENCE = ROOT / "evidence" / "retro-pfx-lowwork-002"
BASELINE_RUN = EVIDENCE / "physical-baseline-post-reset-001"
SCALE_RUN = EVIDENCE / "physical-scale-sweep-post-reset-001"
LIVE_RUN = EVIDENCE / "live-modulation-post-reset-001"
HUE_RUN = EVIDENCE / "physical-hue-sweep-post-reset-001"
SPEED_RUN = EVIDENCE / "physical-speed-sweep-post-reset-001"
FIRMWARE_SHA256 = "52994501c944adfd5f9ac0341f64657d43f844b0a660efa29f3df06caf15644e"
BASE_PARAMETERS = {
    "phase": 0,
    "speed": 8,
    "hue": 128,
    "scale_q8": 512,
    "layers": 1,
    "blend": 3,
    "detail": 1,
}
SCALES = (64, 304, 544, 784, 1024)


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def require(condition: bool, message: str) -> None:
    if not condition:
        raise ValueError(message)


def load_json(path: Path) -> dict:
    return json.loads(path.read_text(encoding="utf-8"))


def load_rows(path: Path) -> list[dict]:
    with path.open(newline="", encoding="utf-8") as stream:
        return list(csv.DictReader(stream))


def validate_capture(directory: Path) -> tuple[dict, dict, list[dict]]:
    receipt = load_json(directory / "receipt.json")
    summary = load_json(directory / "summary.json")
    rows = load_rows(directory / "results.csv")
    require(receipt.get("status") == "complete", f"incomplete receipt: {directory}")
    require(receipt.get("port") == "COM28", f"unexpected port in {directory}")
    require(receipt.get("firmware_sha256") == FIRMWARE_SHA256, f"wrong firmware in {directory}")
    require(summary.get("firmware_sha256") == FIRMWARE_SHA256, f"wrong summary firmware in {directory}")
    require(summary.get("raw_sample_count") == len(rows) * 120, f"raw sample count mismatch in {directory}")
    require(sha256(directory / "serial-rx.bin") == summary.get("serial_rx_sha256"),
            f"serial RX hash mismatch in {directory}")
    require(int(summary.get("snapshot_count", -1)) == len(list((directory / "snapshots").glob("*.json"))),
            f"snapshot count mismatch in {directory}")
    transport = summary.get("transport", {})
    require(transport == {"transfer": "stream", "rows": 16, "pipe": 1},
            f"unexpected transport in {directory}: {transport}")
    for row in rows:
        require(int(row["frames"]) == 120, f"wrong frame count in {directory}")
        require(int(row["heap_integrity"]) == 1, f"heap-integrity failure in {directory}")
        require(row["target_pass_p95"] == "True", f"29 fps target miss in {directory}")
    return receipt, summary, rows


def validate_snapshot(directory: Path, record_path: Path) -> dict:
    record = load_json(record_path)
    raw_path = directory / "snapshots" / record["rgb565le"]
    png_path = directory / "snapshots" / record["png"]
    require(sha256(raw_path) == record["rgb565le_sha256"], f"RGB565 snapshot hash mismatch: {raw_path}")
    require(sha256(png_path) == record["png_sha256"], f"PNG snapshot hash mismatch: {png_path}")
    require(record.get("classification") == "LCD controller GRAM readback; not a camera photograph",
            f"unexpected snapshot classification: {record_path}")
    return record


def validate_baseline() -> dict:
    _, summary, rows = validate_capture(BASELINE_RUN)
    require(len(rows) == 5, "baseline must contain five measured repeats")
    require(all({key: int(row[key]) for key in BASE_PARAMETERS} == BASE_PARAMETERS for row in rows),
            "baseline tuple changed")
    require(len({row["frame_hash"] for row in rows}) == 1, "baseline frame hashes are not stable")
    snapshots = [validate_snapshot(BASELINE_RUN, path)
                 for path in sorted((BASELINE_RUN / "snapshots").glob("*.json"))]
    require(len(snapshots) == 2, "baseline needs paired before/after snapshots")
    require({item["stage"] for item in snapshots} == {"before", "after"}, "baseline snapshot stages missing")
    require(len({item["rgb565le_sha256"] for item in snapshots}) == 1,
            "baseline before/after RGB565 readbacks differ")
    require(len({item["png_sha256"] for item in snapshots}) == 1,
            "baseline before/after PNG images differ")
    require(all(item["params"] == BASE_PARAMETERS for item in snapshots), "baseline snapshot parameters differ")
    return {
        "runs": len(rows),
        "interval_p95_us_min": min(int(row["interval_p95_us"]) for row in rows),
        "interval_p95_us_max": max(int(row["interval_p95_us"]) for row in rows),
        "frame_hash": rows[0]["frame_hash"],
        "gram_sha256": snapshots[0]["rgb565le_sha256"],
        "raw_serial_sha256": summary["serial_rx_sha256"],
    }


def validate_scale_sweep() -> dict:
    _, summary, rows = validate_capture(SCALE_RUN)
    require(len(rows) == 15, "scale sweep must contain 15 measured repeats")
    require(summary.get("target_fps") == 29, "unexpected scale sweep target")
    groups: dict[int, list[dict]] = {}
    for row in rows:
        scale = int(row["scale_q8"])
        require(scale in SCALES, f"unexpected scale value: {scale}")
        for key, expected in BASE_PARAMETERS.items():
            expected = scale if key == "scale_q8" else expected
            require(int(row[key]) == expected, f"unexpected {key} at scale {scale}")
        groups.setdefault(scale, []).append(row)
    require(tuple(sorted(groups)) == SCALES, "scale sweep values missing or reordered")
    require(all(len(group) == 3 for group in groups.values()), "each scale needs three repeats")
    require(len({group[0]["frame_hash"] for group in groups.values()}) == len(SCALES),
            "scale settings did not produce distinct frame hashes")
    snapshots = [validate_snapshot(SCALE_RUN, path)
                 for path in sorted((SCALE_RUN / "snapshots").glob("*.json"))]
    require(len(snapshots) == len(SCALES), "scale sweep needs one GRAM snapshot per setting")
    require([item["params"]["scale_q8"] for item in snapshots] == list(SCALES),
            "snapshot scale values do not match the sweep")
    for item in snapshots:
        expected = {**BASE_PARAMETERS, "scale_q8": item["params"]["scale_q8"]}
        require(item["params"] == expected, "scale snapshot parameters changed")
    return {
        "scales_q8": list(SCALES),
        "runs": len(rows),
        "interval_p95_us_min": min(int(row["interval_p95_us"]) for row in rows),
        "interval_p95_us_max": max(int(row["interval_p95_us"]) for row in rows),
        "frame_hashes": {str(scale): groups[scale][0]["frame_hash"] for scale in SCALES},
        "gram_sha256": {str(item["params"]["scale_q8"]): item["rgb565le_sha256"] for item in snapshots},
        "raw_serial_sha256": summary["serial_rx_sha256"],
    }


def validate_live_updates() -> dict:
    receipt = load_json(LIVE_RUN / "receipt.json")
    compact = load_json(LIVE_RUN / "live-updates.json")
    require(receipt.get("status") == "complete", "live-update receipt is incomplete")
    require(receipt.get("mode") == "live_updates", "capture is not a live-update run")
    require(receipt.get("port") == "COM28", "unexpected live-update port")
    require(receipt.get("firmware_sha256") == FIRMWARE_SHA256, "wrong live-update firmware")
    require(receipt.get("end_state") == "live_pfx", "PFX was not left active")
    require(sha256(LIVE_RUN / "serial-rx.bin") == receipt.get("serial_rx_sha256"),
            "live-update serial RX hash mismatch")
    updates = receipt.get("live_updates", [])
    expected = [
        ("hue", 0), ("hue", 64), ("hue", 128), ("hue", 192), ("hue", 255),
        ("scale_q8", 64), ("scale_q8", 512), ("scale_q8", 1024),
        ("speed", 0), ("speed", 4), ("speed", 8),
        ("scale_q8", 544), ("hue", 192),
    ]
    require([(item.get("name"), item.get("value")) for item in updates] == expected,
            "live-update sequence differs")
    for item in updates:
        require(item.get("after", {}).get("active") == "1", "PFX stopped after a parameter write")
        require(item.get("settled", {}).get("active") == "1", "PFX stopped during settle")
        require(item.get("settle_tick_delta") == 30, "unexpected tick advance during one-second settle")
        require(item.get("ack", "").startswith("OK,PFX_SET,"), "missing PFX_SET acknowledgment")
        require(float(item.get("set_round_trip_ms", 0)) > 0, "invalid SET round-trip time")
    final = receipt.get("final_snapshot", {})
    require(final.get("params") == {
        "phase": 0, "speed": 8, "hue": 192, "scale_q8": 544,
        "layers": 1, "blend": 3, "detail": 1,
    }, "final live tuple differs")
    require(compact.get("serial_rx_sha256") == receipt.get("serial_rx_sha256"),
            "compact live-update report raw hash mismatch")
    snapshot_path = LIVE_RUN / "snapshots" / f"{final['png'][:-4]}.json"
    snapshot = validate_snapshot(LIVE_RUN, snapshot_path)
    require(snapshot.get("rgb565le_sha256") == final.get("rgb565le_sha256"),
            "final live snapshot metadata differs")
    latencies = [float(item["set_round_trip_ms"]) for item in updates]
    return {
        "updates": len(updates),
        "tick_delta_per_one_second_settle": 30,
        "set_round_trip_ms_min": round(min(latencies), 3),
        "set_round_trip_ms_max": round(max(latencies), 3),
        "end_state": receipt["end_state"],
        "final_tuple": final["params"],
        "final_gram_sha256": snapshot["rgb565le_sha256"],
        "raw_serial_sha256": receipt["serial_rx_sha256"],
    }


def validate_hue_sweep() -> dict:
    _, summary, rows = validate_capture(HUE_RUN)
    hues = (0, 63, 126, 189, 252)
    require(len(rows) == len(hues) * 3, "hue sweep must contain 15 measured repeats")
    require(summary.get("target_fps") == 29, "unexpected hue sweep target")
    groups: dict[int, list[dict]] = {}
    for row in rows:
        hue = int(row["hue"])
        require(hue in hues, f"unexpected hue value: {hue}")
        for key, expected in BASE_PARAMETERS.items():
            expected = 544 if key == "scale_q8" else expected
            expected = hue if key == "hue" else expected
            require(int(row[key]) == expected, f"unexpected {key} at hue {hue}")
        groups.setdefault(hue, []).append(row)
    require(tuple(sorted(groups)) == hues, "hue sweep values missing or reordered")
    require(all(len(group) == 3 for group in groups.values()), "each hue needs three repeats")
    require(len({group[0]["frame_hash"] for group in groups.values()}) == len(hues),
            "hue settings did not produce distinct frame hashes")
    snapshots = [validate_snapshot(HUE_RUN, path)
                 for path in sorted((HUE_RUN / "snapshots").glob("*.json"))]
    require(len(snapshots) == len(hues), "hue sweep needs one GRAM snapshot per setting")
    require([item["params"]["hue"] for item in snapshots] == list(hues),
            "snapshot hue values do not match the sweep")
    for item in snapshots:
        expected = {**BASE_PARAMETERS, "scale_q8": 544, "hue": item["params"]["hue"]}
        require(item["params"] == expected, "hue snapshot parameters differ")
    return {
        "hues": list(hues),
        "runs": len(rows),
        "interval_p95_us_min": min(int(row["interval_p95_us"]) for row in rows),
        "interval_p95_us_max": max(int(row["interval_p95_us"]) for row in rows),
        "frame_hashes": {str(hue): groups[hue][0]["frame_hash"] for hue in hues},
        "gram_sha256": {str(item["params"]["hue"]): item["rgb565le_sha256"] for item in snapshots},
        "raw_serial_sha256": summary["serial_rx_sha256"],
    }


def validate_speed_sweep() -> dict:
    _, summary, rows = validate_capture(SPEED_RUN)
    speeds = (0, 4, 8)
    require(len(rows) == len(speeds) * 5, "speed sweep must contain 15 measured repeats")
    require(summary.get("target_fps") == 29, "unexpected speed sweep target")
    groups: dict[int, list[dict]] = {}
    for row in rows:
        speed = int(row["speed"])
        require(speed in speeds, f"unexpected speed value: {speed}")
        expected = {
            "phase": 0, "speed": speed, "hue": 192, "scale_q8": 544,
            "layers": 1, "blend": 3, "detail": 1,
        }
        require(all(int(row[key]) == value for key, value in expected.items()),
                f"unexpected parameters at speed {speed}")
        groups.setdefault(speed, []).append(row)
    require(tuple(sorted(groups)) == speeds, "speed sweep values missing or reordered")
    require(all(len(group) == 5 for group in groups.values()), "each speed needs five repeats")
    require(len({group[0]["frame_hash"] for group in groups.values()}) == len(speeds),
            "speed settings did not produce distinct frame hashes")
    snapshots = [validate_snapshot(SPEED_RUN, path)
                 for path in sorted((SPEED_RUN / "snapshots").glob("*.json"))]
    require(len(snapshots) == len(speeds), "speed sweep needs one GRAM snapshot per setting")
    require([item["params"]["speed"] for item in snapshots] == list(speeds),
            "snapshot speeds do not match the sweep")
    for item in snapshots:
        expected = {
            "phase": 0, "speed": item["params"]["speed"], "hue": 192,
            "scale_q8": 544, "layers": 1, "blend": 3, "detail": 1,
        }
        require(item["params"] == expected, "speed snapshot parameters differ")
    return {
        "speeds": list(speeds),
        "runs": len(rows),
        "interval_p95_us_min": min(int(row["interval_p95_us"]) for row in rows),
        "interval_p95_us_max": max(int(row["interval_p95_us"]) for row in rows),
        "frame_hashes": {str(speed): groups[speed][0]["frame_hash"] for speed in speeds},
        "gram_sha256": {str(item["params"]["speed"]): item["rgb565le_sha256"] for item in snapshots},
        "raw_serial_sha256": summary["serial_rx_sha256"],
    }


def main() -> None:
    result = {
        "baseline": validate_baseline(),
        "scale_sweep": validate_scale_sweep(),
        "live_updates": validate_live_updates(),
        "hue_sweep": validate_hue_sweep(),
        "speed_sweep": validate_speed_sweep(),
        "result": "PASS",
    }
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
