"""Capture matched native-resolution CYD scene FPS cohorts through resident UART."""
from __future__ import annotations

import argparse
from datetime import datetime, timezone
import json
import math
from pathlib import Path
import statistics
import time

import serial


HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
TARGET_MAC = "b8:bb:11:82:b2:24"
STATUS_TYPES = {"status", "touch_status", "resource_status", "ota_status"}
SAMPLES = 96
FPS_TARGET = 28
INTERVAL_LIMIT_US = 35_714  # floor(1,000,000 / 28): every sample must be faster than 28 FPS.
REPEATS = 6
MAX_COHORT_ATTEMPTS = 3
GALLERY_PALETTES = {
    "voxelworld": (2, 1, 0), "tidelock": (2, 1, 0),
    "renaissance": (2, 6, 7), "expedition": (4, 0, 5),
}


class CohortIntegrityError(RuntimeError):
    """A timed cohort ended, but its serial evidence was incomplete or invalid."""


def parse_horizon_row(value: str) -> int:
    if value.lower() == "auto":
        return -1
    try:
        row = int(value, 10)
    except ValueError as error:
        raise argparse.ArgumentTypeError("horizon must be auto or an integer row") from error
    if not 32 <= row <= 144:
        raise argparse.ArgumentTypeError("horizon row must be from 32 through 144")
    return row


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

    def close(self) -> None:
        if self.port.is_open:
            self.port.close()
        self.raw.close()

    def log(self, direction: str, data: bytes) -> None:
        if data:
            record = {"t_ns": time.monotonic_ns() - self.start_ns,
                      "direction": direction, "hex": data.hex()}
            self.raw.write(json.dumps(record, separators=(",", ":")) + "\n")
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
            try:
                record = json.loads(line.decode("utf-8"))
            except (UnicodeDecodeError, json.JSONDecodeError) as error:
                # Preserve the exact raw UART bytes in the companion log, mark
                # this cohort invalid, and continue draining until bench_end.
                # Never send cleanup/config commands into an active benchmark.
                self.records.append({"type": "malformed_json", "reason": str(error),
                                     "line_hex": line.hex()})
                continue
            if isinstance(record, dict):
                self.records.append(record)

    def wait(self, predicate, timeout: float, label: str):
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            self.pump()
            value = predicate(self.records)
            if value is not None:
                return value
        raise TimeoutError(f"timeout waiting for {label}; recent={self.records[-8:]}")

    def status_bundle(self, request_id: int, command: str = "status") -> dict[str, dict]:
        start = len(self.records)
        self.send(request_id, command)

        def complete(records):
            current = records[start:]
            errors = [row for row in current if row.get("type") == "error"
                      and row.get("request_id") in (None, request_id)]
            if errors:
                raise RuntimeError(f"command {command!r} failed: {errors[-1]}")
            bundle = {row.get("type"): row for row in current
                      if row.get("request_id") == request_id and row.get("type") in STATUS_TYPES}
            return bundle if STATUS_TYPES <= bundle.keys() else None

        return self.wait(complete, 12, f"status bundle after {command}")

    def bench(self, request_id: int, case: dict) -> dict:
        start = len(self.records)
        self.send(request_id, f"bench {SAMPLES}")

        def complete(records):
            current = [row for row in records[start:] if row.get("request_id") == request_id]
            begin = next((row for row in current if row.get("type") == "bench_begin"), None)
            end = next((row for row in current if row.get("type") == "bench_end"), None)
            samples = [row for row in current if row.get("type") == "sample"]
            if begin and end:
                malformed = [row for row in records[start:] if row.get("type") == "malformed_json"]
                return {"begin": begin, "samples": samples, "end": end,
                        "malformed_lines": malformed}
            return None

        result = self.wait(complete, 180, "complete 96-frame benchmark")
        begin, samples, end = result["begin"], result["samples"], result["end"]
        if end.get("samples") != SAMPLES or len(samples) != SAMPLES:
            raise CohortIntegrityError(
                f"bench_end arrived with {len(samples)}/{SAMPLES} valid samples; "
                f"malformed_lines={len(result['malformed_lines'])}")
        expected = {
            "scene": case["scene"], "preset": case["preset"], "palette": case["palette"],
            "seed": case["seed"], "model": "default", "hud": False,
            "cap_fps": 0, "strip_rows": case["pipeline"],
            "parallel": bool(case["parallel"]), "compute": bool(case["compute"]),
            "transport": case["transport"], "damage": False,
            "horizon_override_row": case["horizon_row"],
            "x": case["param_x"], "y": case["param_y"],
        }
        mismatches = {key: (begin.get(key), value) for key, value in expected.items() if begin.get(key) != value}
        if mismatches:
            raise RuntimeError(f"benchmark configuration mismatch: {mismatches}")
        if [row.get("i") for row in samples] != list(range(SAMPLES)):
            raise CohortIntegrityError("timed samples are missing or unordered")
        if any(row.get("steps") != 1 for row in samples):
            raise RuntimeError("benchmark did not run exactly one fixed simulation step per present")
        if not case["damage"] and any(row.get("transmitted_pixels") != 76800 for row in samples):
            raise RuntimeError("expected complete native 320x240 frame transfer")
        telemetry_drops_end = end.get("telemetry_drops")
        telemetry_drops_baseline = int(case.get("telemetry_drops_baseline", 0))
        if telemetry_drops_end != telemetry_drops_baseline or end.get("external_commands") != 0:
            raise CohortIntegrityError(
                f"benchmark isolation/loss failure: baseline_drops={telemetry_drops_baseline}, end={end}")
        intervals = [int(row["interval_us"]) for row in samples]
        ordered = sorted(intervals)
        limit_us = case["max_interval_limit_us"]
        result["summary"] = {
            "median_interval_us": int(statistics.median(intervals)),
            "p95_interval_us": ordered[math.ceil(0.95 * len(ordered)) - 1],
            "max_interval_us": max(intervals),
            "samples_over_target_limit": sum(value > limit_us for value in intervals),
            "max_interval_limit_us": limit_us,
            "fps_target_strictly_over": case["fps_target"],
            "meets_target_all_samples": max(intervals) <= limit_us,
            # Retain these historical keys for readers of older reports.
            "samples_over_28fps_limit": sum(value > INTERVAL_LIMIT_US for value in intervals),
            "meets_over_28fps_all_samples": max(intervals) <= INTERVAL_LIMIT_US,
            "median_update_us": int(statistics.median(int(row["sim_us"]) for row in samples)),
            "median_raster_us": int(statistics.median(int(row["raster_us"]) for row in samples)),
            "median_present_us": int(statistics.median(int(row["present_us"]) for row in samples)),
            "min_heap_free": min(int(row["heap_free"]) for row in samples),
            "min_largest_block": min(int(row["largest_block"]) for row in samples),
            "frame_hash": end.get("frame_hash"),
            "state_hash": end.get("state_hash"),
            "telemetry_drops_baseline": telemetry_drops_baseline,
            "telemetry_drops_end": telemetry_drops_end,
            "telemetry_drops_delta": int(telemetry_drops_end) - telemetry_drops_baseline,
        }
        return result


def verify_identity(bundle: dict[str, dict], expected_tree: str) -> None:
    status, ota = bundle["status"], bundle["ota_status"]
    if status.get("mac", "").lower() != TARGET_MAC:
        raise RuntimeError(f"mission MAC mismatch: {status.get('mac')}")
    expected = ("ESP32-2432S028R-ILI9341", "ESP32-D0WD-V3", 2, 240,
                40000000, 4194304, 0, 320, 240, 5)
    observed = (status.get("board"), status.get("chip"), status.get("cores"),
                status.get("cpu_mhz"), status.get("lcd_hz"), status.get("flash_bytes"),
                status.get("psram_bytes"), status.get("width"), status.get("height"),
                status.get("rotation"))
    if observed != expected or status.get("ready") is not True:
        raise RuntimeError(f"unexpected or not-ready board: {observed}, ready={status.get('ready')}")
    if ota.get("source_tree_sha256") != expected_tree or ota.get("image_state") != 2 or ota.get("state_result") != 0:
        raise RuntimeError(f"running candidate identity/validity mismatch: {ota}")
    if ota.get("selected_offset") != ota.get("running_offset") or ota.get("qualification_reject") is not False:
        raise RuntimeError(f"running OTA image not selected/valid: {ota}")


def args_parse() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--package", type=Path, required=True, help="nested ota-app-only folder for the installed image")
    parser.add_argument("--port", default="COM28", choices=("COM28",),
                        help="fixed mission CYD port; other specimen ports are intentionally excluded")
    parser.add_argument("--scene", action="append", required=True, help="scene id; repeat for multiple scenes")
    parser.add_argument("--preset", type=int, action="append", default=None, help="preset; repeat, default 0,1,2")
    parser.add_argument("--parallel", type=int, action="append", default=None, choices=(0, 1), help="row parallel setting")
    parser.add_argument("--compute", type=int, action="append", default=None, choices=(0, 1), help="compute worker setting")
    parser.add_argument("--transport", action="append", default=None, choices=("window", "stream"))
    parser.add_argument("--pipeline", type=int, action="append", default=None, choices=(1, 4, 8, 16))
    parser.add_argument("--params", nargs=2, type=float, action="append", metavar=("X", "Y"),
                        help="normalized scene parameters; repeat. Default: 0.5 0.5")
    parser.add_argument("--horizon-row", type=parse_horizon_row, action="append",
                        help="live framing row or auto; repeat for matched rows. Default: scene auto")
    parser.add_argument("--repeats", type=int, default=REPEATS, choices=range(1, 11),
                        help="96-frame cohorts per configuration (default: 6)")
    parser.add_argument("--leave-scene", help="scene id to leave animated on the display; defaults to first tested scene")
    parser.add_argument("--samples", type=int, default=SAMPLES, choices=(96,))
    parser.add_argument("--fps-target", type=int, choices=(12, 16, 20, 24, 28, 30), default=FPS_TARGET,
                        help="strict per-sample interval ceiling; default: historical 28 fps stretch target")
    parser.add_argument("--gallery-palettes", action="store_true",
                        help="use the native gallery palette for each supported scene/preset (otherwise palette 0)")
    parser.add_argument("--output", type=Path, default=HERE / "campaign-001")
    args = parser.parse_args()
    args.package = args.package.resolve() if args.package.is_absolute() else (ROOT / args.package).resolve()
    args.output = args.output.resolve() if args.output.is_absolute() else (ROOT / args.output).resolve()
    args.presets = args.preset or [0, 1, 2]
    args.parallels = args.parallel or [1]
    args.computes = args.compute or [1]
    args.transports = args.transport or ["window", "stream"]
    args.pipelines = args.pipeline or [16]
    args.param_pairs = [[round(x, 6), round(y, 6)] for x, y in
                        (args.params or [[0.5, 0.5]])]
    args.horizon_rows = args.horizon_row or [-1]
    args.max_interval_limit_us = 1_000_000 // args.fps_target
    if any(not math.isfinite(value) or value < 0.0 or value > 1.0
           for pair in args.param_pairs for value in pair):
        raise ValueError("scene parameters must be finite values in [0,1]")
    if args.samples != SAMPLES:
        raise ValueError("qualification requires 96 timed frames")
    return args


def main() -> int:
    args = args_parse()
    manifest = json.loads((args.package / "manifest.json").read_text(encoding="utf-8"))
    if manifest.get("package_type") != "resident-serial-ota-app-only":
        raise ValueError("package manifest is not resident app-only")
    expected_tree = manifest["source_tree_sha256"]
    args.output.mkdir(parents=True, exist_ok=False)
    raw_path = args.output / "uart.jsonl"
    result = {
        "schema": 1,
        "outcome": "RUNNING",
        "started_utc": datetime.now(timezone.utc).isoformat(),
        "port": args.port, "dtr": False, "rts": False,
        "target_mac": TARGET_MAC,
        "source_tree_sha256": expected_tree,
        "firmware_sha256": manifest["files"]["firmware/firmware.bin"]["sha256"],
        "samples_per_cohort": SAMPLES,
        "repetitions_per_configuration": args.repeats,
        "max_cohort_attempts": MAX_COHORT_ATTEMPTS,
        "fps_target_strictly_over": args.fps_target,
        "max_interval_limit_us": args.max_interval_limit_us,
        "horizon_rows": args.horizon_rows,
        "physical_scope": "UART benchmark timing; no LCD GRAM readback",
        "cohorts": [],
        "invalid_attempts": [],
    }
    link: Link | None = None
    identity_verified = False
    request_id = 1000
    try:
        link = Link(args.port, raw_path)
        quiet_until = time.monotonic() + 0.35
        while time.monotonic() < quiet_until:
            link.pump()
            if link.records:
                quiet_until = time.monotonic() + 0.15
        initial = link.status_bundle(request_id)
        request_id += 1
        verify_identity(initial, expected_tree)
        identity_verified = True
        result["initial_status"] = initial

        cases = []
        for scene in args.scene:
            for preset in args.presets:
                for param_x, param_y in args.param_pairs:
                    for horizon_row in args.horizon_rows:
                        for transport in args.transports:
                            for pipeline in args.pipelines:
                                for parallel in args.parallels:
                                    for compute in args.computes:
                                        palettes = GALLERY_PALETTES.get(scene, (0, 0, 0))
                                        palette = palettes[preset] if args.gallery_palettes else 0
                                        cases.append({"scene": scene, "preset": preset, "transport": transport,
                                                      "pipeline": pipeline, "parallel": parallel,
                                                      "compute": compute, "param_x": param_x,
                                                      "param_y": param_y, "horizon_row": horizon_row,
                                                      "palette": palette, "fps_target": args.fps_target,
                                                      "max_interval_limit_us": args.max_interval_limit_us,
                                                      "damage": False})
        total_cohorts = len(cases) * args.repeats
        completed_cohorts = 0
        for case in cases:
            config = (
                "hud 0", "cap 0", f"transport {case['transport']}", "damage 0",
                f"pipeline {case['pipeline']}", f"parallel {case['parallel']}",
                f"compute {case['compute']}", "pause 0",
                "horizon auto" if case["horizon_row"] < 0 else f"horizon {case['horizon_row']}",
                f"palette {case['palette']}",
                f"scene {case['scene']}", f"preset {case['preset']}",
                f"params {case['param_x']:.6f} {case['param_y']:.6f}",
            )
            for command in config:
                bundle = link.status_bundle(request_id, command)
                request_id += 1
                verify_identity(bundle, expected_tree)
            configured = link.status_bundle(request_id)
            request_id += 1
            verify_identity(configured, expected_tree)
            status = configured["status"]
            for key, expected in (("scene", case["scene"]), ("preset", case["preset"]),
                                  ("palette", case["palette"]), ("model", "default"),
                                  ("horizon_override_row", case["horizon_row"]), ("hud", False),
                                  ("cap_fps", 0), ("parallel", bool(case["parallel"])),
                                  ("compute", bool(case["compute"])),
                                  ("x", case["param_x"]), ("y", case["param_y"]),
                                  ("strip_rows", case["pipeline"]),
                                  ("transport", case["transport"]), ("damage", False)):
                if status.get(key) != expected:
                    raise RuntimeError(f"pre-benchmark setup mismatch {key}: {status}")
            case["seed"] = status["seed"]
            case["telemetry_drops_baseline"] = int(status.get("telemetry_drops", 0))
            for repeat in range(args.repeats):
                cohort = None
                for attempt in range(1, MAX_COHORT_ATTEMPTS + 1):
                    try:
                        cohort = link.bench(request_id, case)
                        request_id += 1
                        break
                    except CohortIntegrityError as error:
                        result["invalid_attempts"].append({
                            "case": {**case, "repeat": repeat},
                            "attempt": attempt,
                            "request_id": request_id,
                            "error": str(error),
                        })
                        request_id += 1
                        (args.output / "results.json").write_text(
                            json.dumps(result, indent=2) + "\n", encoding="utf-8")
                if cohort is None:
                    raise RuntimeError(
                        f"no valid cohort after {MAX_COHORT_ATTEMPTS} attempts: {case}, repeat={repeat}")
                cohort["case"] = {**case, "repeat": repeat}
                result["cohorts"].append(cohort)
                (args.output / "results.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
                completed_cohorts += 1
                summary = cohort["summary"]
                print(f"[{completed_cohorts}/{total_cohorts}] {case['scene']} p{case['preset']} "
                      f"params={case['param_x']:.2f},{case['param_y']:.2f} "
                      f"horizon={case['horizon_row']} "
                      f"{case['transport']} r{repeat + 1}/{args.repeats}: "
                      f"median={summary['median_interval_us']}us "
                      f"p95={summary['p95_interval_us']}us "
                      f"max={summary['max_interval_us']}us "
                      f"pass{case['fps_target']}={summary['meets_target_all_samples']}", flush=True)

        # The capture is valid even if the FPS target fails; report performance separately.
        result["all_cohorts_meet_target_all_samples"] = all(
            cohort["summary"]["meets_target_all_samples"] for cohort in result["cohorts"])
        result["all_cohorts_meet_over_28fps"] = all(
            cohort["summary"]["meets_over_28fps_all_samples"] for cohort in result["cohorts"])
        result["outcome"] = "MEASURED"
    except Exception as error:
        result["outcome"] = "FAILED_CAPTURE"
        result["error"] = f"{type(error).__name__}: {error}"
        raise
    finally:
        if link is not None:
            try:
                if not identity_verified:
                    raise RuntimeError("identity was not verified; no state-changing restore commands sent")
                # Re-check identity immediately before restoring state. Never send a command
                # after an identity/status failure, even if the serial port still responds.
                result["final_status"] = link.status_bundle(request_id)
                request_id += 1
                verify_identity(result["final_status"], expected_tree)
                leave = args.leave_scene or args.scene[0]
                for command in ("hud 0", "cap 30", "damage 0", "transport window", "pipeline 16",
                                "parallel 1", "compute 1", "horizon auto", f"scene {leave}", "pause 0"):
                    bundle = link.status_bundle(request_id, command)
                    request_id += 1
                    verify_identity(bundle, expected_tree)
                result["final_status"] = link.status_bundle(request_id)
                verify_identity(result["final_status"], expected_tree)
            except Exception as error:
                result["restore_error"] = f"{type(error).__name__}: {error}"
                if identity_verified:
                    result["outcome"] = "FAILED_RESTORE"
            finally:
                link.close()
        result["finished_utc"] = datetime.now(timezone.utc).isoformat()
        (args.output / "results.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")

    summary = [{"scene": row["case"]["scene"], "preset": row["case"]["preset"],
                "param_x": row["case"]["param_x"], "param_y": row["case"]["param_y"],
                "horizon_row": row["case"]["horizon_row"],
                "repeat": row["case"]["repeat"],
                "parallel": row["case"]["parallel"], "compute": row["case"]["compute"],
                "transport": row["case"]["transport"], "median_us": row["summary"]["median_interval_us"],
                "p95_us": row["summary"]["p95_interval_us"], "max_us": row["summary"]["max_interval_us"],
                "palette": row["case"]["palette"],
                "passes_target": row["summary"]["meets_target_all_samples"],
                "passes_28fps": row["summary"]["meets_over_28fps_all_samples"],
                "telemetry_drops_delta": row["summary"]["telemetry_drops_delta"]}
               for row in result["cohorts"]]
    (args.output / "summary.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"outcome": result["outcome"],
                      "fps_target_strictly_over": args.fps_target,
                      "all_cohorts_meet_target_all_samples": result.get("all_cohorts_meet_target_all_samples"),
                      "all_cohorts_meet_over_28fps": result.get("all_cohorts_meet_over_28fps"),
                      "summary": summary,
                      "final_scene": result.get("final_status", {}).get("status", {}).get("scene")}, indent=2))
    return 0 if result["outcome"] == "MEASURED" else 1


if __name__ == "__main__":
    raise SystemExit(main())
