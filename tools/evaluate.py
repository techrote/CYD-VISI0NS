#!/usr/bin/env python3
"""Explicit owner-operated CYD identification, capture and application-only install."""
from __future__ import annotations
import argparse
import hashlib
import json
import math
import re
import struct
import subprocess
import sys
import time
from datetime import datetime, timezone
from pathlib import Path

SCENES = ["plasma", "interference", "warp", "spectral", "fractal", "gate", "ashfire", "kaleido",
          "glyphfall", "attractor", "flowfield", "morphogen", "excitable", "organism", "feedback", "voxel", "reticulum"]
# Exact classic-family model strings returned by the pinned Arduino core's
# Esp.cpp. An ESP32 prefix alone would also admit S2/C6 and future families.
CLASSIC_CHIPS = {"ESP32-D0WDQ6-V3", "ESP32-D0WDQ6", "ESP32-D0WD-V3", "ESP32-D0WD",
                 "ESP32-D2WD", "ESP32-PICO-D2", "ESP32-PICO-D4", "ESP32-PICO-V3-02", "ESP32-D0WDR2-V3"}
KERNEL_CASES = {"oscillator_float", "oscillator_lut", "oscillator_branchless", "oscillator_unrolled", "oscillator_rotation",
                "field_direct_float", "field_separable_lut", "diffusion_scalar", "diffusion_rows", "life_scalar", "life_rolling_columns",
                "life_native_bits", "feedback_scalar", "feedback_separated_lanes", "particles_aos", "particles_soa", "indexed_expand", "reconstruct_bilinear_scalar", "reconstruct_bilinear_cached"}
KERNEL_CHECKS = {"oscillator_float", "oscillator_lut", "oscillator_branchless", "oscillator_unrolled", "oscillator_rotation",
                 "matched_spatial_field", "matched_diffusion", "matched_life_rows", "matched_life_native_bits", "matched_rgb565_decay", "matched_particle_layout", "matched_bilinear_reconstruction"}
ROOT = Path(__file__).resolve().parents[1]
def utc() -> str: return datetime.now(timezone.utc).isoformat()
def normalize_mac(value: str) -> str:
    value = value.lower().replace("-", ":")
    if not re.fullmatch(r"(?:[0-9a-f]{2}:){5}[0-9a-f]{2}", value): raise ValueError("Expected a six-byte board MAC")
    return value

def require_status(status: dict, mac: str | None, source: str | None) -> None:
    if status.get("type") != "status" or status.get("schema") != 1: raise ValueError("Not a VISI0NS status receipt")
    if status.get("board") != "ESP32-2432S028R-ILI9341": raise ValueError("Wrong firmware hardware profile")
    if status.get("chip") not in CLASSIC_CHIPS:
        raise ValueError("Classic ESP32 required")
    if (status.get("width"), status.get("height"), status.get("flash_bytes")) != (320, 240, 4194304):
        raise ValueError("Runtime dimensions or flash identity mismatch")
    if status.get("psram_bytes") != 0: raise ValueError("This cohort requires no initialized PSRAM")
    if status.get("source_dirty") is not False or status.get("build_identity") != "VISIONS_BUILD:"+str(status.get("source"))+":clean":
        raise ValueError("Physical qualification requires an identified committed build")
    if (status.get("cores"),status.get("cpu_mhz"),status.get("lcd_hz"),status.get("flash_hz")) != (2,240,40000000,40000000):
        raise ValueError("Runtime core or clock configuration mismatch")
    if mac and normalize_mac(status["mac"]) != normalize_mac(mac): raise ValueError("Board MAC mismatch")
    if source and status.get("source") != source[:12]: raise ValueError("Firmware source does not match selected package")

def validate_begin(begin: dict, case: dict, before: dict) -> None:
    expected = {"scene": case["scene"], "preset": case["preset"], "strip_rows": case["rows"],
                "parallel": bool(case["parallel"]), "transport": case.get("transport", "window"),
                "damage": bool(case.get("damage", 0)), "palette": 0, "x": 0.5, "y": 0.5,
                "cap_fps": 0, "hud": False, "warmup": 30, "simulation": "one-fixed-step-per-present",
                "seed": before["seed"], "source": before["source"]}
    for key, value in expected.items():
        if type(begin.get(key)) is not type(value) or begin.get(key) != value:
            raise ValueError(f"Benchmark did not begin with requested {key}: {begin.get(key)!r} != {value!r}")
    if not isinstance(begin.get("dt"), (int, float)) or not math.isclose(begin["dt"], 1/60, abs_tol=1e-9):
        raise ValueError("Unexpected fixed simulation timestep")

def validate_window(begin: dict, samples: list[dict], end: dict, requested: int) -> None:
    if begin.get("type") != "bench_begin" or end.get("type") != "bench_end": raise ValueError("Incomplete benchmark boundaries")
    if begin.get("samples") != requested or end.get("samples") != requested or len(samples) != requested:
        raise ValueError("Benchmark sample count mismatch")
    if [s.get("i") for s in samples] != list(range(requested)): raise ValueError("Missing or duplicate sample index")
    request = begin.get("request_id")
    if type(request) is not int or not 1 <= request <= 0xffffffff or end.get("request_id") != request:
        raise ValueError("Uncorrelated benchmark boundaries")
    fields = ("sim_us", "raster_us", "compose_us", "submit_us", "wait_us", "present_us", "interval_us",
              "main_render_us", "worker_render_us", "join_us", "service_gap_us", "heap_free", "largest_block", "steps",
              "service_us", "compare_us", "transfer_ownership_us", "completion_observed_us",
              "generated_pixels", "transmitted_pixels", "submissions", "skipped_tiles")
    for sample in samples:
        if sample.get("type") != "sample": raise ValueError("Unexpected record in sample set")
        if sample.get("request_id") != request: raise ValueError("Sample belongs to a different benchmark")
        if any(type(sample.get(k)) is not int or sample[k] < 0 for k in fields): raise ValueError("Invalid sample numeric value")
        if sample["steps"] != 1 or sample["interval_us"] < 1: raise ValueError("Not a one-step-per-present benchmark")
        if sample["largest_block"] > sample["heap_free"]: raise ValueError("Inconsistent heap receipt")
        if not 0 <= sample["transmitted_pixels"] <= sample["generated_pixels"] <= 76800:
            raise ValueError("Invalid pixel accounting")
        if not begin.get("damage") and sample["transmitted_pixels"] != 76800:
            raise ValueError("Incomplete fullscreen pixel workload")
        if sample["completion_observed_us"] > sample["present_us"]:
            raise ValueError("Completion outside presentation interval")
    if not re.fullmatch(r"[0-9a-f]{16}", str(end.get("state_hash", ""))): raise ValueError("Invalid state hash")
    if type(end.get("telemetry_drops")) is not int or end["telemetry_drops"] < 0: raise ValueError("Invalid loss counter")
    if end.get("external_commands") != 0: raise ValueError("Commands disturbed the timed benchmark window")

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
    if name == "transport":
        return [dict(scene=s, preset=0, rows=r, parallel=p, transport=t) for s in ("plasma", "gate", "morphogen")
                for r in (4, 8, 16) for p in (0, 1) for t in ("window", "stream")]
    if name == "damage":
        return [dict(scene=s, preset=p, rows=8, parallel=0, damage=d) for s in ("kaleido", "organism", "attractor")
                for p in range(3) for d in (0, 1)]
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
        for setting in ("cap 0", "hud 0", "pause 0", "palette 0", "params 0.5 0.5", "damage 0", "transport window"):
            require_status(link.configure(setting), args.expected_mac, source)
        for index, case in enumerate(plan(args.plan)):
            for setting in ("damage 0", f'transport {case.get("transport", "window")}', f'scene {case["scene"]}',
                            f'preset {case["preset"]}', f'pipeline {case["rows"]}', f'parallel {case["parallel"]}', f'damage {case.get("damage", 0)}'):
                status = link.configure(setting); require_status(status, args.expected_mac, source)
            if status["scene"] != case["scene"] or status["preset"] != case["preset"] or status["strip_rows"] != case["rows"] or int(status["parallel"]) != case["parallel"]:
                raise ValueError("Device did not apply requested workload")
            link.send(f"bench {args.samples}"); begin = link.until("bench_begin")
            validate_begin(begin, case, status)
            samples = []; deadline = time.monotonic() + args.timeout
            while True:
                record = link.record(max(0.1, deadline-time.monotonic()))
                if record.get("type") == "sample": samples.append(record)
                elif record.get("type") == "bench_end": end = record; break
                if time.monotonic() >= deadline: raise TimeoutError("Benchmark did not complete")
            validate_window(begin, samples, end, args.samples)
            after = link.until("status"); require_status(after, args.expected_mac, source)
            if status.get("telemetry_drops") != end.get("telemetry_drops") or end.get("telemetry_drops") != after.get("telemetry_drops"):
                raise ValueError("Telemetry loss occurred during the window")
            name = f'{index:03d}-{case["scene"]}-p{case["preset"]}-r{case["rows"]}-c{case["parallel"]}-{case.get("transport", "window")}-d{case.get("damage", 0)}.json'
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

def validate_kernels(receipt: dict, repetitions: int) -> None:
    begin, end = receipt["begin"], receipt["end"]
    if begin.get("type") != "kernels_begin" or end.get("type") != "kernels_end" or end.get("pass") is not True:
        raise ValueError("Incomplete or failed kernel campaign")
    if begin.get("request_id") != end.get("request_id") or begin.get("repetitions") != repetitions:
        raise ValueError("Kernel boundary mismatch")
    if begin.get("source") != receipt["identity"]["source"] or begin.get("timer_resolution_ns") != 1000:
        raise ValueError("Kernel source or target clock resolution mismatch")
    if begin.get("clock") != "esp_timer_get_time_us_times_1000": raise ValueError("Unexpected kernel timer")
    if end.get("telemetry_drops") != receipt["identity"]["telemetry_drops"]: raise ValueError("Lost kernel telemetry")
    if end.get("uart_completion_pass") is not True or end.get("numerical_pass") is not True or end.get("rx_pending_bytes") != 0:
        raise ValueError("Kernel timing or input isolation failed")
    if begin.get("uart_driver_tx_bytes") != 0 or begin.get("uart_barrier") != "uart_wait_tx_done_after_unbuffered_writes":
        raise ValueError("Unqualified UART timing isolation")
    if begin.get("display_active") is not False or begin.get("simulation_active") is not False or begin.get("core") not in (0,1):
        raise ValueError("Unexpected kernel execution context")
    if type(end.get("arena_used")) is not int or not 0 < end["arena_used"] <= begin["arena_capacity"]:
        raise ValueError("Invalid kernel workspace accounting")
    checks=receipt["checks"]
    if len(checks)!=len(KERNEL_CHECKS) or {c.get("name") for c in checks}!=KERNEL_CHECKS: raise ValueError("Kernel numerical gates missing or duplicated")
    for check in checks:
        if check.get("pass") is not True or any(type(check.get(k)) not in (int,float) or not math.isfinite(check[k]) for k in ("observed","limit")):
            raise ValueError("Failed or nonfinite kernel numerical gate")
        if not 0 <= check["observed"] <= check["limit"]: raise ValueError("Kernel error exceeds declared limit")
    results=receipt["results"]
    if end.get("checks")!=len(KERNEL_CHECKS) or end.get("cases")!=len(KERNEL_CASES):raise ValueError("Kernel declared workload counts disagree")
    if len(results)!=len(KERNEL_CASES) or {r.get("id") for r in results}!=KERNEL_CASES: raise ValueError("Kernel workloads missing or duplicated")
    if len(receipt["samples"])!=len(KERNEL_CASES)*repetitions: raise ValueError("Kernel sample count mismatch")
    for result in results:
        samples=[s for s in receipt["samples"] if s.get("id")==result["id"]]
        if result.get("repetitions")!=repetitions or [s.get("i") for s in samples]!=list(range(repetitions)):
            raise ValueError("Kernel samples missing, duplicated or reordered")
        values=[s.get("ns") for s in samples]
        if any(type(v) is not int or v<0 or v%1000 for v in values): raise ValueError("Invalid target kernel clock observation")
        ordered=sorted(values)
        expected={"median_ns":ordered[repetitions//2],"p95_ns":ordered[math.ceil(repetitions*.95)-1],"max_ns":ordered[-1]}
        if any(result.get(k)!=v for k,v in expected.items()): raise ValueError("Kernel summary disagrees with raw observations")
        if not re.fullmatch(r"[0-9a-f]{16}",str(result.get("output_hash",""))): raise ValueError("Invalid kernel output hash")
        if type(result.get("work_units")) is not int or result["work_units"]<=0: raise ValueError("Invalid kernel work units")
        if not result.get("workload") or not result.get("equivalence"): raise ValueError("Missing kernel comparison scope")

def capture_kernels(args) -> None:
    source=expected_source(args)
    if not source: raise ValueError("Use an evaluator package or supply --expected-source COMMIT")
    folder=args.out.resolve();folder.mkdir(parents=True,exist_ok=False)
    receipt={"schema":1,"evidence":"physical-kernel-capture","status":"RUNNING","started":utc(),
             "source_expected":source,"board_mac_expected":normalize_mac(args.expected_mac),"checks":[],"results":[],"samples":[]}
    link=None
    try:
        link=Link(args.port,folder/"serial.raw");link.send("status");receipt["identity"]=link.until("status")
        require_status(receipt["identity"],args.expected_mac,source)
        link.send(f"kernels {args.repetitions}");receipt["begin"]=link.until("kernels_begin",args.timeout)
        deadline=time.monotonic()+args.timeout
        while True:
            if time.monotonic()>=deadline: raise TimeoutError("Kernel campaign did not complete")
            record=link.record(max(.1,deadline-time.monotonic()));kind=record.get("type")
            if kind=="kernel_check":receipt["checks"].append(record)
            elif kind=="kernel_result":receipt["results"].append(record)
            elif kind=="kernel_sample":receipt["samples"].append(record)
            elif kind=="kernels_end":receipt["end"]=record;break
            if len(receipt["samples"])>len(KERNEL_CASES)*args.repetitions: raise ValueError("Unexpected extra kernel observations")
        validate_kernels(receipt,args.repetitions)
        receipt["restore"]=link.until("kernels_restore")
        if receipt["restore"].get("pass") is not True:raise ValueError("Scene restoration failed after kernel campaign")
        receipt["after"]=link.until("status");require_status(receipt["after"],args.expected_mac,source)
        if receipt["after"].get("telemetry_drops")!=receipt["end"]["telemetry_drops"]: raise ValueError("Lost kernel completion receipt")
        receipt["status"]="PASS"
        print(f"PASS: {len(receipt['checks'])} numerical gates, {len(receipt['results'])} workloads, {len(receipt['samples'])} raw target samples")
    except Exception as error:
        receipt["status"]="FAIL";receipt["error"]=repr(error);raise
    finally:
        receipt["finished"]=utc();(folder/"kernels.json").write_text(json.dumps(receipt,indent=2)+"\n")
        if link:link.close()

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
    cap.add_argument("--plan", choices=("quick", "portfolio", "display", "transport", "damage"), default="quick")
    cap.add_argument("--samples", type=int, choices=range(1,129), default=96, metavar="1..128")
    cap.add_argument("--timeout", type=float, default=180)
    kernels=sub.add_parser("kernels",help="Capture finite numerical gates and matched target kernel timings")
    kernels.add_argument("--port",required=True);kernels.add_argument("--expected-mac",required=True)
    kernels.add_argument("--expected-source");kernels.add_argument("--out",type=Path,required=True)
    kernels.add_argument("--repetitions",type=int,choices=range(3,102),default=31,metavar="3..101")
    kernels.add_argument("--timeout",type=float,default=180)
    install = sub.add_parser("flash-app", help="Explicitly install app only after identity, partition and backup checks")
    install.add_argument("--port", required=True); install.add_argument("--expected-mac", required=True)
    install.add_argument("--board", required=True, choices=["ESP32-2432S028R"])
    install.add_argument("--package", type=Path, default=ROOT); install.add_argument("--backup", type=Path, required=True)
    args = parser.parse_args()
    if hasattr(args, "timeout") and (not math.isfinite(args.timeout) or args.timeout <= 0):
        parser.error("--timeout must be finite and positive")
    if args.command == "ports":
        from serial.tools import list_ports
        for p in list_ports.comports(): print(f"{p.device}: {p.description} [{p.hwid}]")
    elif args.command == "identify":
        mac, details = identify_mac(args.port); print(details); print("Record this MAC:", mac)
    elif args.command == "capture": capture(args)
    elif args.command == "kernels": capture_kernels(args)
    elif args.command == "flash-app": flash_app(args)

if __name__ == "__main__":
    try: main()
    except (ValueError, RuntimeError, TimeoutError, OSError) as exc:
        print(f"ERROR: {exc}", file=sys.stderr); sys.exit(1)
