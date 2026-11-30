#!/usr/bin/env python3
"""Explicit owner-operated CYD identification, capture and application-only install."""
from __future__ import annotations
import argparse
import hashlib
import json
import re
import struct
import subprocess
import sys
import time
from datetime import datetime, timezone
from pathlib import Path

SCENES = ["plasma", "interference", "warp", "spectral", "fractal", "gate", "ashfire", "kaleido",
          "glyphfall", "attractor", "flowfield", "morphogen", "excitable", "organism", "feedback", "voxel"]
ROOT = Path(__file__).resolve().parents[1]
def utc() -> str: return datetime.now(timezone.utc).isoformat()
def normalize_mac(value: str) -> str:
    value = value.lower().replace("-", ":")
    if not re.fullmatch(r"(?:[0-9a-f]{2}:){5}[0-9a-f]{2}", value): raise ValueError("Expected a six-byte board MAC")
    return value

def require_status(status: dict, mac: str | None, source: str | None) -> None:
    if status.get("type") != "status" or status.get("schema") != 1: raise ValueError("Not a VISI0NS status receipt")
    if status.get("board") != "ESP32-2432S028R-ILI9341": raise ValueError("Wrong firmware hardware profile")
    if not str(status.get("chip", "")).startswith("ESP32") or "S3" in status["chip"] or "C3" in status["chip"]:
        raise ValueError("Classic ESP32 required")
    if (status.get("width"), status.get("height"), status.get("flash_bytes")) != (320, 240, 4194304):
        raise ValueError("Runtime dimensions or flash identity mismatch")
    if status.get("psram_bytes") != 0: raise ValueError("This cohort requires no initialized PSRAM")
    if mac and normalize_mac(status["mac"]) != normalize_mac(mac): raise ValueError("Board MAC mismatch")
    if source and status.get("source") != source[:12]: raise ValueError("Firmware source does not match selected package")

def validate_window(begin: dict, samples: list[dict], end: dict, requested: int) -> None:
    if begin.get("type") != "bench_begin" or end.get("type") != "bench_end": raise ValueError("Incomplete benchmark boundaries")
    if begin.get("samples") != requested or end.get("samples") != requested or len(samples) != requested:
        raise ValueError("Benchmark sample count mismatch")
    if [s.get("i") for s in samples] != list(range(requested)): raise ValueError("Missing or duplicate sample index")
    fields = ("sim_us", "raster_us", "compose_us", "submit_us", "wait_us", "present_us", "interval_us",
              "main_render_us", "worker_render_us", "join_us", "service_gap_us", "heap_free", "largest_block", "steps")
    for sample in samples:
        if sample.get("type") != "sample": raise ValueError("Unexpected record in sample set")
        if any(type(sample.get(k)) is not int or sample[k] < 0 for k in fields): raise ValueError("Invalid sample numeric value")
        if sample["steps"] != 1 or sample["interval_us"] < 1: raise ValueError("Not a one-step-per-present benchmark")
        if sample["largest_block"] > sample["heap_free"]: raise ValueError("Inconsistent heap receipt")

class Link:
    def __init__(self, port: str, raw: Path):
        import serial
        self.raw = raw.open("ab")
        self.serial = serial.Serial()
        self.serial.port, self.serial.baudrate, self.serial.timeout = port, 115200, 0.15
        self.serial.dtr = self.serial.rts = False
        self.serial.write_timeout = 2
        self.serial.open()
        self.pending = bytearray()
        self.request_id = 0
    def close(self): self.serial.close(); self.raw.close()
    def send(self, text: str):
        self.request_id += 1
        self.serial.write((f"@{self.request_id} {text}\n").encode("ascii"))
    def record(self, timeout: float = 15) -> dict:
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            if b"\n" in self.pending:
                line, _, rest = self.pending.partition(b"\n"); self.pending = bytearray(rest)
                line = line.strip()
                if not line.startswith(b"{"): continue # ROM banner retained in raw log.
                try: result = json.loads(line)
                except (ValueError, UnicodeError) as exc: raise ValueError("Malformed JSON record; raw bytes retained") from exc
                if not isinstance(result, dict): raise ValueError("Expected JSON object")
                if result.get("type") == "error": raise RuntimeError(result.get("message", "Device error"))
                return result
            data = self.serial.read(4096)
            if data:
                self.raw.write(data); self.raw.flush(); self.pending.extend(data)
                if len(self.pending) > 65536: raise ValueError("Unbounded serial record")
        raise TimeoutError("No complete firmware record before deadline")
    def until(self, kind: str, timeout: float = 15, correlated: bool = True) -> dict:
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            record = self.record(max(0.1, deadline-time.monotonic()))
            if record.get("type") == kind and (not correlated or record.get("request_id") == self.request_id): return record
        raise TimeoutError(f"Missing {kind}")
    def configure(self, text: str) -> dict:
        self.send(text); return self.until("status")

def plan(name: str) -> list[dict]:
    quick = ["plasma", "gate", "ashfire", "flowfield", "morphogen", "feedback"]
    if name == "quick": return [dict(scene=s, preset=0, rows=8, parallel=0) for s in quick]
    if name == "portfolio": return [dict(scene=s, preset=p, rows=8, parallel=0) for s in SCENES for p in range(3)]
    if name == "display":
        return [dict(scene=s, preset=0, rows=r, parallel=p) for s in ("plasma", "gate", "flowfield", "morphogen")
                for r, p in ((1, 0), (4, 0), (8, 0), (16, 0), (4, 1), (8, 1), (16, 1))]
    raise ValueError("Unknown plan")

def expected_source(args) -> str | None:
    if args.expected_source: return args.expected_source
    manifest = ROOT / "manifest.json"
    return json.loads(manifest.read_text())["source_commit"] if manifest.exists() else None

def capture(args) -> None:
    folder = args.out.resolve(); folder.mkdir(parents=True, exist_ok=False)
    source = expected_source(args)
    if not source: raise ValueError("Use an evaluator package or supply --expected-source COMMIT")
    receipt = {"schema": 1, "status": "RUNNING", "started": utc(), "plan": args.plan,
               "source_expected": source, "board_mac_expected": normalize_mac(args.expected_mac), "windows": []}
    link = None
    try:
        link = Link(args.port, folder / "serial.raw")
        link.send("status"); identity = link.until("status")
        require_status(identity, args.expected_mac, source); receipt["identity"] = identity
        for setting in ("cap 0", "hud 0", "pause 0", "palette 0", "params 0.5 0.5"):
            require_status(link.configure(setting), args.expected_mac, source)
        for index, case in enumerate(plan(args.plan)):
            for setting in (f'scene {case["scene"]}', f'preset {case["preset"]}', f'pipeline {case["rows"]}', f'parallel {case["parallel"]}'):
                status = link.configure(setting); require_status(status, args.expected_mac, source)
            if status["scene"] != case["scene"] or status["preset"] != case["preset"] or status["strip_rows"] != case["rows"] or int(status["parallel"]) != case["parallel"]:
                raise ValueError("Device did not apply requested workload")
            link.send(f"bench {args.samples}"); begin = link.until("bench_begin")
            samples = []; deadline = time.monotonic() + args.timeout
            while True:
                record = link.record(max(0.1, deadline-time.monotonic()))
                if record.get("type") == "sample": samples.append(record)
                elif record.get("type") == "bench_end": end = record; break
                if time.monotonic() >= deadline: raise TimeoutError("Benchmark did not complete")
            validate_window(begin, samples, end, args.samples)
            after = link.until("status"); require_status(after, args.expected_mac, source)
            name = f'{index:03d}-{case["scene"]}-p{case["preset"]}-r{case["rows"]}-c{case["parallel"]}.json'
            window = {"status": "PASS", "case": case, "before": status, "begin": begin, "samples": samples, "end": end, "after": after}
            path = folder / name; path.write_text(json.dumps(window, indent=2) + "\n")
            receipt["windows"].append({"file": name, "sha256": hashlib.sha256(path.read_bytes()).hexdigest(), "samples": len(samples)})
            (folder / "capture.json").write_text(json.dumps(receipt, indent=2) + "\n")
            print(f'PASS {index+1}/{len(plan(args.plan))}: {case["scene"]}, rows {case["rows"]}, parallel {case["parallel"]}')
        receipt["status"] = "PASS"
    except Exception as exc:
        receipt["status"] = "FAIL"; receipt["error"] = repr(exc)
        raise
    finally:
        receipt["finished"] = utc()
        (folder / "capture.json").write_text(json.dumps(receipt, indent=2) + "\n")
        if link: link.close()

def esptool(port: str, *args: str) -> str:
    command = [sys.executable, "-m", "esptool", "--chip", "esp32", "--port", port,
               "--before", "default_reset", "--after", "no_reset", *args]
    result = subprocess.run(command, capture_output=True, text=True)
    if result.returncode: raise RuntimeError(result.stdout + result.stderr)
    return result.stdout

def identify_mac(port: str) -> tuple[str, str]:
    output = esptool(port, "read_mac")
    matches = re.findall(r"MAC:\s*((?:[0-9a-fA-F]{2}:){5}[0-9a-fA-F]{2})", output)
    if not matches: raise ValueError("esptool did not identify a classic ESP32 MAC")
    return normalize_mac(matches[-1]), output

def flash_app(args) -> None:
    # This path is only reached by an explicit owner CLI subcommand. It never
    # changes bootloader, partition table, eFuses, flash mode or flash clock.
    package = args.package.resolve()
    manifest = json.loads((package / "manifest.json").read_text())
    if manifest.get("source_dirty"): raise ValueError("Refusing an uncommitted build package")
    binary = package / "firmware" / "firmware.bin"
    expected = manifest["files"]["firmware/firmware.bin"]
    if hashlib.sha256(binary.read_bytes()).hexdigest() != expected["sha256"]: raise ValueError("Firmware checksum mismatch")
    selected_mac = normalize_mac(args.expected_mac)
    observed, identification = identify_mac(args.port)
    if observed != selected_mac: raise ValueError("Board MAC mismatch; no write performed")
    folder = args.backup.resolve(); folder.mkdir(parents=True, exist_ok=False)
    (folder / "identity.txt").write_text(identification)
    flash = esptool(args.port, "flash_id")
    (folder / "flash-id.txt").write_text(flash)
    if "Detected flash size: 4MB" not in flash: raise ValueError("Expected identified 4 MiB flash")
    table = folder / "partition-table.bin"
    esptool(args.port, "read_flash", "0x8000", "0x1000", str(table))
    expected_table = (package / "firmware" / "partitions.bin").read_bytes()
    if table.read_bytes()[:len(expected_table)] != expected_table:
        raise ValueError("Existing partition table differs. No write performed. A separately approved full installation is required.")
    backup = folder / "full-flash-private.bin"
    esptool(args.port, "read_flash", "0", "0x400000", str(backup))
    if backup.stat().st_size != 4194304: raise ValueError("Incomplete backup; no write performed")
    (folder / "backup-sha256.txt").write_text(hashlib.sha256(backup.read_bytes()).hexdigest() + "\n")
    observed, _ = identify_mac(args.port)
    if observed != selected_mac: raise ValueError("Board identity changed; no write performed")
    print(esptool(args.port, "write_flash", "0x10000", str(binary)))
    print(esptool(args.port, "verify_flash", "0x10000", str(binary)))
    print("Application verified. Press RESET to run. Bootloader, partition table and eFuses were not written.")
    print("Keep the full-flash backup private; it can contain data from previous firmware.")

def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("ports", help="List serial ports; no board access")
    identify = sub.add_parser("identify", help="Read classic ESP32 ROM identity; resets into loader, does not flash")
    identify.add_argument("--port", required=True)
    cap = sub.add_parser("capture", help="Capture finite benchmarks from already installed VISI0NS firmware")
    cap.add_argument("--port", required=True); cap.add_argument("--expected-mac", required=True)
    cap.add_argument("--expected-source"); cap.add_argument("--out", type=Path, required=True)
    cap.add_argument("--plan", choices=("quick", "portfolio", "display"), default="quick")
    cap.add_argument("--samples", type=int, choices=range(1,129), default=96, metavar="1..128")
    cap.add_argument("--timeout", type=float, default=180)
    install = sub.add_parser("flash-app", help="Explicitly install app only after identity, partition and backup checks")
    install.add_argument("--port", required=True); install.add_argument("--expected-mac", required=True)
    install.add_argument("--board", required=True, choices=["ESP32-2432S028R"])
    install.add_argument("--package", type=Path, default=ROOT); install.add_argument("--backup", type=Path, required=True)
    args = parser.parse_args()
    if args.command == "ports":
        from serial.tools import list_ports
        for p in list_ports.comports(): print(f"{p.device}: {p.description} [{p.hwid}]")
    elif args.command == "identify":
        mac, details = identify_mac(args.port); print(details); print("Record this MAC:", mac)
    elif args.command == "capture": capture(args)
    elif args.command == "flash-app": flash_app(args)

if __name__ == "__main__":
    try: main()
    except (ValueError, RuntimeError, TimeoutError, OSError) as exc:
        print(f"ERROR: {exc}", file=sys.stderr); sys.exit(1)
