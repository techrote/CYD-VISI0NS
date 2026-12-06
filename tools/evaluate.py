#!/usr/bin/env python3
"""Explicit owner-operated CYD identification, capture and selected installation."""
from __future__ import annotations
import argparse
import csv
import hashlib
import hmac
import json
import math
import re
import shutil
import struct
import subprocess
import sys
import time
from datetime import datetime, timezone
from pathlib import Path

SCENES = ["plasma", "interference", "warp", "spectral", "fractal", "gate", "ashfire", "kaleido",
          "glyphfall", "attractor", "flowfield", "morphogen", "excitable", "organism", "feedback", "voxel", "reticulum", "fluid", "voxelworld", "tidelock",
          "squallglass", "canopy", "riftvoxel", "solarflux", "saltglass", "stormglass", "verdantsink", "citadelpass", "stormglass-v2a", "stormglass-v2b", "renaissance", "expedition", "atlas-celestial", "atlas-biomes", "atlas-voyager", "strata-depths", "strata-skyworks", "strata-frontier", "volume-relics", "volume-life", "volume-horizons", "kinetic-cosmos", "kinetic-life", "kinetic-machina", "aether-storm", "aether-ecology", "aether-cosmos", "hydro-mirror", "hydro-shoals", "hydro-rivers", "nimbus-skies", "nimbus-climes", "nimbus-expeditions", "radiance-polar", "radiance-nebula", "radiance-expeditions", "prism-gates", "prism-life", "prism-expeditions", "prism-topology", "prism-architecture", "prism-harmonics", "prism-voyages", "prism-manifolds", "prism-monuments", "prism-resonance", "prism-gravity", "prism-polyhedra", "prism-arcades", "prism-fields", "prism-infinity", "prism-curvature", "prism-megastructures", "prism-weaves", "prism-deepflight", "prism-vector-assault", "prism-tunnel-wars", "prism-battlezone-horizons", "prism-arcade-flux", "prism-space-battle", "prism-vector-racing", "prism-vector-mazes", "prism-planetary", "vault-depths", "vault-relics", "vault-expeditions", "vault-bastions", "vault-machina", "vault-living", "vault-deepways", "vault-skylines", "vault-geology", "vault-infrastructure", "vault-xeno", "vault-kinetic-machina", "vault-transforming", "vault-biomechanics", "vault-dynamic-expeditions", "vault-velocity-machina", "vault-adaptive-structures", "vault-rapid-biosystems", "vault-fast-descents"]
# Exact classic-family model strings returned by the pinned Arduino core's
# Esp.cpp. An ESP32 prefix alone would also admit S2/C6 and future families.
CLASSIC_CHIPS = {"ESP32-D0WDQ6-V3", "ESP32-D0WDQ6", "ESP32-D0WD-V3", "ESP32-D0WD",
                 "ESP32-D2WD", "ESP32-PICO-D2", "ESP32-PICO-D4", "ESP32-PICO-V3-02", "ESP32-D0WDR2-V3"}
# Independent capture contract for the frozen 23-case / 14-gate laboratory.
# Units and representation are part of a matched workload, not optional labels.
KERNEL_WORKLOADS = {
    "oscillator_float": (320, "320 pixel oscillator", "Q15 double oracle <=1.1 code"),
    "oscillator_lut": (320, "320 pixel oscillator", "Q15 double oracle <=1.1 code"),
    "oscillator_branchless": (320, "320 pixel oscillator", "exact lookup output"),
    "oscillator_unrolled": (320, "320 pixel oscillator", "exact lookup output"),
    "oscillator_rotation": (320, "320 pixel oscillator", "320 sample block <=3 Q15 codes"),
    "field_direct_float": (2560, "320x8 three-wave strip", "matched field <=1 intensity code"),
    "field_separable_lut": (2560, "320x8 three-wave strip", "matched field <=1 intensity code"),
    "diffusion_scalar": (12288, "128x96 Jacobi field", "exact byte output"),
    "diffusion_rows": (12288, "128x96 Jacobi field", "exact byte output"),
    "life_scalar": (12288, "128x96 B3/S23 field", "exact cell output"),
    "life_rolling_columns": (12288, "128x96 B3/S23 field", "exact cell output"),
    "life_native_bits": (12288, "128x96 B3/S23 packed field", "exact cells; pack/unpack excluded"),
    "feedback_scalar": (2560, "320x8 RGB565 decay strip", "exact RGB565 output"),
    "feedback_separated_lanes": (2560, "320x8 RGB565 decay strip", "exact RGB565 output"),
    "particles_aos": (512, "512 particle positions", "exact float output"),
    "particles_soa": (512, "512 particle positions", "exact float output"),
    "indexed_expand": (2560, "320x8 indexed to RGB565", "exact palette mapping"),
    "reconstruct_bilinear_scalar": (2560, "81x61 to 320x8 intensity strip", "exact byte reconstruction"),
    "reconstruct_bilinear_cached": (2560, "81x61 to 320x8 intensity strip", "exact byte reconstruction"),
    "rgb565_swap_scalar": (2560, "320x8 RGB565 swap; aligned4", "exact independent byte-order oracle"),
    "rgb565_swap_pairs": (2560, "320x8 RGB565 swap; aligned4", "exact independent byte-order oracle"),
    "rgb565_blend_scalar": (2560, "320x8 RGB565/indexed crossfade", "exact channel-rounded alpha91"),
    "rgb565_blend_lanes": (2560, "320x8 RGB565/indexed crossfade", "exact channel-rounded alpha91"),
}
KERNEL_LIMITS = {
    "oscillator_float": 1.1, "oscillator_lut": 1.1, "oscillator_branchless": 1.1,
    "oscillator_unrolled": 1.1, "oscillator_rotation": 3, "matched_spatial_field": 1,
    "matched_diffusion": 0, "matched_life_rows": 0, "matched_life_native_bits": 0,
    "matched_rgb565_decay": 0, "matched_particle_layout": 0, "matched_bilinear_reconstruction": 0,
    "matched_rgb565_swap": 0, "matched_rgb565_blend": 0,
}
KERNEL_CASES, KERNEL_CHECKS = set(KERNEL_WORKLOADS), set(KERNEL_LIMITS)
KERNEL_EXACT_HASH_GROUPS = (
    ("oscillator_lut", "oscillator_branchless", "oscillator_unrolled"),
    ("diffusion_scalar", "diffusion_rows"), ("life_scalar", "life_rolling_columns"),
    ("feedback_scalar", "feedback_separated_lanes"),
    ("reconstruct_bilinear_scalar", "reconstruct_bilinear_cached"),
    ("rgb565_swap_scalar", "rgb565_swap_pairs"), ("rgb565_blend_scalar", "rgb565_blend_lanes"),
)
ROOT = Path(__file__).resolve().parents[1]
from source_tree_fingerprint import source_tree_dirty, source_tree_sha256

EXPECTED_DUAL_OTA_PARTITIONS = (
    ("nvs", 1, 2, 0x9000, 0x5000, 0),
    ("otadata", 1, 0, 0xE000, 0x2000, 0),
    ("app0", 0, 0x10, 0x10000, 0x180000, 0),
    ("app1", 0, 0x11, 0x190000, 0x180000, 0),
    ("spiffs", 1, 0x82, 0x310000, 0x0F0000, 0),
)
EXPECTED_LEGACY_SINGLE_OTA_PARTITIONS = (
    ("nvs", 1, 2, 0x9000, 0x5000, 0),
    ("otadata", 1, 0, 0xE000, 0x2000, 0),
    ("app0", 0, 0x10, 0x10000, 0x300000, 0),
    ("spiffs", 1, 0x82, 0x310000, 0x0F0000, 0),
)

def partition_csv_entries(path: Path) -> tuple[tuple[str, int, int, int, int, int], ...]:
    types = {"app": 0, "data": 1}
    subtypes = {"app": {"ota_0": 0x10, "ota_1": 0x11},
                "data": {"ota": 0, "nvs": 2, "spiffs": 0x82}}
    entries = []
    with path.open(newline="", encoding="ascii") as source:
        rows = csv.reader(line for line in source if line.strip() and not line.lstrip().startswith("#"))
        for row in rows:
            if len(row) != 6:
                raise ValueError("Partition CSV row must have six fields")
            name, kind, subtype, offset, size, flags = (value.strip() for value in row)
            if kind not in types or subtype not in subtypes[kind]:
                raise ValueError("Unexpected partition type/subtype in CSV")
            if flags:
                raise ValueError("Unexpected partition flags in candidate CSV")
            try:
                entry = (name, types[kind], subtypes[kind][subtype], int(offset, 0), int(size, 0), 0)
            except ValueError as error:
                raise ValueError("Invalid partition offset/size in CSV") from error
            entries.append(entry)
    return tuple(entries)

def partition_binary_entries(data: bytes) -> tuple[tuple[str, int, int, int, int, int], ...]:
    entries = []
    offset = 0
    while offset + 32 <= len(data) and data[offset:offset + 2] == b"\xaa\x50":
        magic, kind, subtype, start, size, label_raw, flags = struct.unpack_from("<HBBII16sI", data, offset)
        if magic != 0x50AA:
            raise ValueError("Invalid partition binary entry magic")
        label = label_raw.split(b"\0", 1)[0].decode("ascii")
        entries.append((label, kind, subtype, start, size, flags))
        offset += 32
    if not entries or offset + 32 > len(data) or data[offset:offset + 2] != b"\xeb\xeb":
        raise ValueError("Partition binary lacks its MD5 record")
    if data[offset + 2:offset + 16] != b"\xff" * 14:
        raise ValueError("Unexpected partition binary MD5 record padding")
    if data[offset + 16:offset + 32] != hashlib.md5(data[:offset]).digest():
        raise ValueError("Partition binary MD5 does not match its entries")
    if data[offset + 32:] != b"\xff" * (len(data) - offset - 32):
        raise ValueError("Unexpected bytes after partition binary MD5 record")
    return tuple(entries)

def validate_dual_ota_table(package: Path, manifest: dict) -> None:
    table = manifest.get("partition_table", {})
    if table != {"csv": "partitions-dual-ota.csv", "binary": "firmware/partitions.bin",
                 "flash_bytes": 4194304, "ota_slot_bytes": 0x180000}:
        raise ValueError("Unexpected dual-OTA partition-table declaration")
    csv_path = package / table["csv"]
    csv_record = manifest.get("files", {}).get(table["csv"])
    csv_bytes = csv_path.read_bytes()
    if not csv_record or len(csv_bytes) != csv_record.get("bytes") or hashlib.sha256(csv_bytes).hexdigest() != csv_record.get("sha256"):
        raise ValueError("Partition CSV checksum/size mismatch")
    if partition_csv_entries(csv_path) != EXPECTED_DUAL_OTA_PARTITIONS:
        raise ValueError("Partition CSV does not preserve the approved NVS/otadata/SPIFFS layout")
    binary = (package / table["binary"]).read_bytes()
    if partition_binary_entries(binary) != partition_csv_entries(csv_path):
        raise ValueError("Partition binary entries do not match the packaged CSV")

def validate_current_migration_table(current_binary: bytes, proposed_binary: bytes) -> None:
    try:
        current = partition_binary_entries(current_binary)
    except ValueError as error:
        raise ValueError("Current partition table is not the known original single-slot or dual-slot CYD layout") from error
    proposed = partition_binary_entries(proposed_binary)
    if current not in (EXPECTED_LEGACY_SINGLE_OTA_PARTITIONS, EXPECTED_DUAL_OTA_PARTITIONS):
        raise ValueError("Current partition table is not the known original single-slot or dual-slot CYD layout")
    preserved = {"nvs", "otadata", "spiffs"}
    if tuple(entry for entry in current if entry[0] in preserved) != tuple(
            entry for entry in proposed if entry[0] in preserved):
        raise ValueError("Current NVS/otadata/SPIFFS data ranges differ from the proposed migration table")
def utc() -> str: return datetime.now(timezone.utc).isoformat()
def reject_json_constant(value: str): raise ValueError("Nonfinite JSON constant: "+value)
def default_model(scene: str) -> str:
    return "q15" if scene=="morphogen" else "maccormack" if scene=="fluid" else "default"
def normalize_mac(value: str) -> str:
    value = value.lower().replace("-", ":")
    if not re.fullmatch(r"(?:[0-9a-f]{2}:){5}[0-9a-f]{2}", value): raise ValueError("Expected a six-byte board MAC")
    return value

def require_status(status: dict, mac: str | None, source: str | None) -> None:
    if status.get("type") != "status" or status.get("schema") != 1: raise ValueError("Not a VISI0NS status receipt")
    if status.get("ready") is not True:
        raise ValueError("Firmware application is unavailable: " + str(status.get("failure", "inspect serial boot log")))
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
                "model": case.get("model", default_model(case["scene"])),
                "parallel": bool(case["parallel"]), "compute": bool(case.get("compute", 0)), "transport": case.get("transport", "window"),
                "damage": bool(case.get("damage", 0)), "x": 0.5, "y": 0.5,
                "cap_fps": 0, "hud": False, "warmup": 30, "simulation": "one-fixed-step-per-present",
                "seed": before["seed"], "source": before["source"], "palette": case.get("palette", 0)}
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
    if not re.fullmatch(r"[0-9a-f]{16}", str(end.get("frame_hash", ""))) or end.get("frame_hash_scope")!="post-window-software-raster":
        raise ValueError("Missing complete software frame oracle")
    if type(end.get("telemetry_drops")) is not int or end["telemetry_drops"] < 0: raise ValueError("Invalid loss counter")
    if end.get("external_commands") != 0: raise ValueError("Commands disturbed the timed benchmark window")

def matched_oracle(begin: dict, end: dict, references: dict) -> str:
    # Pipeline, transport and worker choices must not alter a matched model.
    # Cross-compiler and cross-chip floating-point agreement is a separate gate.
    key=tuple(begin[name] for name in ("source","scene","preset","model","seed","palette","x","y","hud","warmup","samples","simulation","dt"))
    observed=(end["state_hash"],end["frame_hash"])
    if key not in references:
        references[key]=observed
        return "reference"
    if references[key]!=observed:raise ValueError("Matched workload changed its final state or software frame")
    return "exact"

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
                try: result = json.loads(line,parse_constant=reject_json_constant)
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
        self.send(text); return self.status_bundle()
    def status_bundle(self, timeout: float=15) -> dict:
        deadline=time.monotonic()+timeout
        status=self.until("status",max(.1,deadline-time.monotonic()))
        status["touch"]=self.until("touch_status",max(.1,deadline-time.monotonic()))
        status["resources"]=self.until("resource_status",max(.1,deadline-time.monotonic()))
        if status["resources"].get("scene")!=status.get("scene"):raise ValueError("Resource receipt belongs to a different scene")
        return status

def plan(name: str) -> list[dict]:
    quick = ["plasma", "gate", "ashfire", "flowfield", "morphogen", "feedback"]
    if name == "quick": return [dict(scene=s, preset=0, rows=8, parallel=0) for s in quick]
    if name == "voxelworld":
        # Compare serial and dual-core projection for all three worlds with
        # each scene's gallery palette held constant across the matched pair.
        palettes = (2, 1, 0)
        return [dict(scene="voxelworld", preset=preset, palette=palettes[preset], rows=8,
                     parallel=0, compute=compute)
                for preset in range(3) for compute in (0, 1)]
    if name == "tidelock":
        # Qualify all canyon profiles on the best previously measured display
        # path; compare projection on the main core versus the compute worker.
        palettes = (2, 1, 0)
        return [dict(scene="tidelock", preset=preset, palette=palettes[preset], rows=16,
                     parallel=1, compute=compute)
                for preset in range(3) for compute in (0, 1)]
    if name in ("voxelreference", "voxelrenaissance"):
        # Explicit finite two-repeat campaign. Reference plan can be run on
        # candidate 004 and its successor after separate owner authorisation.
        families = (("voxelworld", (2, 1, 0)), ("tidelock", (2, 1, 0))) if name == "voxelreference" else (
            ("renaissance", (2, 6, 7)), ("expedition", (4, 0, 5)))
        return [dict(scene=scene, preset=preset, palette=palettes[preset], rows=16,
                     parallel=1, compute=1, transport="stream", cycle=cycle)
                for cycle in range(2) for scene, palettes in families for preset in range(3)]
    if name == "atlas":
        families = (("atlas-celestial", (2, 1, 3)), ("atlas-biomes", (3, 7, 2)), ("atlas-voyager", (7, 4, 2)))
        return [dict(scene=scene, preset=p, palette=palettes[p], rows=16, parallel=1, compute=1,
                     transport="stream", cycle=cycle)
                for cycle in range(2) for scene, palettes in families for p in range(3)]
    if name == "strata":
        families = (("strata-depths", (2, 1, 7)), ("strata-skyworks", (2, 7, 4)), ("strata-frontier", (3, 2, 1)))
        return [dict(scene=scene, preset=p, palette=palettes[p], rows=16, parallel=1, compute=1,
                     transport="stream", cycle=cycle)
                for cycle in range(2) for scene, palettes in families for p in range(3)]
    if name == "volume":
        families = (("volume-relics", (2, 3, 5)), ("volume-life", (7, 2, 3)), ("volume-horizons", (4, 1, 1)))
        return [dict(scene=scene, preset=p, palette=palettes[p], rows=16, parallel=1, compute=1,
                     transport="stream", cycle=cycle)
                for cycle in range(2) for scene, palettes in families for p in range(3)]
    if name == "kinetic":
        families = (("kinetic-cosmos", (2, 3, 5)), ("kinetic-life", (3, 7, 2)), ("kinetic-machina", (4, 3, 1)))
        return [dict(scene=scene, preset=p, palette=palettes[p], rows=16, parallel=1, compute=1,
                     transport="stream", cycle=cycle)
                for cycle in range(2) for scene, palettes in families for p in range(3)]
    if name == "aether":
        families = (("aether-storm", (2, 6, 1)), ("aether-ecology", (7, 4, 2)), ("aether-cosmos", (1, 5, 1)))
        return [dict(scene=scene, preset=p, palette=palettes[p], rows=16, parallel=1, compute=1,
                     transport="stream", cycle=cycle)
                for cycle in range(2) for scene, palettes in families for p in range(3)]
    if name == "hydrosphere":
        families = (("hydro-mirror", (2, 1, 6)), ("hydro-shoals", (2, 7, 5)), ("hydro-rivers", (2, 1, 4)))
        return [dict(scene=scene, preset=p, palette=palettes[p], rows=16, parallel=1, compute=1,
                     transport="stream", cycle=cycle)
                for cycle in range(2) for scene, palettes in families for p in range(3)]
    if name == "nimbus":
        families = (("nimbus-skies", (2, 1, 6)), ("nimbus-climes", (2, 5, 7)), ("nimbus-expeditions", (2, 5, 1)))
        return [dict(scene=scene, preset=p, palette=palettes[p], rows=16, parallel=1, compute=1,
                     transport="stream", cycle=cycle)
                for cycle in range(2) for scene, palettes in families for p in range(3)]
    if name == "radiance":
        families = (("radiance-polar", (7, 3, 2)), ("radiance-nebula", (1, 5, 2)), ("radiance-expeditions", (7, 5, 1)))
        return [dict(scene=scene, preset=p, palette=palettes[p], rows=16, parallel=1, compute=1,
                     transport="stream", cycle=cycle)
                for cycle in range(2) for scene, palettes in families for p in range(3)]
    if name == "prism":
        families = (("prism-gates", (2, 3, 5)), ("prism-life", (7, 4, 3)), ("prism-expeditions", (2, 5, 1)), ("prism-topology", (2, 3, 5)), ("prism-architecture", (1, 7, 3)), ("prism-harmonics", (2, 5, 7)), ("prism-voyages", (5, 3, 1)), ("prism-manifolds", (2, 3, 5)), ("prism-monuments", (1, 6, 4)), ("prism-resonance", (7, 2, 5)), ("prism-gravity", (2, 3, 1)), ("prism-polyhedra", (2, 3, 5)), ("prism-arcades", (1, 6, 4)), ("prism-fields", (7, 2, 5)), ("prism-infinity", (2, 3, 1)), ("prism-curvature", (2, 3, 5)), ("prism-megastructures", (1, 7, 2)), ("prism-weaves", (3, 5, 7)), ("prism-deepflight", (1, 5, 2)), ("prism-vector-assault", (2, 7, 1)), ("prism-tunnel-wars", (5, 7, 3)), ("prism-battlezone-horizons", (7, 1, 3)), ("prism-arcade-flux", (2, 5, 1)), ("prism-space-battle", (2, 1, 5)), ("prism-vector-racing", (7, 3, 2)), ("prism-vector-mazes", (7, 1, 5)), ("prism-planetary", (2, 3, 1)))
        return [dict(scene=scene, preset=p, palette=palettes[p], rows=16, parallel=1, compute=1,
                     transport="stream", cycle=cycle)
                for cycle in range(2) for scene, palettes in families for p in range(3)]
    if name == "vault":
        families = (("vault-depths", (2, 1, 7)), ("vault-relics", (4, 2, 3)), ("vault-expeditions", (1, 2, 5)), ("vault-bastions", (2, 7, 3)), ("vault-machina", (1, 4, 3)), ("vault-living", (7, 2, 5)), ("vault-deepways", (1, 2, 5)), ("vault-skylines", (2, 7, 3)), ("vault-geology", (5, 2, 7)), ("vault-infrastructure", (1, 4, 3)), ("vault-xeno", (7, 2, 5)), ("vault-kinetic-machina", (1, 4, 3)), ("vault-transforming", (2, 7, 5)), ("vault-biomechanics", (7, 3, 5)), ("vault-dynamic-expeditions", (1, 4, 2)), ("vault-velocity-machina", (1, 4, 3)), ("vault-adaptive-structures", (2, 7, 5)), ("vault-rapid-biosystems", (7, 3, 5)), ("vault-fast-descents", (1, 4, 2)))
        return [dict(scene=scene, preset=p, palette=palettes[p], rows=16, parallel=1, compute=1,
                     transport="stream", cycle=cycle)
                for cycle in range(2) for scene, palettes in families for p in range(3)]
    if name == "voxelrows":
        # Sweep all DMA strip heights at native fullscreen cost. The device
        # reserves two max-height buffers, so this isolates submission cadence
        # without changing the established SRAM allocation shape.
        palettes = (2, 1, 0)
        return [dict(scene="voxelworld", preset=preset, palette=palettes[preset], rows=rows,
                     parallel=0, compute=compute)
                for preset in range(3) for rows in (4, 8, 16) for compute in (0, 1)]
    if name == "voxelparallel":
        # Compare RGB565 span rendering on the row worker with serial spans,
        # after dual-core voxel projection. Use the best strip size from the
        # measured row sweep; every pair keeps seed and palette fixed.
        palettes = (2, 1, 0)
        return [dict(scene="voxelworld", preset=preset, palette=palettes[preset], rows=16,
                     parallel=parallel, compute=1)
                for preset in range(3) for parallel in (0, 1)]
    if name == "voxeltransport":
        # Window and stream adapters send the same fullscreen pixels; compare
        # their controller-command overhead on the best measured compute path.
        palettes = (2, 1, 0)
        return [dict(scene="voxelworld", preset=preset, palette=palettes[preset], rows=16,
                     parallel=1, compute=1, transport=transport)
                for preset in range(3) for transport in ("window", "stream")]
    if name == "portfolio": return [dict(scene=s, preset=p, rows=8, parallel=0) for s in SCENES for p in range(3)]
    if name == "endurance":
        # Revisit every allocation/lifecycle cohort after a complete portfolio
        # cycle. Identical state/frame oracles apply across visits too.
        return [dict(scene=s,preset=p,rows=8,parallel=0,cycle=cycle)
                for cycle in range(3) for s in SCENES for p in range(3)]
    if name == "display":
        return [dict(scene=s, preset=0, rows=r, parallel=p) for s in ("plasma", "gate", "flowfield", "morphogen")
                for r, p in ((1, 0), (4, 0), (8, 0), (16, 0), (4, 1), (8, 1), (16, 1))]
    if name == "transport":
        return [dict(scene=s, preset=0, rows=r, parallel=p, transport=t) for s in ("plasma", "gate", "morphogen")
                for r in (4, 8, 16) for p in (0, 1) for t in ("window", "stream")]
    if name == "damage":
        return [dict(scene=s, preset=p, rows=8, parallel=0, damage=d) for s in ("kaleido", "organism", "attractor")
                for p in range(3) for d in (0, 1)]
    if name == "compute":
        return [dict(scene=s, preset=p, rows=8, parallel=r, compute=c)
                for s in ("morphogen", "reticulum", "fluid") for p in range(3) for r in (0, 1) for c in (0, 1)]
    if name == "models":
        return [dict(scene=scene,preset=p,rows=8,parallel=r,compute=c,model=m)
                for scene,models in (("morphogen",("q15","float")),("fluid",("maccormack","first-order")))
                for p in range(3) for m in models for r in (0,1)
                for c in ((0,) if m=="float" else (0,1))]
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
    link = None; matched = {}
    try:
        link = Link(args.port, folder / "serial.raw")
        link.send("status"); identity = link.status_bundle()
        require_status(identity, args.expected_mac, source); receipt["identity"] = identity
        for setting in ("cap 0", "hud 0", "pause 0", "palette 0", "params 0.5 0.5", "damage 0", "compute 0", "transport window"):
            require_status(link.configure(setting), args.expected_mac, source)
        for index, case in enumerate(plan(args.plan)):
            settings=["damage 0", f'transport {case.get("transport", "window")}', f'scene {case["scene"]}', f'preset {case["preset"]}']
            if case["scene"] in ("morphogen","fluid"):
                settings.append(f'model {case.get("model",default_model(case["scene"]))}')
            settings.extend([f'palette {case.get("palette", 0)}', f'pipeline {case["rows"]}', f'parallel {case["parallel"]}',
                             f'compute {case.get("compute", 0)}', f'damage {case.get("damage", 0)}'])
            for setting in settings:
                status = link.configure(setting); require_status(status, args.expected_mac, source)
            if status["scene"] != case["scene"] or status["preset"] != case["preset"] or status["strip_rows"] != case["rows"] or int(status["parallel"]) != case["parallel"] or int(status["compute"]) != case.get("compute", 0):
                raise ValueError("Device did not apply requested workload")
            if case.get("compute") and status["resources"].get("compute_supported") is not True:
                raise ValueError("Requested scene has no parallel simulation implementation")
            if status.get("model")!=case.get("model",default_model(case["scene"])):
                raise ValueError("Device did not apply requested numerical model")
            link.send(f"bench {args.samples}"); begin = link.until("bench_begin")
            validate_begin(begin, case, status)
            samples = []; deadline = time.monotonic() + args.timeout
            while True:
                record = link.record(max(0.1, deadline-time.monotonic()))
                if record.get("type") == "sample": samples.append(record)
                elif record.get("type") == "bench_end": end = record; break
                if time.monotonic() >= deadline: raise TimeoutError("Benchmark did not complete")
            validate_window(begin, samples, end, args.samples)
            after = link.status_bundle(); require_status(after, args.expected_mac, source)
            if status.get("telemetry_drops") != end.get("telemetry_drops") or end.get("telemetry_drops") != after.get("telemetry_drops"):
                raise ValueError("Telemetry loss occurred during the window")
            name = f'{index:03d}-{case["scene"]}-p{case["preset"]}-m{status["model"]}-r{case["rows"]}-c{case["parallel"]}-s{case.get("compute", 0)}-{case.get("transport", "window")}-d{case.get("damage", 0)}.json'
            window = {"status": "PASS", "case": case, "before": status, "begin": begin, "samples": samples, "end": end, "after": after}
            mismatch=None
            try:window["matched_oracle"]=matched_oracle(begin,end,matched)
            except ValueError as error:
                window.update(status="FAIL",matched_oracle="FAIL",error=str(error));mismatch=error
            path = folder / name; path.write_text(json.dumps(window, indent=2) + "\n")
            receipt["windows"].append({"file": name, "sha256": hashlib.sha256(path.read_bytes()).hexdigest(), "samples": len(samples)})
            (folder / "capture.json").write_text(json.dumps(receipt, indent=2) + "\n")
            if mismatch:raise mismatch
            print(f'PASS {index+1}/{len(plan(args.plan))}: {case["scene"]}, rows {case["rows"]}, render parallel {case["parallel"]}, compute {case.get("compute", 0)}')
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
        if check["limit"] != KERNEL_LIMITS[check["name"]]: raise ValueError("Kernel numerical tolerance differs from the fixed contract")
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
        if any(type(result.get(k)) is not int or result[k]!=v for k,v in expected.items()): raise ValueError("Kernel summary disagrees with raw observations")
        if not re.fullmatch(r"[0-9a-f]{16}",str(result.get("output_hash",""))): raise ValueError("Invalid kernel output hash")
        if type(result.get("work_units")) is not int: raise ValueError("Invalid kernel work units")
        if tuple(result.get(key) for key in ("work_units", "workload", "equivalence")) != KERNEL_WORKLOADS[result["id"]]:
            raise ValueError("Kernel workload or representation differs from the fixed contract")
    hashes={result["id"]:result["output_hash"] for result in results}
    for group in KERNEL_EXACT_HASH_GROUPS:
        if len({hashes[name] for name in group}) != 1:
            raise ValueError("Equivalent-layout kernel output hashes disagree: " + ", ".join(group))

def capture_kernels(args) -> None:
    source=expected_source(args)
    if not source: raise ValueError("Use an evaluator package or supply --expected-source COMMIT")
    folder=args.out.resolve();folder.mkdir(parents=True,exist_ok=False)
    receipt={"schema":1,"evidence":"physical-kernel-capture","status":"RUNNING","started":utc(),
             "source_expected":source,"board_mac_expected":normalize_mac(args.expected_mac),"checks":[],"results":[],"samples":[]}
    link=None
    try:
        link=Link(args.port,folder/"serial.raw");link.send("status");receipt["identity"]=link.status_bundle()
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
        validation_error=None;restoration_error=None
        try:
            validate_kernels(receipt,args.repetitions)
            receipt["cohort_validation"]={"pass":True}
        except Exception as error:
            validation_error=error;receipt["cohort_validation"]={"pass":False,"error":repr(error)}
        # A failed numerical/timing cohort still has a meaningful restoration
        # outcome. Observe it before closing the link, without converting the
        # original cohort failure into success.
        try:
            receipt["restore"]=link.until("kernels_restore",min(args.timeout,30))
            if receipt["restore"].get("pass") is not True:raise ValueError("Scene restoration failed after kernel campaign")
            receipt["after"]=link.status_bundle();require_status(receipt["after"],args.expected_mac,source)
            if receipt["after"].get("telemetry_drops")!=receipt["end"]["telemetry_drops"]:raise ValueError("Lost kernel completion receipt")
        except Exception as error:
            restoration_error=error;receipt["restoration_error"]=repr(error)
        if validation_error:raise validation_error
        if restoration_error:raise restoration_error
        receipt["status"]="PASS"
        print(f"PASS: {len(receipt['checks'])} numerical gates, {len(receipt['results'])} workloads, {len(receipt['samples'])} raw target samples")
    except Exception as error:
        receipt["status"]="FAIL";receipt["error"]=repr(error);raise
    finally:
        receipt["finished"]=utc();(folder/"kernels.json").write_text(json.dumps(receipt,indent=2)+"\n")
        if link:link.close()

def esptool(port: str, *args: str, before: str = "default_reset") -> str:
    # Match the pinned PlatformIO tool used to build this firmware, rather than
    # silently picking a different esptool from the host Python installation.
    pinned = Path.home()/".platformio/packages/tool-esptoolpy/esptool.py"
    if not pinned.is_file():raise RuntimeError("Pinned PlatformIO esptool.py is missing")
    command = [sys.executable, str(pinned), "--chip", "esp32", "--port", port,
               "--before", before, "--after", "no_reset", *args]
    result = subprocess.run(command, capture_output=True, text=True)
    if result.returncode: raise RuntimeError(result.stdout + result.stderr)
    return result.stdout

def identify_mac(port: str, before: str = "default_reset") -> tuple[str, str]:
    output = esptool(port, "read_mac", before=before)
    matches = re.findall(r"MAC:\s*((?:[0-9a-fA-F]{2}:){5}[0-9a-fA-F]{2})", output)
    if not matches: raise ValueError("esptool did not identify a classic ESP32 MAC")
    return normalize_mac(matches[-1]), output

def checked_installation(package: Path, full: bool, allow_hold_dirty: bool = False) -> tuple[dict, list[tuple[int, Path]]]:
    manifest=json.loads((package/"manifest.json").read_text())
    package_type=manifest.get("package_type")
    dirty=manifest.get("source_dirty")
    legacy_package=package_type is None and dirty is False
    if not full and package_type=="full-system-hold":
        raise ValueError("flash-app rejects full-system HOLD migration packages")
    if full and package_type=="resident-serial-ota-app-only":
        raise ValueError("flash-full rejects resident OTA app-only packages")
    if full and package_type not in (None,"full-system-hold"):
        raise ValueError("flash-full accepts legacy full packages or explicitly typed full-system HOLD packages")
    schema=manifest.get("schema")
    if not legacy_package and (type(schema) is not int or schema!=1):
        raise ValueError("Unsupported installation manifest schema")
    if legacy_package and schema is not None and (type(schema) is not int or schema!=1):
        raise ValueError("Unsupported legacy installation manifest schema")
    hold_migration=full and package_type=="full-system-hold"
    source=manifest.get("source_commit","")
    if type(dirty) is not bool or not re.fullmatch(r"[0-9a-f]{40}",source):
        raise ValueError("A valid source identity is required")
    tree=manifest.get("source_tree_sha256","")
    if dirty:
        if not (hold_migration and allow_hold_dirty):
            raise ValueError("Dirty source is accepted only for the explicit HOLD full migration")
        if manifest.get("status")!="HOLD_BUILD_EVIDENCE_ONLY" or not re.fullmatch(r"[0-9a-f]{64}",tree):
            raise ValueError("Dirty migration package must carry a HOLD status and source-tree fingerprint")
        if manifest.get("qualification_fault") is not False:
            raise ValueError("A rollback-reject qualification image cannot be installed as the migration app")
        build=manifest.get("build",{})
        if build.get("rollback_enabled_in_package_sdkconfig") is not True or build.get("physical_qualification") is not False:
            raise ValueError("HOLD migration package lacks the expected rollback build evidence/status")
        current_commit=subprocess.check_output(["git","-C",str(ROOT),"rev-parse","HEAD"],text=True).strip().lower()
        if current_commit!=source or source_tree_sha256(ROOT)!=tree or not source_tree_dirty(ROOT):
            raise ValueError("HOLD package source commit/tree does not match this checkout")
        if not re.fullmatch(r"(?:[0-9a-f]{2}:){5}[0-9a-f]{2}",manifest.get("target_mac","")):
            raise ValueError("HOLD migration package must pin the mission MAC")
    elif hold_migration:
        if manifest.get("status")!="HOLD_BUILD_EVIDENCE_ONLY":
            raise ValueError("Full-system HOLD package is not an ordinary migration image")
        if manifest.get("qualification_fault") is not False:
            raise ValueError("A rollback-reject qualification image cannot be installed as the migration app")
        if not re.fullmatch(r"(?:[0-9a-f]{2}:){5}[0-9a-f]{2}",manifest.get("target_mac","")):
            raise ValueError("Full-system HOLD migration package must pin the mission MAC")
    elif manifest.get("status")=="HOLD_BUILD_EVIDENCE_ONLY":
        raise ValueError("HOLD build evidence cannot be installed as a clean package")
    hardware=manifest.get("hardware",{})
    if hardware.get("board")!="ESP32-2432S028R" or hardware.get("flash_bytes")!=4194304 or hardware.get("requires_psram") is not False:
        raise ValueError("Package is not the selected classic-CYD profile")
    layout=[(0x1000,"bootloader.bin"),(0x8000,"partitions.bin"),(0xe000,"boot_app0.bin"),(0x10000,"firmware.bin")]
    expected=[{"offset":offset,"file":"firmware/"+name} for offset,name in layout]
    if manifest.get("installation_images")!=expected:raise ValueError("Unexpected installation layout")
    images=[]
    limits={0x1000:0x8000,0x8000:0x9000,0xe000:0x10000,
            0x10000:0x190000 if hold_migration else 0x310000}
    files=manifest.get("files")
    if not isinstance(files,dict):raise ValueError("Manifest files must be an object")
    if hold_migration and set(files)!={"firmware/bootloader.bin","firmware/partitions.bin","firmware/boot_app0.bin",
                                       "firmware/firmware.bin","partitions-dual-ota.csv"}:
        raise ValueError("Full migration manifest contains missing or unexpected files")
    for offset,name in layout:
        path=package/"firmware"/name;record=files.get("firmware/"+name)
        if (not isinstance(record,dict) or type(record.get("bytes")) is not int or record["bytes"]<1
                or not re.fullmatch(r"[0-9a-f]{64}",record.get("sha256",""))):
            raise ValueError(f"Malformed file record: {name}")
        data=path.read_bytes()
        if len(data)!=record["bytes"] or hashlib.sha256(data).hexdigest()!=record["sha256"]:
            raise ValueError(f"Image checksum/size mismatch: {name}")
        if not data or offset+len(data)>limits[offset]:raise ValueError(f"Image exceeds its admitted region: {name}")
        if name=="firmware.bin":
            marker=("VISIONS_BUILD:"+source[:12]+(":dirty:"+tree if dirty else ":clean"+(":"+tree if hold_migration else ""))).encode("ascii")
            if marker not in data:raise ValueError("Application source marker does not match package")
        if full or name=="firmware.bin":images.append((offset,path))
    if hold_migration:
        validate_dual_ota_table(package,manifest)
    return manifest,images

def hold_migration_token(mac: str, app_sha256: str, backup: Path, backup_sha256: str) -> str:
    return "MIGRATE " + mac + " " + app_sha256 + " " + backup_sha256 + " " + json.dumps(str(backup.resolve()),ensure_ascii=False)

def flash_app(args, full: bool=False) -> None:
    # Only explicit owner CLI entry points reach this function. A full install
    # additionally requires the owner's system-image flag. Neither path writes
    # eFuses, changes electrical settings or requests a global flash erase.
    if full and not args.allow_system_images:raise ValueError("Full installation requires --allow-system-images")
    allow_hold_dirty=bool(getattr(args,"allow_hold_dirty",False))
    execute_hold=bool(getattr(args,"execute_hold_migration",False))
    if execute_hold and not allow_hold_dirty:raise ValueError("--execute-hold-migration requires --allow-hold-dirty")
    if allow_hold_dirty and not execute_hold:raise ValueError("--allow-hold-dirty also requires --execute-hold-migration")
    package=args.package.resolve();manifest,images=checked_installation(package,full,allow_hold_dirty=allow_hold_dirty)
    selected_mac=normalize_mac(args.expected_mac)
    if (manifest.get("package_type")=="full-system-hold"
            and normalize_mac(manifest.get("target_mac",""))!=selected_mac):
        raise ValueError("HOLD package is pinned to a different mission MAC")
    folder=args.backup.resolve()
    try:
        folder.relative_to(ROOT.resolve())
    except ValueError:
        pass
    else:
        raise ValueError("Full-flash backups must be stored outside the repository")
    observed,identification=identify_mac(args.port,before=getattr(args,"before","default_reset"))
    if observed!=selected_mac:raise ValueError("Board MAC mismatch; no write performed")
    folder.mkdir(parents=True,exist_ok=False)
    receipt={"schema":1,"operation":"full-install" if full else "application-only","source":manifest["source_commit"],
             "board_mac":selected_mac,"started":utc(),"status":"PREPARING","images":[{"offset":offset,"file":path.name} for offset,path in images]}
    try:
        staged_dir=folder/"install-images"
        staged_dir.mkdir()
        staged_images=[]
        for offset,source_path in images:
            staged_path=staged_dir/source_path.name
            shutil.copyfile(source_path,staged_path)
            record=manifest["files"]["firmware/"+source_path.name]
            staged_bytes=staged_path.read_bytes()
            if len(staged_bytes)!=record["bytes"] or hashlib.sha256(staged_bytes).hexdigest()!=record["sha256"]:
                raise ValueError("Staged image checksum/size mismatch; no write performed")
            staged_images.append((offset,staged_path))
        images=staged_images
        receipt["images"]=[{"offset":offset,"file":path.name,"path":str(path.resolve()),
                             "sha256":manifest["files"]["firmware/"+path.name]["sha256"]}
                            for offset,path in images]
        (folder/"identity.txt").write_text(identification)
        # Enter ROM download mode once. Keep it there across the subsequent
        # esptool subprocesses; repeated auto-reset toggles on some USB-UART
        # boards can release GPIO0 and silently boot the installed app.
        flash=esptool(args.port,"flash_id",before="no_reset");(folder/"flash-id.txt").write_text(flash)
        if "Detected flash size: 4MB" not in flash:raise ValueError("Expected identified 4 MiB flash")
        table=folder/"partition-table.bin"
        esptool(args.port,"read_flash","0x8000","0x1000",str(table),before="no_reset")
        if full and manifest.get("package_type")=="full-system-hold":
            proposed_table=(package/"firmware/partitions.bin").read_bytes()
            validate_current_migration_table(table.read_bytes(),proposed_table)
        elif not full:
            expected_table=(package/"firmware/partitions.bin").read_bytes()
            if table.read_bytes()[:len(expected_table)]!=expected_table:
                raise ValueError("Existing partition table differs. No write performed. Read the separately selected flash-full procedure.")
        backup=folder/"full-flash-private.bin"
        esptool(args.port,"read_flash","0","0x400000",str(backup),before="no_reset")
        if backup.stat().st_size!=4194304:raise ValueError("Incomplete backup; no write performed")
        receipt["backup_sha256"]=hashlib.sha256(backup.read_bytes()).hexdigest()
        receipt["backup_path"]=str(backup.resolve())
        (folder/"backup-sha256.txt").write_text(receipt["backup_sha256"]+"\n")
        observed,_=identify_mac(args.port,before="no_reset")
        if observed!=selected_mac:raise ValueError("Board identity changed; no write performed")
        if full:
            app_sha=manifest["files"]["firmware/firmware.bin"]["sha256"]
            confirmation=hold_migration_token(selected_mac,app_sha,backup,receipt["backup_sha256"])
            receipt["required_confirmation"]=confirmation
            receipt["status"]="AWAITING_TYPED_CONFIRMATION"
            (folder/"installation.json").write_text(json.dumps(receipt,indent=2)+"\n")
            print("Full-system image migration will replace the bootloader, partition table, boot metadata and app.")
            print("The 4 MiB backup is complete; no write has started. Type the following exact line to proceed:")
            print(confirmation)
            typed=input("Confirm migration: ").strip()
            if not hmac.compare_digest(typed,confirmation):raise ValueError("Typed migration confirmation did not match; no write performed")
            try:
                backup.resolve().relative_to(ROOT.resolve())
            except ValueError:
                pass
            else:
                raise ValueError("Backup path changed into the repository after confirmation; no write performed")
            if (not backup.is_file() or backup.resolve()!=Path(receipt["backup_path"])
                    or backup.stat().st_size!=4194304
                    or hashlib.sha256(backup.read_bytes()).hexdigest()!=receipt["backup_sha256"]):
                raise ValueError("Backup changed after confirmation; no write performed")
            observed,_=identify_mac(args.port,before="no_reset")
            if observed!=selected_mac:raise ValueError("Board identity changed after confirmation; no write performed")
        for offset,path in images:
            record=manifest["files"]["firmware/"+path.name]
            data=path.read_bytes()
            if len(data)!=record["bytes"] or hashlib.sha256(data).hexdigest()!=record["sha256"]:
                raise ValueError("Staged image changed after validation; no write performed")
        receipt["status"]="WRITING"
        (folder/"installation.json").write_text(json.dumps(receipt,indent=2)+"\n")
        arguments=[value for offset,path in images for value in (hex(offset),str(path))]
        print(esptool(args.port,"write_flash",*arguments,before="no_reset"))
        print(esptool(args.port,"verify_flash",*arguments,before="no_reset"))
        receipt["status"]="VERIFIED"
        print("Selected images verified. Press RESET to run. eFuses were not written.")
        print("Keep the full-flash backup private; it can contain data from previous firmware.")
    except Exception as error:
        receipt["status"]="FAIL";receipt["error"]=repr(error);raise
    finally:
        receipt["finished"]=utc();(folder/"installation.json").write_text(json.dumps(receipt,indent=2)+"\n")

def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("ports", help="List serial ports; no board access")
    identify = sub.add_parser("identify", help="Read classic ESP32 ROM identity; resets into loader, does not flash")
    identify.add_argument("--port", required=True)
    identify.add_argument("--before",choices=("default_reset","no_reset"),default="default_reset")
    cap = sub.add_parser("capture", help="Capture finite benchmarks from already installed VISI0NS firmware")
    cap.add_argument("--port", required=True); cap.add_argument("--expected-mac", required=True)
    cap.add_argument("--expected-source"); cap.add_argument("--out", type=Path, required=True)
    cap.add_argument("--plan", choices=("quick", "portfolio", "endurance", "display", "transport", "damage", "compute", "models", "voxelworld", "tidelock", "voxelrows", "voxelparallel", "voxeltransport", "voxelreference", "voxelrenaissance", "atlas", "strata", "volume", "kinetic", "aether", "hydrosphere", "nimbus", "radiance", "prism", "vault"), default="quick")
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
    install.add_argument("--before",choices=("default_reset","no_reset"),default="default_reset")
    full_install = sub.add_parser("flash-full",help="Explicit full install including bootloader/partitions after backup; never automatic")
    full_install.add_argument("--port",required=True);full_install.add_argument("--expected-mac",required=True)
    full_install.add_argument("--board",required=True,choices=["ESP32-2432S028R"])
    full_install.add_argument("--package",type=Path,default=ROOT);full_install.add_argument("--backup",type=Path,required=True)
    full_install.add_argument("--allow-system-images",action="store_true",required=True)
    full_install.add_argument("--before",choices=("default_reset","no_reset"),default="default_reset")
    full_install.add_argument("--allow-hold-dirty",action="store_true",help="Admit only the pinned dirty HOLD migration package")
    full_install.add_argument("--execute-hold-migration",action="store_true",help="Enable writes for the separately reviewed HOLD migration")
    args = parser.parse_args()
    if hasattr(args, "timeout") and (not math.isfinite(args.timeout) or args.timeout <= 0):
        parser.error("--timeout must be finite and positive")
    if args.command == "ports":
        from serial.tools import list_ports
        for p in list_ports.comports(): print(f"{p.device}: {p.description} [{p.hwid}]")
    elif args.command == "identify":
        mac, details = identify_mac(args.port,before=args.before); print(details); print("Record this MAC:", mac)
    elif args.command == "capture": capture(args)
    elif args.command == "kernels": capture_kernels(args)
    elif args.command == "flash-app": flash_app(args)
    elif args.command == "flash-full": flash_app(args,full=True)

if __name__ == "__main__":
    try: main()
    except (ValueError, RuntimeError, TimeoutError, OSError) as exc:
        print(f"ERROR: {exc}", file=sys.stderr); sys.exit(1)
