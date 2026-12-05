"""Read-only COM28 horizon-control A/B and paused-setting check.

This script never flashes, resets, toggles modem lines, or opens another port.
It validates the installed OTA source/image identity before issuing settings.
"""
from __future__ import annotations

from datetime import datetime, timezone
import hashlib
import json
import math
from pathlib import Path
import statistics
import time

import serial

ROOT = Path(__file__).resolve().parents[4]
OUT = Path(__file__).resolve().parent
PACKAGE = ROOT / "experiments/voxel-worlds-003/serial-ota-prototype/candidate-horizon-lightweight-001/ota-app-only"
MANIFEST = json.loads((PACKAGE / "manifest.json").read_text(encoding="utf-8"))
TARGET_MAC = "b8:bb:11:82:b2:24"
SAMPLES = 96
STATUS_TYPES = {"status", "touch_status", "resource_status", "ota_status"}


class Link:
    def __init__(self, port_name: str, raw_path: Path):
        self.raw = raw_path.open("x", encoding="ascii", newline="\n")
        self.start_ns = time.monotonic_ns()
        self.port = serial.Serial(port=None, baudrate=115200, timeout=0.2, write_timeout=3)
        self.port.port = port_name
        self.port.dtr = False
        self.port.rts = False
        self.port.open()
        if self.port.dtr is not False or self.port.rts is not False:
            self.port.close()
            raise RuntimeError("DTR/RTS did not remain low")
        self.buffer = bytearray()
        self.records: list[dict] = []

    def log(self, direction: str, data: bytes) -> None:
        if data:
            self.raw.write(json.dumps({"t_ns": time.monotonic_ns() - self.start_ns,
                                       "direction": direction, "hex": data.hex()},
                                      separators=(",", ":")) + "\n")
            self.raw.flush()

    def send(self, request_id: int, command: str) -> None:
        data = f"@{request_id} {command}\n".encode("ascii")
        self.log("tx", data)
        self.port.write(data)
        self.port.flush()

    def pump(self) -> None:
        data = self.port.read(512)
        if data:
            self.log("rx", data)
            self.buffer.extend(data)
        while b"\n" in self.buffer:
            line, _, rest = self.buffer.partition(b"\n")
            self.buffer[:] = rest
            line = line.strip(b"\r\t ")
            if not line:
                continue
            if not line.startswith(b"{"):
                self.records.append({"type": "non_json", "line": line.decode("utf-8", "replace")})
                continue
            record = json.loads(line.decode("utf-8"))
            if isinstance(record, dict):
                self.records.append(record)

    def wait(self, predicate, timeout: float, label: str):
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            self.pump()
            value = predicate(self.records)
            if value is not None:
                return value
        raise TimeoutError(f"timeout waiting for {label}; tail={self.records[-8:]}")

    def status_bundle(self, request_id: int, command: str = "status") -> dict[str, dict]:
        start = len(self.records)
        self.send(request_id, command)

        def complete(records):
            bundle = {r.get("type"): r for r in records[start:]
                      if r.get("request_id") == request_id and r.get("type") in STATUS_TYPES}
            return bundle if STATUS_TYPES <= bundle.keys() else None

        return self.wait(complete, 12, f"status after {command}")

    def bench(self, request_id: int, expected_row: int) -> dict:
        start = len(self.records)
        self.send(request_id, f"bench {SAMPLES}")

        def complete(records):
            current = [r for r in records[start:] if r.get("request_id") == request_id]
            begin = next((r for r in current if r.get("type") == "bench_begin"), None)
            end = next((r for r in current if r.get("type") == "bench_end"), None)
            samples = [r for r in current if r.get("type") == "sample"]
            return {"begin": begin, "samples": samples, "end": end} if begin and end and len(samples) == SAMPLES else None

        result = self.wait(complete, 180, "complete 96-frame benchmark")
        begin, samples, end = result["begin"], result["samples"], result["end"]
        if begin.get("scene") != "canopy" or begin.get("preset") != 0:
            raise RuntimeError(f"unexpected benchmark scene/preset: {begin}")
        if begin.get("horizon_override_row") != expected_row:
            raise RuntimeError(f"benchmark row mismatch: {begin}")
        if begin.get("hud") is not False or begin.get("cap_fps") != 0 or begin.get("simulation") != "one-fixed-step-per-present":
            raise RuntimeError(f"benchmark controls mismatch: {begin}")
        if [s.get("i") for s in samples] != list(range(SAMPLES)):
            raise RuntimeError("missing or unordered samples")
        if any(s.get("steps") != 1 or s.get("transmitted_pixels") != 76800 for s in samples):
            raise RuntimeError("timed workload was not one full 320x240 frame per sample")
        if end.get("telemetry_drops") != 0 or end.get("external_commands") != 0:
            raise RuntimeError(f"benchmark isolation/loss failure: {end}")
        intervals = [s["interval_us"] for s in samples]
        ordered = sorted(intervals)
        result["summary"] = {
            "median_interval_us": statistics.median(intervals),
            "p95_interval_us": ordered[math.ceil(0.95 * len(ordered)) - 1],
            "maximum_interval_us": max(intervals),
            "misses_20fps_deadline": sum(v > 50_000 for v in intervals),
            "frame_hash": end.get("frame_hash"),
            "state_hash": end.get("state_hash"),
        }
        return result

    def close(self) -> None:
        if self.port.is_open:
            self.port.close()
        self.raw.close()


def check_identity(bundle: dict[str, dict]) -> None:
    status, ota = bundle["status"], bundle["ota_status"]
    if status.get("mac", "").lower() != TARGET_MAC:
        raise RuntimeError(f"mission MAC mismatch: {status.get('mac')}")
    if status.get("board") != "ESP32-2432S028R-ILI9341" or status.get("ready") is not True:
        raise RuntimeError(f"wrong board or app not ready: {status}")
    if (status.get("cores"), status.get("cpu_mhz"), status.get("lcd_hz"), status.get("flash_bytes"), status.get("psram_bytes")) != (2, 240, 40000000, 4194304, 0):
        raise RuntimeError(f"unexpected physical operating envelope: {status}")
    if ota.get("source_tree_sha256") != MANIFEST["source_tree_sha256"] or ota.get("image_state") != 2 or ota.get("state_result") != 0:
        raise RuntimeError(f"running candidate identity/validity mismatch: {ota}")
    if ota.get("selected_offset") != ota.get("running_offset") or ota.get("qualification_reject") is not False:
        raise RuntimeError(f"running OTA slot is not selected and valid: {ota}")


def main() -> None:
    result = {
        "schema": 1,
        "started_utc": datetime.now(timezone.utc).isoformat(),
        "port": "COM28",
        "dtr": False,
        "rts": False,
        "target_mac": TARGET_MAC,
        "source_tree_sha256": MANIFEST["source_tree_sha256"],
        "firmware_sha256": MANIFEST["files"]["firmware/firmware.bin"]["sha256"],
        "physical_capture": "UART timing/status; no LCD GRAM readback",
        "benchmarks": [],
        "view_controls": [],
        "outcome": "RUNNING",
    }
    link = Link("COM28", OUT / "campaign-uart.jsonl")
    request_id = 600
    try:
        # Allow the telemetry ring to drain without toggling modem lines.
        quiet_until = time.monotonic() + 0.35
        while time.monotonic() < quiet_until:
            link.pump()
            if link.records:
                quiet_until = time.monotonic() + 0.15
        initial = link.status_bundle(request_id)
        request_id += 1
        check_identity(initial)
        result["initial_status"] = initial

        configuration = (
            "hud 0", "cap 0", "transport window", "damage 0", "pipeline 16",
            "parallel 1", "compute 1", "params 0.5 0.5", "pause 0",
            "palette 0", "scene canopy", "horizon auto",
        )
        for command in configuration:
            bundle = link.status_bundle(request_id, command)
            request_id += 1
            check_identity(bundle)
        configured = link.status_bundle(request_id)
        request_id += 1
        check_identity(configured)
        expected_controls = {"scene": "canopy", "preset": 0, "hud": False,
                             "paused": False, "cap_fps": 0, "strip_rows": 16,
                             "parallel": True, "compute": True,
                             "transport": "window", "damage": False,
                             "horizon_override_row": -1}
        for key, expected in expected_controls.items():
            if configured["status"].get(key) != expected:
                raise RuntimeError(f"workload setup mismatch for {key}: {configured['status']}")
        result["benchmark_configuration"] = configured

        for command, row in (("horizon auto", -1), ("horizon 54", 54)):
            bundle = link.status_bundle(request_id, command)
            request_id += 1
            check_identity(bundle)
            status = bundle["status"]
            if status.get("horizon_override_row") != row:
                raise RuntimeError(f"{command} did not take effect: {status}")
            result["view_controls"].append({"command": command, "status": bundle})

        for pair in range(3):
            for row, label in ((-1, "auto"), (54, "explicit-H54")):
                command = "horizon auto" if row == -1 else "horizon 54"
                configured = link.status_bundle(request_id, command)
                request_id += 1
                check_identity(configured)
                bench = link.bench(request_id, row)
                request_id += 1
                bench.update({"pair": pair + 1, "label": label, "row": row})
                result["benchmarks"].append(bench)
                (OUT / "campaign-results.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        hashes = {(item["summary"]["frame_hash"], item["summary"]["state_hash"])
                  for item in result["benchmarks"]}
        if len(hashes) != 1:
            raise RuntimeError(f"Auto and explicit H54 did not reproduce identical state/pixels: {hashes}")

        before_pause = link.status_bundle(request_id)
        request_id += 1
        check_identity(before_pause)
        frame_before = before_pause["status"].get("step")
        pause = link.status_bundle(request_id, "pause 1")
        request_id += 1
        check_identity(pause)
        if pause["status"].get("paused") is not True:
            raise RuntimeError("pause command failed")
        moved = link.status_bundle(request_id, "horizon 32")
        request_id += 1
        check_identity(moved)
        if moved["status"].get("paused") is not True or moved["status"].get("horizon_override_row") != 32 or moved["status"].get("step") != pause["status"].get("step"):
            raise RuntimeError("paused horizon setting advanced simulation or failed")
        restored = link.status_bundle(request_id, "horizon auto")
        request_id += 1
        check_identity(restored)
        resumed = link.status_bundle(request_id, "pause 0")
        request_id += 1
        check_identity(resumed)
        capped = link.status_bundle(request_id, "cap 30")
        request_id += 1
        check_identity(capped)
        result["paused_change"] = {
            "step_before_pause": frame_before,
            "pause_status": pause["status"],
            "row_32_status": moved["status"],
            "auto_restore_status": restored["status"],
            "resume_status": resumed["status"],
            "physical_pixel_readback": "NOT AVAILABLE; host tests prove pixel/hash update without frame advance",
        }
        result["final_status"] = capped
        result["outcome"] = "PASS"
    except Exception as error:
        result["outcome"] = "FAIL"
        result["error"] = f"{type(error).__name__}: {error}"
        raise
    finally:
        link.close()
        result["finished_utc"] = datetime.now(timezone.utc).isoformat()
        (OUT / "campaign-results.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"outcome": result["outcome"], "benchmarks": len(result["benchmarks"]),
                      "rows": [item["row"] for item in result["benchmarks"]],
                      "max_interval_us": [item.get("summary", {}).get("maximum_interval_us") for item in result["benchmarks"]]}, indent=2))


if __name__ == "__main__":
    main()
