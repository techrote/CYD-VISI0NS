"""Offline-first, new-board WANDERER route/cadence smoke capture.

`plan` never imports pyserial or opens COM. Hardware capture is opt-in and
limited to read-only status plus volatile scene/input commands. It does not
flash, reset, select ROM mode, or run fixed-frame benchmarks.
"""
from __future__ import annotations

import argparse
from collections import Counter
from datetime import datetime, timezone
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import time
import zipfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[4]
MISSION = HERE.parent
SOURCE = Path(r"C:\cyd-diviner\reviews\cyd-wanderer-intake-20261208-001\exp-amber-rift-ota")
PACKAGE = MISSION / "new-board-rift-candidate-002/ota-app-only"
PACKAGE_RECEIPT = MISSION / "new-board-rift-candidate-002/receipt.json"
INSTALL_RECEIPT = MISSION / "install-candidate-002/receipt.json"
FIXTURE = HERE / "live-status-fixture.json"
GENERIC_LINK = ROOT / "experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/capture_scene_matrix.py"
GENERIC_LINK_SHA256 = "638a74c81ffbd32c6a725df80a2334e038b8b813f0f53af33b0775fa47d7d666"

MAC = "b4:a6:4a:7a:fd:a8"
COMMIT = "8a5cab55e814993361ba0aa3724746eacaa110a4"
TREE = "3b75333361c2826498520ef2a18dd76845cc1bfa3039df050f2c4a949ace259e"
APP_SHA256 = "b3d1c6150de5d8d716b009e31b24fcef4c80c5b12e6b45f55769395fc16fe4f2"
APP_BYTES = 710928
SLOT_BYTES = 0x180000
APP0 = 0x10000
APP1 = 0x190000
VALID = 2
OWNER_ACK = "SOLE_COM28_OWNER_B4A64A7AFDA8_NO_TX_DURING_QUIET_WINDOWS"

STATUS_ORDER = ("status", "wander_perf", "wander_pose", "touch_status", "resource_status", "ota_status")
STATUS_TYPES = set(STATUS_ORDER)
ASYNC_TYPES = {"wander_transfer"}
BUILD_ID = f"VISIONS_BUILD:{COMMIT[:12]}:dirty:{TREE}"
HARDWARE = {
    "board": "ESP32-2432S028R-ILI9341", "chip": "ESP32-D0WD-V3", "cores": 2,
    "cpu_mhz": 240, "flash_hz": 40000000, "flash_bytes": 4194304,
    "psram_bytes": 0, "lcd_hz": 40000000, "width": 320, "height": 240,
    "rotation": 5,
}
SCENES = (
    {"fx": 55, "scene": "voxelworld", "preset": 1, "palette": 1, "seed": 0x574F524C, "quiet_s": 4.0},
    {"fx": 64, "scene": "canopy", "preset": 1, "palette": 0, "seed": 0x51A7C0DE, "quiet_s": 4.0},
    {"fx": 89, "scene": "stormglass-v2b", "preset": 2, "palette": 0, "seed": 0x53515632, "quiet_s": 4.0},
)
TX_RE = re.compile(rb"@([1-9][0-9]*) ([ -~]+)\n\Z")


def demand(condition: bool, message: str) -> None:
    if not condition:
        raise ValueError(message)


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def sha256_file(path: Path) -> str:
    return sha256_bytes(path.read_bytes())


def reject_duplicate_pairs(pairs: list[tuple[str, object]]) -> dict:
    result = {}
    for key, value in pairs:
        demand(key not in result, "duplicate JSON key: " + key)
        result[key] = value
    return result


def load_json(path: Path) -> dict:
    value = json.loads(path.read_text(encoding="utf-8"), object_pairs_hook=reject_duplicate_pairs)
    demand(type(value) is dict, f"JSON root must be an object: {path}")
    return value


def exact(obj: dict, key: str, expected, label: str) -> None:
    demand(type(obj.get(key)) is type(expected) and obj[key] == expected,
           f"{label} mismatch for {key}: {obj.get(key)!r}")


def integer(obj: dict, key: str, *, minimum: int = 0, label: str = "field") -> int:
    value = obj.get(key)
    demand(type(value) is int and value >= minimum, f"{label} must be an integer >= {minimum}: {key}")
    return value


def firmware_fingerprint() -> tuple[str, bool, str]:
    helper = SOURCE / "tools/source_tree_fingerprint.py"
    spec = importlib.util.spec_from_file_location("wanderer_smoke_source_fingerprint", helper)
    demand(spec is not None and spec.loader is not None, "source fingerprint helper unavailable")
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    exec(compile(helper.read_bytes(), str(helper), "exec"), module.__dict__)
    head = subprocess.check_output(["git", "-C", str(SOURCE), "rev-parse", "HEAD"], text=True).strip()
    return head, module.source_tree_dirty(SOURCE), module.source_tree_sha256(SOURCE)


def validate_package() -> dict:
    demand(PACKAGE.resolve() == (MISSION / "new-board-rift-candidate-002/ota-app-only").resolve(),
           "only candidate-002 package is admitted")
    manifest = load_json(PACKAGE / "manifest.json")
    frozen = load_json(PACKAGE_RECEIPT)
    demand(manifest.get("package_type") == "resident-serial-ota-app-only", "resident app-only package required")
    demand(manifest.get("target_mac") == MAC and manifest.get("qualification_fault") is False,
           "candidate package target/fault mode differs")
    demand((manifest.get("source_commit"), manifest.get("source_tree_sha256"), manifest.get("source_dirty")) ==
           (COMMIT, TREE, True), "candidate source/tree/dirty marker differs")
    demand(manifest.get("installation_images") == [{"offset": 65536, "file": "firmware/firmware.bin"}],
           "candidate has a support-image or unexpected write region")
    image = PACKAGE / "firmware/firmware.bin"
    info = manifest.get("files", {}).get("firmware/firmware.bin", {})
    demand(image.stat().st_size == APP_BYTES and sha256_file(image) == APP_SHA256 and
           info.get("bytes") == APP_BYTES and info.get("sha256") == APP_SHA256,
           "candidate app bytes/SHA differ")
    demand(frozen.get("outcome") == "OFFLINE_PACKAGE_ADMITTED_NOT_INSTALLED" and
           frozen.get("target_mac") == MAC and frozen.get("image_sha256") == APP_SHA256 and
           frozen.get("source_commit") == COMMIT and frozen.get("source_tree_sha256") == TREE,
           "candidate-002 package admission receipt differs")
    demand(frozen.get("package_manifest_sha256") == sha256_file(PACKAGE / "manifest.json"),
           "candidate manifest changed after admission")
    archive = MISSION / "new-board-rift-candidate-002/source-inputs.zip"
    demand(frozen.get("source_archive_sha256") == sha256_file(archive), "candidate source archive SHA differs")
    source_rows = frozen.get("source_inputs", [])
    demand(type(source_rows) is list and all(type(row) is dict for row in source_rows),
           "candidate source input inventory is malformed")
    expected_entries = {row["file"]: row for row in source_rows}
    demand(len(expected_entries) == len(source_rows), "candidate source inventory has duplicate names")
    with zipfile.ZipFile(archive) as zipped:
        names = zipped.namelist()
        demand(len(names) == len(set(names)) and set(names) == set(expected_entries),
               "candidate source archive entry set differs from the frozen receipt")
        for name in names:
            data = zipped.read(name)
            source_bytes = (SOURCE / name).read_bytes()
            frozen_entry = expected_entries[name]
            demand(len(data) == frozen_entry.get("bytes") and sha256_bytes(data) == frozen_entry.get("sha256") and
                   data == source_bytes, "candidate source archive differs from current pinned source: " + name)
    head, dirty, tree = firmware_fingerprint()
    demand((head, dirty, tree) == (COMMIT, True, TREE), "isolated firmware source checkout changed")
    return {
        "path": str(PACKAGE.resolve()), "manifest_sha256": sha256_file(PACKAGE / "manifest.json"),
        "image_sha256": APP_SHA256, "image_bytes": APP_BYTES,
        "source_commit": COMMIT, "source_tree_sha256": TREE, "source_dirty": True,
        "source_archive_sha256": frozen["source_archive_sha256"], "source_input_count": len(expected_entries),
        "package_receipt_sha256": sha256_file(PACKAGE_RECEIPT),
    }


def validate_identity_snapshot(snapshot: dict, label: str) -> None:
    demand(type(snapshot) is dict, f"{label}: snapshot object required")
    status, ota = snapshot.get("status"), snapshot.get("ota_status")
    demand(type(status) is dict and type(ota) is dict, f"{label}: status and ota_status required")
    exact(status, "mac", MAC, label)
    exact(status, "source", COMMIT[:12], label)
    exact(status, "source_dirty", True, label)
    exact(status, "build_identity", BUILD_ID, label)
    exact(status, "ready", True, label)
    exact(status, "failure", "", label)
    for key, value in HARDWARE.items():
        exact(status, key, value, label)
    exact(ota, "source_commit", COMMIT, label)
    exact(ota, "source_tree_sha256", TREE, label)
    exact(ota, "running_offset", APP1, label)
    exact(ota, "selected_offset", APP1, label)
    exact(ota, "inactive_offset", APP0, label)
    exact(ota, "slot_bytes", SLOT_BYTES, label)
    exact(ota, "image_state", VALID, label)
    exact(ota, "state_result", 0, label)
    exact(ota, "qualification_reject", False, label)


def validate_install_receipt(package: dict) -> dict:
    receipt = load_json(INSTALL_RECEIPT)
    demand(receipt.get("outcome") == "PASS" and receipt.get("expected_mac") == MAC and
           receipt.get("port") == "COM28" and receipt.get("dtr") is False and receipt.get("rts") is False,
           "successful new-board candidate-002 retained install receipt required")
    good = receipt.get("baseline_good_package", {})
    demand((good.get("path"), good.get("source_commit"), good.get("source_tree_sha256"), good.get("image_sha256"),
            good.get("image_bytes")) == (str(PACKAGE.resolve()), COMMIT, TREE, APP_SHA256, APP_BYTES),
           "physical install receipt is not bound to this app/tree")
    cases = receipt.get("cases", [])
    demand(any(c.get("self_test_event", {}).get("pass") is True for c in cases),
           "retained first-frame self-test PASS is absent")
    validate_identity_snapshot(receipt.get("last_valid_snapshot"), "install receipt")
    demand(package["image_sha256"] == APP_SHA256, "package changed after receipt admission")
    return {"path": str(INSTALL_RECEIPT.resolve()), "sha256": sha256_file(INSTALL_RECEIPT),
            "outcome": "PASS", "self_test_pass": True, "app_sha256": APP_SHA256,
            "source_tree_sha256": TREE, "running_offset": APP1, "image_state": VALID}


def validate_bundle(bundle: dict, *, request_id: int | None = None,
                    expected: dict | None = None, timed: bool = False,
                    strict_runtime_profile: bool = True) -> None:
    demand(type(bundle) is dict and set(bundle) == STATUS_TYPES, "complete six-event WANDERER status burst required")
    rows = [bundle[name] for name in STATUS_ORDER]
    demand([row.get("type") for row in rows] == list(STATUS_ORDER), "status event order differs from firmware")
    status, perf, pose, touch, resource, ota = rows
    rid = status.get("request_id") if request_id is None else request_id
    demand(type(rid) is int and rid >= 0, "status request id must be an integer")
    for row in (status, perf, touch, resource, ota):
        exact(row, "request_id", rid, "status-burst correlation")
    demand("request_id" not in pose, "wander_pose schema changed; explicit review required")
    for name, row in zip(STATUS_ORDER, rows):
        exact(row, "type", name, "event schema")

    exact(status, "mac", MAC, "live MAC")
    exact(status, "source", COMMIT[:12], "live source commit")
    exact(status, "source_dirty", True, "live dirty marker")
    exact(status, "build_identity", BUILD_ID, "live source tree marker")
    exact(status, "ready", True, "application readiness")
    exact(status, "failure", "", "application failure")
    for key, value in HARDWARE.items():
        exact(status, key, value, "hardware profile")
    exact(ota, "source_commit", COMMIT, "OTA source commit")
    exact(ota, "source_tree_sha256", TREE, "OTA source tree")
    exact(ota, "running_offset", APP1, "running App1")
    exact(ota, "selected_offset", APP1, "selected App1")
    exact(ota, "inactive_offset", APP0, "inactive App0")
    exact(ota, "slot_bytes", SLOT_BYTES, "OTA slot capacity")
    exact(ota, "image_state", VALID, "running image state")
    exact(ota, "state_result", 0, "running image-state read")
    exact(ota, "qualification_reject", False, "qualification fault flag")
    exact(status, "model", "default", "scene numerical model")
    exact(status, "hud", False, "HUD state")
    exact(status, "paused", False, "pause state")
    if strict_runtime_profile:
        exact(status, "damage", False, "damage mode")
        exact(status, "cap_fps", 0, "frame cap")
        exact(status, "parallel", True, "parallel worker profile")
        exact(status, "compute", True, "compute profile")
        exact(status, "strip_rows", 16, "strip row profile")
        exact(status, "transport", "stream", "transport profile")
    exact(status, "touch_ready", True, "touch controller readiness")
    scene = status.get("scene")
    demand(type(scene) is str and bool(scene), "scene ID missing")
    exact(resource, "scene", scene, "resource scene correlation")
    exact(resource, "uart_driver_tx_bytes", 0, "UART TX-buffer status")
    strip = resource.get("strip_heap_bytes")
    demand(type(strip) is list and len(strip) == 2 and all(type(x) is int and x >= 0 for x in strip),
           "strip_heap_bytes must be the actual two-strip list")
    exact(touch, "scope", "software-interactive-lifetime; physical-contact-latency-NOT-RUN", "touch metric scope")
    for field in ("heap_free", "heap_min", "largest_block", "loop_stack_hwm_bytes", "worker_stack_hwm_bytes",
                  "input_drops", "telemetry_drops", "step", "arena_capacity", "arena_used"):
        integer(status, field, label="status metric")
    for field in ("interval_count", "interval_sum_us", "max_interval_us", "generation", "revision"):
        integer(perf, field, label="wander_perf metric")
    demand(perf["revision"] > 0 and perf["generation"] > 0, "wanderer revision/generation must be positive")
    exact(pose, "travel", True, "travel mode")
    demand(type(pose.get("fx")) is int and pose["fx"] in {55, 64, 89}, "unsupported WANDERER FX id")
    for field in ("x_q8", "y_q8", "heading", "steps", "projections"):
        integer(pose, field, label="wander_pose metric")
    demand(pose["heading"] <= 65535, "heading outside 16-bit turn range")
    demand(type(pose.get("reverse")) is bool, "reverse must be boolean")
    if timed:
        demand(perf["interval_count"] > 0 and perf["interval_sum_us"] > 0 and perf["max_interval_us"] > 0,
               "quiet window returned no positive frame-completion intervals")
    for key, value in (expected or {}).items():
        exact(status, key, value, "expected scene/configuration")
    if expected and "fx" in expected:
        exact(pose, "fx", expected["fx"], "expected FX pose")


def validate_async_records(records: list[dict]) -> list[dict]:
    transfers = []
    for row in records:
        kind = row.get("type")
        demand(kind in STATUS_TYPES or kind in ASYNC_TYPES,
               f"unexpected UART event; stop without retry: {kind!r}")
        if kind in ASYNC_TYPES:
            exact(row, "type", "wander_transfer", "asynchronous route transfer")
            for field in ("from_preset", "to_preset", "generation", "transition_us"):
                integer(row, field, label="route transfer metric")
            transfers.append(row)
    return transfers


def signed_heading_delta(before: int, after: int) -> int:
    return ((after - before + 32768) & 0xFFFF) - 32768


def audit_tx_windows(raw_path: Path, quiet_windows: list[dict], expected_transactions: list[dict]) -> dict:
    rows = [json.loads(line, object_pairs_hook=reject_duplicate_pairs)
            for line in raw_path.read_text(encoding="ascii").splitlines()]
    times = []
    tx = []
    for row in rows:
        stamp = row.get("t_ns")
        demand(type(stamp) is int, "raw UART timestamp malformed")
        demand(not times or stamp >= times[-1], "raw UART timestamps moved backwards")
        times.append(stamp)
        if row.get("direction", row.get("event")) != "tx":
            continue
        wire = bytes.fromhex(row.get("hex", ""))
        match = TX_RE.fullmatch(wire)
        if match is not None:
            record = {"request_id": int(match.group(1)), "command": match.group(2).decode("ascii"), "t_ns": stamp}
        else:
            try:
                command = wire.decode("ascii").rstrip("\n")
            except UnicodeDecodeError as error:
                raise ValueError("raw custom TX is not ASCII") from error
            demand(wire.endswith(b"\n") and command in RAW_COMMANDS,
                   "host TX was neither a correlated command nor an allowed raw custom command")
            record = {"request_id": None, "command": command, "t_ns": stamp}
        tx.append(record)
    demand([(x["request_id"], x["command"]) for x in tx] ==
           [(x["request_id"], x["command"]) for x in expected_transactions],
           "raw UART TX sequence differs from the saved command plan")
    for item in tx:
        for window in quiet_windows:
            demand(not (window["start_ns"] <= item["t_ns"] < window["end_ns"]),
                   "raw UART proves host TX during a quiet window")
    return {"host_tx_count": len(tx), "tx_during_quiet_windows": 0,
            "quiet_windows": len(quiet_windows), "tx_commands": tx}


def input_paths() -> tuple[Path, ...]:
    source_paths = (
        SOURCE / "tools/source_tree_fingerprint.py",
        SOURCE / "src/platform/esp32/main.cpp",
        SOURCE / "src/platform/esp32/serial_ota.cpp",
        SOURCE / "src/population/worlds.cpp",
        SOURCE / "src/population/canopy_voxel.cpp",
        SOURCE / "src/population/stormglass_v2b.cpp",
        SOURCE / "include/visions/course.h",
    )
    return tuple(sorted({Path(__file__).resolve(), GENERIC_LINK.resolve(), PACKAGE / "manifest.json",
                         PACKAGE / "firmware/firmware.bin", PACKAGE_RECEIPT.resolve(),
                         MISSION / "new-board-rift-candidate-002/source-inputs.zip",
                         INSTALL_RECEIPT.resolve(), FIXTURE.resolve(), *[p.resolve() for p in source_paths]},
                        key=lambda p: str(p).lower()))


def snapshot_inputs(paths: tuple[Path, ...]) -> dict:
    result = {}
    for path in paths:
        demand(path.is_file(), f"frozen input missing: {path}")
        try:
            name = path.relative_to(ROOT).as_posix()
        except ValueError:
            name = str(path)
        stat = path.stat()
        result[name] = {"sha256": sha256_file(path), "mtime_ns": stat.st_mtime_ns, "bytes": stat.st_size}
    return result


def check_inputs_unchanged(paths: tuple[Path, ...], expected: dict, stage: str) -> None:
    demand(snapshot_inputs(paths) == expected, "host input freeze changed " + stage)
    head, dirty, tree = firmware_fingerprint()
    demand((head, dirty, tree) == (COMMIT, True, TREE), "firmware source fingerprint changed " + stage)


def offline_plan(package: dict, installation: dict) -> dict:
    fixture = load_json(FIXTURE)
    validate_bundle(fixture["bundle"], request_id=0, strict_runtime_profile=False)
    commands = ["status", "hud 0", "cap 0", "pause 0"]
    for scene in SCENES:
        commands.extend((f"fx {scene['fx']}", "status"))
    commands.extend(("fx 55", "status", "steer left", "status", "status", "status",
                     "fx 55", "status", "steer right", "status", "status", "status",
                     "fx 55", "status", "steer reverse", "status", "steer reverse", "status"))
    return {
        "scope": "OFFLINE PLAN; no serial module or COM link created",
        "target": {"port": "COM28", "mac": MAC, "board": HARDWARE["board"], "chip": HARDWARE["chip"]},
        "package": package, "retained_install": installation,
        "source_fingerprint": {"commit": COMMIT, "tree": TREE, "dirty": True},
        "generic_uart_source": {"path": str(GENERIC_LINK), "sha256": GENERIC_LINK_SHA256},
        "host_tools": {
            "adapter_sha256": sha256_file(Path(__file__).resolve()),
            "synthetic_tests_sha256": sha256_file(HERE / "test_smoke_capture.py"),
            "source_fingerprint_sha256": sha256_file(SOURCE / "tools/source_tree_fingerprint.py"),
            "package_source_archive_sha256": package["source_archive_sha256"],
        },
        "actual_status_fixture": {"path": str(FIXTURE), "sha256": sha256_file(FIXTURE),
                                   "from_new_board_candidate_startup_uart": True,
                                   "wander_pose_request_id": "absent; grouped by ordered single-owner status burst"},
        "quiet_cohorts": [{**item, "host_window_seconds": item["quiet_s"],
                            "measurement": "firmware wander_perf interval count/sum/max; software completion cadence only"}
                           for item in SCENES],
        "steer_smoke": {
            "serial_injected_commands": ["steer left", "steer right", "steer reverse", "steer reverse"],
            "left_right_hold_ms": 900, "center_reverse_hold_ms": 100,
            "hold_observation_ms": 350, "post_release_observation_ms": 400,
            "assertions": ["left heading turns negative while held", "right heading turns positive while held",
                           "heading stops changing after timed release", "reverse toggles true then false"],
            "physical_touch": "NOT TESTED by serial injection"},
        "commands": ["@rid status/hud 0/cap 0/pause 0",
                     "raw fx NN; drain its uncorrelated status burst; then fresh @rid status",
                     "raw steer left/right/reverse; wait without TX; then fresh @rid status"],
        "dtr": False, "rts": False,
        "limits": ["single COM owner; panel untouched", "first transaction is read-only status",
                   "one pass only; no retry, auto-reset, flash, BOOT or ROM-loader command",
                   "stop on identity/slot/profile mismatch, unexpected event/scene or transfer",
                   "no fixed bench, no new native endpoint oracle, no LCD/optical claim",
                   "final volatile scene remains selected; no automatic restore"],
    }


def load_guarded_link_class():
    demand(sha256_file(GENERIC_LINK) == GENERIC_LINK_SHA256,
           "reviewed generic UART transport changed; re-review required")
    spec = importlib.util.spec_from_file_location("wanderer_smoke_generic_uart", GENERIC_LINK)
    demand(spec is not None and spec.loader is not None, "generic UART transport cannot be loaded")
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    exec(compile(GENERIC_LINK.read_bytes(), str(GENERIC_LINK), "exec"), module.__dict__)
    base = module.Link

    class GuardedLink(base):
        tx_blocked = False

        def send(self, request_id: int, command: str) -> None:
            demand(not self.tx_blocked, "adapter blocked host TX inside quiet interval")
            demand(command in ALLOWED_COMMANDS,
                   "command is outside the reviewed volatile smoke allowlist")
            wire = f"@{request_id} {command}\n".encode("ascii")
            self.log("tx", wire)
            written = self.port.write(wire)
            demand(written == len(wire), "short UART write; no retry")
            self.port.flush()

        def send_raw(self, command: str) -> None:
            demand(not self.tx_blocked, "adapter blocked custom TX inside no-TX interval")
            demand(command in RAW_COMMANDS, "raw command is outside the reviewed custom-handler allowlist")
            wire = (command + "\n").encode("ascii")
            self.log("tx", wire)
            written = self.port.write(wire)
            demand(written == len(wire), "short raw UART write; no retry")
            self.port.flush()

    return GuardedLink


ALLOWED_COMMANDS = {"status", "hud 0", "cap 0", "pause 0"}
RAW_COMMANDS = {*(f"fx {x['fx']}" for x in SCENES), "steer left", "steer right", "steer reverse"}


def query(link, request_id: int, command: str, expected: dict | None = None,
          strict_runtime_profile: bool = True) -> dict:
    start = len(link.records)
    link.send(request_id, command)

    def complete(records):
        rows = records[start:]
        async_rows = [row for row in rows if row.get("type") in ASYNC_TYPES]
        validate_async_records(async_rows)
        status_rows = [row for row in rows if row.get("type") in STATUS_TYPES]
        other = [row for row in rows if row.get("type") not in STATUS_TYPES | ASYNC_TYPES]
        demand(not other, f"unexpected UART response; stop without retry: {other[:2]!r}")
        demand(len(status_rows) <= len(STATUS_ORDER), "oversized status burst")
        for row in status_rows:
            demand(row.get("type") in STATUS_TYPES, "unknown status event")
        if len(status_rows) == len(STATUS_ORDER):
            demand([row.get("type") for row in status_rows] == list(STATUS_ORDER),
                   "status burst order/duplicates differ")
            bundle = {row["type"]: row for row in status_rows}
            validate_bundle(bundle, request_id=request_id, expected=expected,
                            strict_runtime_profile=strict_runtime_profile)
            return bundle
        return None

    bundle = link.wait(complete, 12.0, f"correlated WANDERER status for {command}")
    demand(not link.buffer, "partial UART response remained after complete status burst")
    transfers = validate_async_records([row for row in link.records[start:] if row.get("type") in ASYNC_TYPES])
    link.async_events.extend(transfers)
    return bundle


def drain_custom_fx_burst(link, command: str) -> dict:
    """Drain, but do not correlate, the status emitted by the pre-parser FX path."""
    start = len(link.records)
    link.send_raw(command)

    def complete(records):
        rows = records[start:]
        status_rows = [row for row in rows if row.get("type") in STATUS_TYPES]
        async_rows = [row for row in rows if row.get("type") in ASYNC_TYPES]
        validate_async_records(async_rows)
        other = [row for row in rows if row.get("type") not in STATUS_TYPES | ASYNC_TYPES]
        demand(not other, f"unexpected raw-FX response: {other[:2]!r}")
        demand(len(status_rows) <= len(STATUS_ORDER), "oversized uncorrelated FX status burst")
        if len(status_rows) == len(STATUS_ORDER):
            demand([row.get("type") for row in status_rows] == list(STATUS_ORDER),
                   "raw-FX status burst order/duplicates differ")
            bundle = {row["type"]: row for row in status_rows}
            # This validates coherent values and live identity, but deliberately
            # does not compare the inherited request_id with the raw FX command.
            validate_bundle(bundle)
            return bundle
        return None

    bundle = link.wait(complete, 12.0, f"uncorrelated status emitted by {command}")
    demand(not link.buffer, "partial raw-FX response remained after its six-event burst")
    link.async_events.extend(validate_async_records(
        [row for row in link.records[start:] if row.get("type") in ASYNC_TYPES]))
    return bundle


def pump_no_tx(link, duration_s: float, result: dict, label: str,
               quiet_windows: list[dict] | None = None) -> dict:
    demand(duration_s > 0, "bounded no-TX interval must be positive")
    link.tx_blocked = True
    start = time.monotonic_ns()
    window = {"label": label, "start_ns": start - link.start_ns}
    error = None
    try:
        deadline = time.monotonic() + duration_s
        cursor = len(link.records)
        while time.monotonic() < deadline:
            link.pump()
            new = link.records[cursor:]
            cursor = len(link.records)
            transfers = validate_async_records(new)
            if transfers:
                result.setdefault("async_transfers", []).extend(transfers)
                window.setdefault("transfer_count", 0)
                window["transfer_count"] += len(transfers)
    except BaseException as caught:
        error = caught
    finally:
        end = time.monotonic_ns()
        link.tx_blocked = False
        window["end_ns"] = end - link.start_ns
        window["elapsed_ns"] = end - start
        (quiet_windows if quiet_windows is not None else result.setdefault("no_tx_intervals", [])).append(window)
    if error is not None:
        raise error
    demand(window["elapsed_ns"] >= int(duration_s * 1_000_000_000 * 0.90), "no-TX interval ended too early")
    return window


def scene_expect(scene: dict) -> dict:
    return {"scene": scene["scene"], "preset": scene["preset"], "palette": scene["palette"],
            "seed": scene["seed"], "hud": False, "paused": False, "cap_fps": 0}


def append_query(result: dict, link, request_id: int, command: str, expected: dict | None = None,
                 strict_runtime_profile: bool = True) -> dict:
    result["transactions"].append({"request_id": request_id, "command": command})
    save_result(result)
    transfer_start = len(link.async_events)
    bundle = query(link, request_id, command, expected, strict_runtime_profile)
    result["async_transfers"].extend(link.async_events[transfer_start:])
    result.setdefault("status_bundles", []).append({"command": command, "request_id": request_id, "bundle": bundle})
    save_result(result)
    return bundle


def append_fx_and_fresh_status(result: dict, link, request_id: int, scene: dict) -> dict:
    command = f"fx {scene['fx']}"
    result["transactions"].append({"request_id": None, "command": command, "wire": "raw-unprefixed"})
    save_result(result)
    transfer_start = len(link.async_events)
    uncorrelated = drain_custom_fx_burst(link, command)
    result["async_transfers"].extend(link.async_events[transfer_start:])
    result.setdefault("custom_status_bursts", []).append({
        "command": command, "correlation": "request_id inherited by pre-parser handler; not trusted",
        "bundle": uncorrelated,
    })
    save_result(result)
    fresh = append_query(result, link, request_id, "status", scene_expect(scene))
    return fresh


def save_result(result: dict) -> None:
    path = Path(result["results_path"])
    temp = path.with_name("." + path.name + ".pending")
    with temp.open("w", encoding="utf-8", newline="\n") as stream:
        json.dump(result, stream, indent=2)
        stream.write("\n")
        stream.flush()
        os.fsync(stream.fileno())
    os.replace(temp, path)


def capture(package: dict, installation: dict, output: Path, owner_confirmation: str) -> dict:
    demand(owner_confirmation == OWNER_ACK, "sole-owner/panel-untouched/no-TX attestation is required")
    output = output.resolve()
    demand(output.is_relative_to(HERE) and not output.exists(),
           "capture output must be a fresh directory beneath smoke-capture-001")
    fresh_package = validate_package()
    fresh_installation = validate_install_receipt(fresh_package)
    demand(fresh_package == package and fresh_installation == installation,
           "package or retained install receipt changed after plan review")
    output.mkdir(parents=True, exist_ok=False)
    result = {
        "schema": 1, "outcome": "RUNNING", "scope": "WANDERER software cadence and serial-injected route smoke",
        "target": {"port": "COM28", "mac": MAC, "source_commit": COMMIT, "source_tree_sha256": TREE,
                   "app_sha256": APP_SHA256, "running_offset": APP1, "image_state": VALID},
        "package": package, "install_receipt": installation, "quiet_cohorts": [], "steer_trials": [],
        "transactions": [], "status_bundles": [], "async_transfers": [], "no_tx_intervals": [],
        "dtr": False, "rts": False,
        "limits": ["firmware completion cadence only; not LCD/optical FPS", "serial-injected App input; not physical touch",
                   "no native whole-app endpoint hash", "no retry/restore/reset/flash"],
        "started_utc": datetime.now(timezone.utc).isoformat(), "results_path": str(output / "results.json"),
    }
    save_result(result)
    frozen_paths = input_paths()
    frozen = snapshot_inputs(frozen_paths)
    source_before = firmware_fingerprint()
    demand(source_before == (COMMIT, True, TREE), "source fingerprint drifted before COM open")
    result["prelaunch_host_freeze"] = frozen
    save_result(result)

    link = None
    next_rid = 94000
    quiet_windows: list[dict] = []
    try:
        Link = load_guarded_link_class()
        check_inputs_unchanged(frozen_paths, frozen, "before COM open")
        link = Link("COM28", output / "uart.jsonl")
        link.async_events = []
        demand(link.port.dtr is False and link.port.rts is False, "DTR/RTS did not remain low")
        result["actual_serial_settings"] = {"port": "COM28", "baud": 115200, "dtr": False, "rts": False}
        save_result(result)

        # First command is read-only and is rejected immediately on any identity/slot mismatch.
        initial = append_query(result, link, next_rid, "status", strict_runtime_profile=False)
        validate_identity_snapshot(initial, "first live status")
        next_rid += 1
        for command in ("hud 0", "cap 0", "pause 0"):
            bundle = append_query(result, link, next_rid, command,
                                  {"hud": False, "paused": False, "cap_fps": 0} if command == "cap 0" else None,
                                  strict_runtime_profile=(command != "hud 0"))
            validate_identity_snapshot(bundle, command)
            next_rid += 1
        configured = append_query(result, link, next_rid, "status", {"hud": False, "paused": False, "cap_fps": 0})
        validate_identity_snapshot(configured, "capture configuration")
        next_rid += 1
        start_losses = {"input_drops": configured["status"]["input_drops"],
                        "telemetry_drops": configured["status"]["telemetry_drops"]}
        result["fixed_runtime_profile"] = {key: configured["status"][key] for key in
                                             ("parallel", "compute", "strip_rows", "transport", "damage", "cap_fps", "hud")}
        demand(result["fixed_runtime_profile"] == {"parallel": True, "compute": True, "strip_rows": 16,
                "transport": "stream", "damage": False, "cap_fps": 0, "hud": False},
               "running worker/display profile differs from reviewed WANDERER profile")

        for scene in SCENES:
            expected = scene_expect(scene)
            selected = append_fx_and_fresh_status(result, link, next_rid, scene)
            validate_identity_snapshot(selected, f"FX {scene['fx']} pre-window")
            exact(selected["wander_pose"], "travel", True, "FX travel state")
            exact(selected["wander_pose"], "fx", scene["fx"], "FX pose identifier")
            next_rid += 1
            before = append_query(result, link, next_rid, "status", expected)
            validate_identity_snapshot(before, f"FX {scene['fx']} quiet-window baseline")
            next_rid += 1
            window = pump_no_tx(link, scene["quiet_s"], result, f"fx-{scene['fx']}-quiet", quiet_windows)
            transfers_before_query = len(link.async_events)
            post = append_query(result, link, next_rid, "status")
            validate_identity_snapshot(post, f"FX {scene['fx']} quiet-window result")
            next_rid += 1
            perf = post["wander_perf"]
            query_transfer_count = len(link.async_events) - transfers_before_query
            has_transfer = window.get("transfer_count", 0) > 0
            transferred = has_transfer or query_transfer_count > 0
            if transferred:
                exact(post["status"], "mac", MAC, "post-transfer MAC")
                demand(type(post["status"].get("scene")) is str and bool(post["status"]["scene"]),
                       "post-transfer scene missing")
                demand(type(post["status"].get("preset")) is int, "post-transfer preset missing")
            else:
                validate_bundle(post, expected=expected, timed=True)
            cohort = {
                "fx": scene["fx"], "scene": scene["scene"], "preset": scene["preset"],
                "palette": scene["palette"], "seed": scene["seed"], "before": before,
                "after": post, "window": window, "route_transfer_seen": transferred,
            }
            if not transferred:
                cohort["summary"] = {
                    "interval_count": perf["interval_count"], "interval_sum_us": perf["interval_sum_us"],
                    "max_interval_us": perf["max_interval_us"],
                    "mean_completion_interval_us": perf["interval_sum_us"] / perf["interval_count"],
                    "mean_completion_rate_hz": perf["interval_count"] * 1_000_000 / perf["interval_sum_us"],
                }
            result["quiet_cohorts"].append(cohort)
            save_result(result)
            if transferred:
                result["outcome"] = "STOPPED_ROUTE_TRANSFER_NO_SCENE_RATE_ATTRIBUTION"
                break
            demand(post["status"]["input_drops"] == start_losses["input_drops"] and
                   post["status"]["telemetry_drops"] == start_losses["telemetry_drops"],
                   "input/telemetry loss counters changed during quiet scene sweeps")

        if result["outcome"] == "RUNNING":
            # Each direction starts from the same new default route. The source
            # holds left/right for 900 ms and releases them in the loop.
            for command, sign in (("steer left", -1), ("steer right", 1)):
                reset = append_fx_and_fresh_status(result, link, next_rid, SCENES[0])
                validate_identity_snapshot(reset, command + " reset")
                next_rid += 1
                baseline = append_query(result, link, next_rid, "status", scene_expect(SCENES[0]))
                validate_identity_snapshot(baseline, command + " baseline")
                next_rid += 1
                t0 = time.monotonic_ns()
                result["transactions"].append({"request_id": None, "command": command, "wire": "raw-unprefixed"})
                save_result(result)
                link.send_raw(command)
                hold_wait = pump_no_tx(link, 0.35, result, command + " held-observation", quiet_windows)
                held = append_query(result, link, next_rid, "status", scene_expect(SCENES[0]))
                validate_identity_snapshot(held, command + " held state")
                next_rid += 1
                elapsed_ms = (time.monotonic_ns() - t0) / 1_000_000
                demand(elapsed_ms < 900, command + " held snapshot arrived after firmware auto-release")
                h0, h1 = baseline["wander_pose"]["heading"], held["wander_pose"]["heading"]
                delta = signed_heading_delta(h0, h1)
                demand(held["wander_pose"]["steps"] > 0 and delta * sign > 0,
                       command + " did not produce the expected held heading direction")
                boundary_wait = max(0.0, 1.10 - (time.monotonic_ns() - t0) / 1_000_000_000)
                if boundary_wait:
                    pump_no_tx(link, boundary_wait, result, command + " release-boundary", quiet_windows)
                boundary = append_query(result, link, next_rid, "status", scene_expect(SCENES[0]))
                validate_identity_snapshot(boundary, command + " release boundary")
                next_rid += 1
                post_release_wait = pump_no_tx(link, 0.40, result, command + " post-release", quiet_windows)
                released = append_query(result, link, next_rid, "status", scene_expect(SCENES[0]))
                validate_identity_snapshot(released, command + " released state")
                next_rid += 1
                demand(released["wander_pose"]["steps"] > 0 and
                       released["wander_pose"]["heading"] == boundary["wander_pose"]["heading"],
                       command + " heading continued changing after the 900 ms release")
                result["steer_trials"].append({
                    "command": command, "expected_heading_sign": sign, "baseline": baseline,
                    "held": held, "release_boundary": boundary, "released": released,
                    "held_signed_heading_delta": delta,
                    "hold_observation_elapsed_ms": elapsed_ms,
                    "hold_no_tx": hold_wait, "post_release_no_tx": post_release_wait,
                    "check": "PASS_SERIAL_INJECTED_APP_INPUT; physical touch not tested",
                })
                save_result(result)

            reset = append_fx_and_fresh_status(result, link, next_rid, SCENES[0])
            validate_identity_snapshot(reset, "reverse reset")
            next_rid += 1
            initial_reverse = reset["wander_pose"]["reverse"]
            for index, desired in ((0, not initial_reverse), (1, initial_reverse)):
                rid = next_rid
                result["transactions"].append({"request_id": None, "command": "steer reverse", "wire": "raw-unprefixed"})
                save_result(result)
                link.send_raw("steer reverse")
                pump_no_tx(link, 0.15, result, f"reverse-{index + 1}-hold-release", quiet_windows)
                observed = append_query(result, link, rid, "status", scene_expect(SCENES[0]))
                validate_identity_snapshot(observed, f"reverse toggle {index + 1}")
                next_rid += 1
                exact(observed["wander_pose"], "reverse", desired, f"reverse toggle {index + 1}")
                result.setdefault("reverse_trials", []).append({"index": index + 1, "wanted": desired,
                                                                  "observed": observed["wander_pose"]})
                save_result(result)

        if result["outcome"] == "RUNNING":
            final = append_query(result, link, next_rid, "status")
            validate_identity_snapshot(final, "final status")
            result["final_status"] = final
            demand(final["status"]["input_drops"] == start_losses["input_drops"] and
                   final["status"]["telemetry_drops"] == start_losses["telemetry_drops"],
                   "final input/telemetry loss counters changed")
            result["outcome"] = "CAPTURED_AND_AUDITED"
    except BaseException as error:
        result.update(outcome="FAILED_NO_RETRY", error=f"{type(error).__name__}: {error}")
        raise
    finally:
        if link is not None:
            link.close()
        result["finished_utc"] = datetime.now(timezone.utc).isoformat()
        result["host_adapter_sha256"] = sha256_file(Path(__file__).resolve())
        try:
            check_inputs_unchanged(frozen_paths, frozen, "after COM close")
            result["postrun_host_freeze"] = "PASS_UNCHANGED"
        except Exception as freeze_error:
            result["outcome"] = "FAILED_HOST_INPUT_DRIFT"
            result["host_drift"] = f"{type(freeze_error).__name__}: {freeze_error}"
        raw_path = output / "uart.jsonl"
        if raw_path.is_file():
            result["raw_uart_sha256"] = sha256_file(raw_path)
            try:
                intervals = [*quiet_windows, *result.get("no_tx_intervals", [])]
                result["uart_audit"] = audit_tx_windows(raw_path, intervals, result["transactions"])
            except Exception as audit_error:
                result["outcome"] = "FAILED_RAW_UART_AUDIT"
                result["audit_error"] = f"{type(audit_error).__name__}: {audit_error}"
        result.pop("results_path", None)
        save_result({**result, "results_path": str(output / "results.json")})
    demand(result["outcome"] in {"CAPTURED_AND_AUDITED", "STOPPED_ROUTE_TRANSFER_NO_SCENE_RATE_ATTRIBUTION"},
           "capture did not close all integrity gates")
    return result


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("plan", help="offline package/receipt admission and run plan")
    run = sub.add_parser("capture", help="explicit root-owned COM28 smoke; no flash/reset")
    run.add_argument("--physical", action="store_true")
    run.add_argument("--owner-confirmation")
    run.add_argument("--output", type=Path)
    args = parser.parse_args(argv)
    package = validate_package()
    installation = validate_install_receipt(package)
    if args.command == "plan":
        print(json.dumps(offline_plan(package, installation), indent=2))
        return 0
    demand(args.physical and args.owner_confirmation == OWNER_ACK and args.output is not None,
           "capture requires --physical --owner-confirmation and --output")
    result = capture(package, installation, args.output, args.owner_confirmation)
    print(f"{result['outcome']}: {args.output.resolve()}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
