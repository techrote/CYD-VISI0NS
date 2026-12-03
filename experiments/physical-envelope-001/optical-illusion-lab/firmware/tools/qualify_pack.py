#!/usr/bin/env python3
"""Capture fixed-control, displayed-frame benchmarks for all audition scenes.

The port is opened with DTR/RTS low. This tool never resets or flashes the CYD.
"""

from __future__ import annotations

import argparse
import csv
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import sys
import time


ROOT = Path(__file__).resolve().parents[1]
LAB = ROOT.parents[1]
EVIDENCE = LAB / "evidence" / "optical-illusion-lab-001"
SCENE_NAMES = (
    "cafe_wall", "zollner", "poggendorff", "moire_bitplanes",
    "luminance_drift", "radial_sequence", "counterphase_moire",
    "cafe_wall_shear", "invert_mix", "scintillating_grid",
    "simultaneous_contrast", "cornsweet_edge",
    "silk_flow", "braided_currents", "pool_caustics", "turbulent_marble",
    "liquid_crystal", "thin_film_moire",
)
CSV_FIELDS = (
    "repeat", "scene_id", "name", "samples", "kernel_p50_us",
    "kernel_p95_us", "frame_p50_us", "frame_p95_us",
    "fps_at_frame_p95_x100", "heap_free", "heap_largest",
    "heap_largest_dma", "mode", "quality", "strength", "cancel", "hue", "speed",
    "phase", "render_cores", "radial_mode", "radial_map_bytes",
    "heap_integrity", "source_digest",
    "completion_tick", "raw_bench", "raw_done",
)


def fields(line: str) -> dict[str, str]:
    result: dict[str, str] = {}
    for cell in line.split(",")[1:]:
        key, sep, value = cell.partition("=")
        if not sep or key in result:
            raise ValueError(f"Malformed or duplicate field in: {line}")
        result[key] = value
    return result


def utc_now() -> str:
    return datetime.now(timezone.utc).isoformat()


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", default="COM28")
    parser.add_argument("--samples", type=int, default=120)
    parser.add_argument("--repeats", type=int, default=3)
    parser.add_argument("--strength", type=int, default=220)
    parser.add_argument("--cancel", type=int, default=255)
    parser.add_argument("--hue", type=int, default=0)
    parser.add_argument("--cores", type=int, choices=(1, 2), default=2)
    parser.add_argument("--phase", type=int, default=64)
    parser.add_argument("--speed", type=int, default=1)
    parser.add_argument("--mode", choices=("augment", "cancel", "static"), default="augment")
    parser.add_argument("--quality", choices=("reference", "smooth", "fast"), default="smooth")
    parser.add_argument("--radial-mode", choices=("reference", "table"), default="reference")
    parser.add_argument("--ids", nargs="+", type=int, default=list(range(18)))
    parser.add_argument("--output", type=Path)
    parser.add_argument("--expected-source-digest")
    parser.add_argument("--command-timeout", type=float, default=60.0)
    args = parser.parse_args()

    if not 3 <= args.samples <= 120:
        parser.error("--samples must be in 3..120")
    if not 1 <= args.repeats <= 20:
        parser.error("--repeats must be in 1..20")
    if (not 0 <= args.strength <= 255 or not 0 <= args.cancel <= 255 or
            not 0 <= args.hue <= 255 or not 0 <= args.phase <= 511):
        parser.error("strength, cancel and hue must be 0..255 and phase 0..511")
    if not 0 <= args.speed <= 8 or any(i not in range(18) for i in args.ids):
        parser.error("speed must be 0..8 and scene IDs must be 0..17")

    try:
        import serial
    except ImportError:
        print("pyserial is required: python -m pip install pyserial", file=sys.stderr)
        return 2

    manifest_path = EVIDENCE / "build-manifest.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    o3 = next(row for row in manifest["profiles"] if row["profile"] == "O3")
    expected_digest = args.expected_source_digest or o3["embedded_source_digest"]
    image = EVIDENCE / "firmware-o3.bin"
    if not image.is_file():
        raise FileNotFoundError(image)
    image_sha = hashlib.sha256(image.read_bytes()).hexdigest()
    if image_sha != o3["firmware_sha256"]:
        raise RuntimeError("O3 evidence image SHA-256 differs from build manifest")

    output = args.output or EVIDENCE / (
        "physical-qualification-" + datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%SZ"))
    output = output.resolve()
    output.mkdir(parents=True, exist_ok=False)
    raw_path = output / "serial-rx.bin"
    events_path = output / "events.jsonl"
    csv_path = output / "benchmarks.csv"
    receipt_path = output / "receipt.json"
    receipt: dict[str, object] = {
        "status": "running",
        "started_utc": utc_now(),
        "port": args.port,
        "expected_mac": "b8:bb:11:82:b2:24",
        "firmware_sha256": image_sha,
        "source_digest_expected": expected_digest,
        "profile": "O3",
        "native_size": "320x240",
        "cpu_mhz": 240,
        "lcd_write_hz": 40000000,
        "samples_per_bench": args.samples,
        "repeats": args.repeats,
        "scene_ids": args.ids,
        "controls": {"mode": args.mode, "quality": args.quality,
                     "strength": args.strength,
                     "cancel": args.cancel,
                     "hue": args.hue,
                     "phase": args.phase, "speed": args.speed,
                     "cores": args.cores,
                     "radial_mode": args.radial_mode},
        "completed_benches": 0,
    }

    with raw_path.open("wb") as raw, events_path.open("w", encoding="utf-8") as events, \
            csv_path.open("w", newline="", encoding="utf-8") as csv_file:
        writer = csv.DictWriter(csv_file, fieldnames=CSV_FIELDS)
        writer.writeheader()
        csv_file.flush()
        port = serial.Serial(port=None, baudrate=115200, timeout=0.25, write_timeout=3)
        port.dtr = False
        port.rts = False
        port.port = args.port

        def record(event: dict[str, object]) -> None:
            events.write(json.dumps({"utc": utc_now(), **event}, sort_keys=True) + "\n")
            events.flush()

        def receive() -> str | None:
            data = port.readline()
            if not data:
                return None
            raw.write(data)
            raw.flush()
            line = data.decode("ascii", errors="replace").rstrip()
            record({"rx": line})
            print(line, flush=True)
            return line

        def command(wire: str, terminal: str, timeout: float | None = None) -> list[str]:
            record({"tx": wire})
            port.write((wire + "\n").encode("ascii"))
            port.flush()
            deadline = time.monotonic() + (timeout or args.command_timeout)
            lines: list[str] = []
            while time.monotonic() < deadline:
                line = receive()
                if line is None:
                    continue
                lines.append(line)
                if line.startswith("ERROR,"):
                    raise RuntimeError(f"Device rejected {wire}: {line}")
                if line.startswith(terminal):
                    return lines
            raise TimeoutError(f"No {terminal} response to {wire}")

        def set_value(key: str, value: object) -> None:
            command(f"SET,{key.upper()},{value}", "OK,SET,")

        port.open()
        try:
            time.sleep(0.15)
            startup_lines: list[str] = []
            startup_deadline = time.monotonic() + 0.5
            while time.monotonic() < startup_deadline:
                line = receive()
                if line is not None:
                    startup_lines.append(line)
            record({"startup_drain_complete": True, "startup_lines": startup_lines})

            status_lines = command("STATUS", "STATUS,")
            status = fields(status_lines[-1])
            running_digest = status.get("source_digest", "")
            receipt["initial_status"] = status
            receipt["source_digest_running"] = running_digest
            if running_digest != expected_digest:
                raise RuntimeError(
                    f"Running source digest {running_digest!r} != expected {expected_digest}")
            if status.get("free_heap") is None:
                raise RuntimeError("STATUS lacks free heap data")

            for repeat in range(1, args.repeats + 1):
                for scene_id in args.ids:
                    name = SCENE_NAMES[scene_id]
                    command(f"SELECT,{scene_id}", "OK,SCENE,")
                    set_value("MODE", args.mode)
                    set_value("STRENGTH", args.strength)
                    set_value("QUALITY", args.quality)
                    set_value("CANCEL", args.cancel)
                    set_value("HUE", args.hue)
                    set_value("CORES", args.cores)
                    set_value("SPEED", args.speed)
                    set_value("PHASE", args.phase)
                    if scene_id == 5:
                        set_value("RADIAL", args.radial_mode)
                    lines = command(f"BENCH,{args.samples}", "BENCH_DONE,", timeout=120.0)
                    bench_lines = [line for line in lines if line.startswith("BENCH,")]
                    done_lines = [line for line in lines if line.startswith("BENCH_DONE,")]
                    if len(bench_lines) != 1 or len(done_lines) != 1:
                        raise RuntimeError(f"Expected one BENCH and BENCH_DONE for {name}")
                    bench = fields(bench_lines[0])
                    done = fields(done_lines[0])
                    if done.get("source_digest") != expected_digest:
                        raise RuntimeError(f"Benchmark digest mismatch for {name}")
                    if bench.get("name") != name or int(bench.get("samples", "0")) != args.samples:
                        raise RuntimeError(f"Unexpected benchmark identity/count for {name}")
                    expected_controls = {
                        "mode": args.mode, "quality": args.quality,
                        "strength": str(args.strength),
                        "cancel": str(args.cancel), "hue": str(args.hue),
                        "speed": str(args.speed), "phase": str(args.phase),
                        "render_cores": str(args.cores),
                    }
                    mismatched = {key: (bench.get(key), value)
                                  for key, value in expected_controls.items()
                                  if bench.get(key) != value}
                    if mismatched:
                        raise RuntimeError(f"BENCH controls differ for {name}: {mismatched}")
                    if bench.get("heap_integrity") != "1":
                        raise RuntimeError(f"Heap integrity failed during {name}")
                    row = {key: bench.get(key, "") for key in CSV_FIELDS}
                    row.update(repeat=repeat, scene_id=scene_id, name=name,
                               source_digest=done["source_digest"],
                               completion_tick=done.get("tick", ""),
                               raw_bench=bench_lines[0], raw_done=done_lines[0])
                    writer.writerow(row)
                    csv_file.flush()
                    receipt["completed_benches"] = int(receipt["completed_benches"]) + 1
                    receipt["last_scene"] = {"repeat": repeat, "id": scene_id, "name": name,
                                              "bench": bench, "done": done}
                    receipt["updated_utc"] = utc_now()
                    receipt_path.write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")

            command("PLAY,ON", "OK,PLAY,")
            receipt["status"] = "complete"
            receipt["end_state"] = "live_auto_tour"
            return_code = 0
        except Exception as exc:
            receipt["status"] = "failed"
            receipt["error"] = repr(exc)
            return_code = 1
            raise
        finally:
            if port.is_open:
                if receipt["status"] != "complete":
                    try:
                        record({"tx": "PLAY,ON", "reason": "best-effort failure recovery"})
                        port.write(b"PLAY,ON\n")
                        port.flush()
                    except Exception:
                        pass
                port.close()
            raw.flush()
            receipt["ended_utc"] = utc_now()
            if raw_path.exists():
                receipt["serial_rx_sha256"] = hashlib.sha256(raw_path.read_bytes()).hexdigest()
            receipt["events_jsonl"] = events_path.name
            receipt["serial_capture"] = raw_path.name
            receipt["csv"] = csv_path.name
            receipt_path.write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
    print(f"Qualification evidence: {output}")
    return return_code


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        raise SystemExit(1)
