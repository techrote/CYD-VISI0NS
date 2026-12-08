#!/usr/bin/env python3
"""Bounded WANDER labbridge audition and software-input smoke (revision 003).

The offline plan is the default. Physical mode is root-run only: it reuses the
pinned WANDER OTA adapter, validates App0 and HELLO, supplies the authorized
package token, keeps the same UART session through LAB_READY and game input,
then returns through the candidate's lab-only b rollback.
"""

from __future__ import annotations

import argparse
from datetime import datetime, timezone
import hashlib
import importlib.util
import io
import json
from pathlib import Path
import sys
import time


MAC = "b4:a6:4a:7a:fd:a8"
SOURCE_ROOT = Path(
    r"C:\Users\_\AppData\Local\Temp\cyd-wander-review-e376edd06ef5416a61dbdeb195a496d0c8812784"
)
ADAPTER_PATH = SOURCE_ROOT / "tools" / "wander_ota_adapter.py"
MISSION_REL = Path("experiments/voxel-worlds-003/research/cyd-wander-labbridge-20261208-001")
PACKAGE_REL = MISSION_REL / "package" / "CYD-WANDER-LABBRIDGE-d485ece6d0f9.zip"
EVIDENCE_REL = MISSION_REL / "functional-smoke-003"
RUN002_EVIDENCE_REL = MISSION_REL / "functional-smoke-002" / "physical-run-002"

EXPECTED_ARCHIVE = "b097e71334616b286b76ee65664813a01b61c620629316a98a3bfc03fc59ff01"
EXPECTED_IMAGE = "e2d5cc0e370d939a4efab598c142299080282b870c2dfe2b911e8114afef9d41"
EXPECTED_COMMIT = "d485ece6d0f942a752d712ecd4e0cf71bb5cd8ce"
EXPECTED_TREE = "50f10c50898569dca4d2c6a7ac63dcdccf126f99bb9744584a9438968819be77"
EXPECTED_INPUTS = "7d04d1b12a5f9d7e7c20986e43f1624e220e779602feb7c3e66bc3f379d8ac25"
EXPECTED_APP0_EMBEDDED = "66a2d27215486c49320d4580208126d073acfeebd3d916f71e20ecc4141d5299"
EXPECTED_COMMIT_TOKEN = (
    f"COMMIT WANDER {MAC} {EXPECTED_ARCHIVE} {EXPECTED_IMAGE}"
)
EXPECTED_RUN002_UART_SHA256 = "2a87497317176fa234fd8f149f99e7fb388a32dcf8706bece681abc930848c33"
EXPECTED_RUN002_SESSION_SHA256 = "5fd880d0298fbab24e3850ab86d3d5f26d78cb34b29ceffef4e157fab876266e"
OWNER_CONFIRMATION = "ROOT_SOLE_COM28_OWNER_B4A64A7AFDA8_ONE_SESSION_LABBRIDGE_SMOKE"
GAME_KEYS = set("cwrmjts")
STATUS_FIELDS = (
    "ready", "region", "x_q8", "lane_q8", "beacons", "surveys", "relics",
    "complete", "frames", "present_us", "heap_free", "heap_min", "arena_bytes",
    "strip_bytes", "parallel_projection", "touch_ready", "input_drops",
)
MIN_HEAP_FREE_BYTES = 32_768


class SmokeError(RuntimeError):
    pass


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def reject_duplicate_pairs(pairs):
    output = {}
    for key, value in pairs:
        if key in output:
            raise ValueError(f"duplicate JSON key: {key!r}")
        output[key] = value
    return output


def load_json(path: Path) -> dict:
    return json.loads(path.read_text(encoding="utf-8"), object_pairs_hook=reject_duplicate_pairs)


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SmokeError(message)


def find_repo_root() -> Path:
    for path in Path(__file__).resolve().parents:
        if (path / "AGENTS.md").is_file() and (path / "experiments").is_dir():
            return path
    raise SmokeError("could not find the source244 worktree root")


def import_adapter():
    if not ADAPTER_PATH.is_file():
        raise SmokeError(f"pinned TempWANDER adapter is missing: {ADAPTER_PATH}")
    spec = importlib.util.spec_from_file_location("pinned_wander_ota_adapter", ADAPTER_PATH)
    if spec is None or spec.loader is None:
        raise SmokeError("could not load the pinned WANDER adapter")
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module


adapter = import_adapter()


def admit_package(repo: Path) -> dict:
    package_path = repo / PACKAGE_REL
    package = adapter.validate_package(package_path, MAC, root=SOURCE_ROOT)
    require(package["archive_sha256"] == EXPECTED_ARCHIVE, "pinned WANDER archive hash mismatch")
    require(package["image_sha256"] == EXPECTED_IMAGE and len(package["image"]) == 517_904,
            "pinned WANDER app image differs from the reviewed package")
    require(package["source_commit"] == EXPECTED_COMMIT and
            package["source_tree_sha256"] == EXPECTED_TREE and
            package["firmware_inputs_sha256"] == EXPECTED_INPUTS,
            "TempWANDER source/build identity differs from the reviewed candidate")
    return package


def snapshot_file(path: Path) -> dict:
    info = path.stat()
    return {"sha256": sha256(path.read_bytes()), "bytes": info.st_size, "mtime_ns": info.st_mtime_ns}


def freeze_files(repo: Path) -> dict:
    paths = (
        Path(__file__).resolve(),
        Path(__file__).resolve().with_name("offline-plan-003.json"),
        Path(__file__).resolve().with_name("offline-tests-003.log"),
        Path(__file__).resolve().with_name("README.md"),
        Path(__file__).resolve().with_name("TYPE-BOUNDARY-AUDIT-003.md"),
        Path(__file__).resolve().with_name("test_wander_functional_smoke.py"),
        ADAPTER_PATH,
        repo / PACKAGE_REL,
        repo / MISSION_REL / "package" / "manifest.json",
        repo / MISSION_REL / "package" / "firmware.bin",
        repo / MISSION_REL / "firmware-build-receipt.json",
        repo / MISSION_REL / "firmware-input-manifest.json",
        repo / RUN002_EVIDENCE_REL / "session.json",
        repo / RUN002_EVIDENCE_REL / "uart.jsonl",
    )
    return {str(path): snapshot_file(path) for path in paths}


def compare_freeze(frozen: dict) -> list[dict]:
    failures = []
    for name, expected in frozen.items():
        path = Path(name)
        if not path.is_file():
            failures.append({"path": name, "reason": "missing"})
            continue
        actual = snapshot_file(path)
        if actual != expected:
            failures.append({"path": name, "expected": expected, "actual": actual})
    return failures


def verify_prior_rollback(repo: Path) -> dict:
    """Plan evidence only; physical execution repeats the strict live guard."""
    receipt_path = repo / MISSION_REL / "trial-rts-001" / "session.json"
    receipt = load_json(receipt_path)
    status, ota = receipt["rollback_status"]["status"], receipt["rollback_status"]["ota_status"]
    require(receipt["outcome"] == "rts_rollback_pass", "retained RTS rollback receipt is not PASS")
    require(status["mac"] == MAC and status["build_identity"] ==
            "VISIONS_BUILD:244194ff7912:clean:ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b",
            "retained rollback receipt is not the pinned A6 board/source")
    require(ota["running_offset"] == 0x10000 and ota["selected_offset"] == 0x10000 and
            ota["image_state"] == 2 and ota["source_tree_sha256"] ==
            "ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b",
            "retained rollback receipt does not show VALID A6 App0")
    return {
        "receipt": str(receipt_path),
        "outcome": receipt["outcome"],
        "closed_utc": receipt["closed_utc"],
        "mac": MAC,
        "running_offset": ota["running_offset"],
        "image_state": ota["image_state"],
        "source_tree_sha256": ota["source_tree_sha256"],
        "scope": "historical evidence only; capture still requires a new live App0 status and HELLO gate",
    }


def plan() -> int:
    repo = find_repo_root()
    package = admit_package(repo)
    rollback = verify_prior_rollback(repo)
    run002_session_path = repo / RUN002_EVIDENCE_REL / "session.json"
    run002_uart_path = repo / RUN002_EVIDENCE_REL / "uart.jsonl"
    require(sha256(run002_uart_path.read_bytes()) == EXPECTED_RUN002_UART_SHA256,
            "closed functional-smoke-002 raw UART fixture hash changed")
    require(sha256(run002_session_path.read_bytes()) == EXPECTED_RUN002_SESSION_SHA256,
            "closed functional-smoke-002 session fixture hash changed")
    run002_session = load_json(run002_session_path)
    require(run002_session.get("outcome") == "FAILED_OR_ABORTED" and
            run002_session.get("terminal_exit_code") == 1 and
            run002_session.get("rollback_pass") is True and
            run002_session.get("game_commands") == [],
            "closed functional-smoke-002 fixture does not prove pre-input failure plus rollback")
    run002_ota = run002_session.get("rollback_status", {}).get("ota_status", {})
    require(run002_ota.get("running_offset") == 0x10000 and
            run002_ota.get("selected_offset") == 0x10000 and
            run002_ota.get("image_state") == 2,
            "closed functional-smoke-002 fixture does not prove the A6 App0 return")
    require("serial" not in sys.modules, "offline plan unexpectedly imported pyserial")
    plan_record = {
        "schema": 1,
        "outcome": "OFFLINE_PLAN_PASS_NO_PORT_OPENED",
        "physical": False,
        "serial_module_imported": False,
        "port_opened": False,
        "helper_sha256": sha256(Path(__file__).resolve().read_bytes()),
        "source_root": str(SOURCE_ROOT),
        "adapter_path": str(ADAPTER_PATH),
        "adapter_sha256": sha256(ADAPTER_PATH.read_bytes()),
        "package_path": str(repo / PACKAGE_REL),
        "package_zip_sha256": package["archive_sha256"],
        "manifest_sha256": package["manifest_sha256"],
        "app_sha256": package["image_sha256"],
        "app_bytes": len(package["image"]),
        "source_commit": package["source_commit"],
        "source_tree_sha256": package["source_tree_sha256"],
        "firmware_inputs_sha256": package["firmware_inputs_sha256"],
        "target_mac": MAC,
        "target_slot": {"offset": 0x190000, "partition": "app1", "capacity": 0x180000},
        "resident_guard": {
            "app0_offset": 0x10000,
            "source_commit": "244194ff7912dbb7edfe845def887e81677a584f",
            "source_tree_sha256": "ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b",
            "embedded_image_sha256": EXPECTED_APP0_EMBEDDED,
            "image_state": "VALID",
        },
        "authorized_commit_token": EXPECTED_COMMIT_TOKEN,
        "historical_rollback": rollback,
        "historical_run002_regression_fixture": {
            "session": str(run002_session_path),
            "session_sha256": EXPECTED_RUN002_SESSION_SHA256,
            "raw_uart": str(run002_uart_path),
            "raw_uart_sha256": EXPECTED_RUN002_UART_SHA256,
            "outcome": run002_session["outcome"],
            "error": run002_session.get("error"),
            "game_commands": len(run002_session["game_commands"]),
            "rollback_pass": run002_session["rollback_pass"],
            "scope": "closed historical replay only; no input or hardware access",
        },
        "required_live_preflight": [
            "validate exact package/current clean TempWANDER source and all firmware input hashes before COM open",
            "open COM28 once with DTR=False and RTS=False",
            "check current A6 App0 status and VALID slot through the unchanged adapter guard",
            "check HELLO target MAC, board, inactive App1 offset/capacity, and running A6 source/tree",
            "reuse this exact AuditPort from upload through LAB_READY, game commands, and b rollback",
        ],
        "fresh_save_gate": [
            "before LAB_READY, require UART diagnostics save0 NOT_FOUND then save1 NOT_FOUND",
            "reject any save event before LAB_READY",
            "query initial software status and require fresh region-0 zero-progress state",
            "if any save-state evidence is missing or inconsistent, send no game keys and return with b",
        ],
        "bounded_game_sequence": [
            "fresh Title: c,c,c (New Journey dialogue, Help, Explore), with bounded 250 ms no-TX waits",
            "w for 2 seconds, then r for 2 seconds; query software status and check frames, position, heap, touch-ready, and zero input drops",
            "w to stop, then verify position stable during a 400 ms no-TX interval",
            "m then m for source-defined Explore/Pause/Explore controls",
            "j then t to exercise source-defined Journal and Atlas opening inputs; no serial Back exists",
            "require a successful normal save event from New Journey/menu; send s once only if no successful save was observed",
            "send b once through the same open connection and verify A6 App0 VALID with adapter return guard",
        ],
        "important_limits": [
            "WANDER software status has no current-screen field; no UI screen appearance or visual correctness claim.",
            "Game status has no request_id; each query is ordered and single-owner on the same UART.",
            "Position/frame/heap checks prove software progression only; physical touch, route completeness, optical FPS, and full gameplay are not qualified.",
            "The diagnostic proves both save slots absent at this boot only. No erase or factory reset is issued.",
            "NVS writes occur only through ordinary game autosave/one explicit fallback save; A6 App0 and its partition table are not written.",
        ],
        "launcher_encoding": {
            "flags": ["-X", "utf8", "-B"],
            "reason": "Windows consoles using CP1252 can fail while printing replacement characters from decoded UART diagnostics; UTF-8 mode is required for plan, tests, and any owner-run capture.",
        },
        "startup_save_gate_type_contract": "save_not_found_gate decodes raw UART bytes once to list[str]; startup_save_gate_record and JSON receipt construction consume only those strings.",
    }
    out_dir = repo / EVIDENCE_REL
    out_dir.mkdir(parents=True, exist_ok=True)
    out_path = out_dir / "offline-plan-003.json"
    out_path.write_text(json.dumps(plan_record, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    print(json.dumps(plan_record, indent=2))
    print(f"Plan saved: {out_path}")
    print("Offline package/source admission PASS; pyserial was not imported and no port was opened.")
    return 0


class TeeAuditPort:
    """Retain readline payloads consumed by the existing adapter guards."""
    def __init__(self, wrapped):
        self.wrapped = wrapped
        self.lines: list[bytes] = []

    def readline(self) -> bytes:
        data = self.wrapped.readline()
        if not isinstance(data, bytes):
            raise SmokeError("UART readline returned text; expected raw bytes")
        if data:
            self.lines.append(data)
        return data

    def write(self, data: bytes) -> int:
        if not isinstance(data, bytes):
            raise SmokeError("UART write received text; expected encoded bytes")
        written = self.wrapped.write(data)
        if type(written) is not int:
            raise SmokeError("UART write did not return a byte count")
        return written

    def __getattr__(self, name):
        return getattr(self.wrapped, name)


class Runner:
    def __init__(self, port: TeeAuditPort):
        self.port = port
        self.result = {
            "schema": 1,
            "outcome": "RUNNING",
            "started_utc": datetime.now(timezone.utc).isoformat(),
            "target_mac": MAC,
            "package_archive_sha256": EXPECTED_ARCHIVE,
            "package_image_sha256": EXPECTED_IMAGE,
            "source_commit": EXPECTED_COMMIT,
            "source_tree_sha256": EXPECTED_TREE,
            "firmware_inputs_sha256": EXPECTED_INPUTS,
            "game_commands": [],
            "game_statuses": [],
            "game_save_events": [],
            "device_text": [],
            "no_tx_windows": [],
            "operator_visual_input": False,
            "touch_tested": False,
            "rts_reset_used": False,
        }
        self.tx_blocked = False

    def _line_event(self, raw: bytes):
        text = raw.decode("utf-8", "replace").strip()
        try:
            item = json.loads(text, object_pairs_hook=reject_duplicate_pairs)
        except (ValueError, TypeError):
            self.result["device_text"].append(text)
            return None
        if not isinstance(item, dict):
            raise SmokeError("device emitted a non-object JSON line")
        if item.get("type") == "save":
            if type(item.get("ok")) is not bool or type(item.get("sequence")) is not int:
                raise SmokeError("malformed save acknowledgement")
            self.result["game_save_events"].append(item)
            if item["ok"] is not True:
                raise SmokeError("normal game save failed; stop before further writes")
            return None
        if item.get("type") == "labbridge" and item.get("event") in ("reject-pending", "return-rejected"):
            raise SmokeError(f"candidate self-rejected: {item}")
        if item.get("type") == "status" and "region" in item:
            return item
        raise SmokeError(f"unexpected unsolicited device event: {item}")

    def validate_game_status(self, status: dict, label: str) -> None:
        require(status.get("type") == "status", f"{label}: not a WANDER status row")
        for field in STATUS_FIELDS:
            require(field in status, f"{label}: missing WANDER status field {field}")
        require(status["ready"] is True and status["touch_ready"] is True,
                f"{label}: app or touch initialization is not ready")
        for field in ("region", "x_q8", "lane_q8", "beacons", "surveys", "relics",
                      "frames", "present_us", "heap_free", "heap_min", "arena_bytes",
                      "strip_bytes", "input_drops"):
            require(type(status[field]) is int and status[field] >= 0,
                    f"{label}: invalid numeric status field {field}")
        require(type(status["complete"]) is bool and
                type(status["parallel_projection"]) is bool,
                f"{label}: invalid boolean status field")
        require(status["region"] < 6, f"{label}: region index outside the six-region game")
        require(status["heap_free"] >= MIN_HEAP_FREE_BYTES,
                f"{label}: free heap below the bounded 32 KiB safety floor")
        require(status["input_drops"] == 0, f"{label}: input drops are nonzero")

    def record_status(self, label: str, status: dict) -> dict:
        self.validate_game_status(status, label)
        if self.result["game_statuses"]:
            first = self.result["game_statuses"][0]["status"]
            require(status["input_drops"] == first["input_drops"] == 0,
                    f"{label}: input-drop counter changed")
        item = {"label": label, "status": status}
        self.result["game_statuses"].append(item)
        return status

    def send_key(self, key: str) -> None:
        require(not self.tx_blocked, "host TX blocked during a no-TX window")
        require(key in GAME_KEYS or key == "?", f"unreviewed WANDER game key {key!r}")
        wire = key.encode("ascii")
        written = self.port.write(wire)
        require(written == len(wire), f"short UART write for game key {key!r}")
        self.port.flush()
        self.result["game_commands"].append({
            "command": key,
            "wire_hex": wire.hex(),
            "t_ns": time.monotonic_ns() - self.port.started_ns,
        })

    def query_status(self, label: str, timeout_s: float = 4.0) -> dict:
        require(not self.tx_blocked, "status query attempted during a no-TX window")
        self.send_key("?")
        deadline = time.monotonic() + timeout_s
        while time.monotonic() < deadline:
            raw = self.port.readline()
            if not raw:
                continue
            item = self._line_event(raw)
            if item is not None:
                return self.record_status(label, item)
        raise TimeoutError(f"no WANDER status row after {label}")

    def no_tx_wait(self, duration_s: float, label: str) -> dict:
        require(duration_s > 0, "no-TX wait must be bounded and positive")
        require(not self.tx_blocked, "nested no-TX window")
        start_mono = time.monotonic_ns()
        window = {
            "label": label,
            "start_ns": start_mono - self.port.started_ns,
        }
        self.tx_blocked = True
        error = None
        try:
            deadline = time.monotonic() + duration_s
            while time.monotonic() < deadline:
                raw = self.port.readline()
                if raw:
                    self._line_event(raw)
        except BaseException as caught:
            error = caught
        finally:
            end_mono = time.monotonic_ns()
            self.tx_blocked = False
            window["end_ns"] = end_mono - self.port.started_ns
            window["elapsed_ns"] = end_mono - start_mono
            self.result["no_tx_windows"].append(window)
            self.port.event("game_no_tx_window", **window)
        if error is not None:
            raise error
        require(window["elapsed_ns"] >= int(duration_s * 900_000_000),
                f"{label}: no-TX interval ended too early")
        return window


def save_not_found_gate(lines: list[bytes]) -> list[str]:
    require(all(isinstance(line, bytes) for line in lines),
            "startup save gate expects raw UART bytes")
    text_lines = [line.decode("utf-8", "replace").strip() for line in lines]
    ready_index = next((i for i, line in enumerate(text_lines)
                        if '"event":"LAB_READY"' in line), None)
    require(ready_index is not None, "captured startup lines do not include LAB_READY")
    before_ready = text_lines[:ready_index]
    save0 = next((i for i, line in enumerate(before_ready) if "save0 NOT_FOUND" in line), None)
    save1 = next((i for i, line in enumerate(before_ready) if "save1 NOT_FOUND" in line), None)
    require(save0 is not None and save1 is not None and save0 < save1,
            "both save0/save1 NOT_FOUND diagnostics were not observed before LAB_READY")
    for line in before_ready:
        try:
            item = json.loads(line, object_pairs_hook=reject_duplicate_pairs)
        except ValueError:
            continue
        require(not (isinstance(item, dict) and item.get("type") == "save"),
                "save event occurred before LAB_READY; refuse the fresh journey sequence")
    return before_ready


def startup_save_gate_record(lines: list[bytes]) -> dict:
    """Build the JSON-ready gate receipt from the once-decoded text lines."""
    before_ready = save_not_found_gate(lines)
    diagnostics = [line for line in before_ready
                   if "save0 NOT_FOUND" in line or "save1 NOT_FOUND" in line]
    require(any("save0 NOT_FOUND" in line for line in diagnostics) and
            any("save1 NOT_FOUND" in line for line in diagnostics),
            "startup save diagnostic receipt is incomplete")
    return {
        "diagnostics": diagnostics,
        "both_absent_before_lab_ready": True,
        "save_event_before_lab_ready": False,
    }


def position(status: dict) -> tuple[int, int, int]:
    return status["region"], status["x_q8"], status["lane_q8"]


def frame_delta(before: dict, after: dict) -> int:
    return (after["frames"] - before["frames"]) & 0xFFFFFFFF


def verify_fresh_progress(status: dict, label: str) -> None:
    require(status["region"] == 0 and status["beacons"] == 0 and
            status["surveys"] == 0 and status["relics"] == 0 and
            status["complete"] is False,
            f"{label}: status is not a fresh zero-progress journey")


def parse_raw_tx(evidence_dir: Path) -> list[dict]:
    raw_path = evidence_dir / "uart.jsonl"
    tx = []
    previous = -1
    for line_no, line in enumerate(raw_path.read_text(encoding="ascii").splitlines(), 1):
        row = json.loads(line, object_pairs_hook=reject_duplicate_pairs)
        if "t_ns" not in row:
            continue
        require(type(row["t_ns"]) is int and row["t_ns"] >= previous,
                f"raw UART row {line_no}: timestamp malformed or decreasing")
        previous = row["t_ns"]
        if row.get("direction") == "tx":
            tx.append({"t_ns": row["t_ns"], "wire": bytes.fromhex(row["hex"])})
    return tx


def audit_game_tx_and_quiet(result: dict, evidence_dir: Path) -> dict:
    tx = parse_raw_tx(evidence_dir)
    unexpected_window_tx = [
        {"t_ns": item["t_ns"], "window": window["label"], "wire_hex": item["wire"].hex()}
        for item in tx
        for window in result["no_tx_windows"]
        if window["start_ns"] <= item["t_ns"] < window["end_ns"]
    ]
    require(not unexpected_window_tx, "raw UART shows TX during a persisted no-TX interval")
    one_byte = [item["wire"].decode("ascii") for item in tx if len(item["wire"]) == 1]
    expected_game = [item["command"] for item in result["game_commands"]]
    # b is emitted only by the retained adapter return helper after the smoke.
    if result.get("rollback_requested"):
        expected_game.append("b")
    require(one_byte == expected_game, "raw one-byte game TX differs from the saved command trace")
    return {
        "all_tx_rows": len(tx),
        "one_byte_game_commands": one_byte,
        "game_command_plan_exact_match": True,
        "persisted_no_tx_window_count": len(result["no_tx_windows"]),
        "tx_during_persisted_no_tx_windows": 0,
        "raw_uart_sha256": sha256((evidence_dir / "uart.jsonl").read_bytes()),
    }


def terminal_failure_reasons(result: dict) -> list[str]:
    """Return why a capture is not a complete, audited return-to-A6 PASS."""
    failures = []
    if result.get("outcome") != "FUNCTIONAL_SMOKE_PASS_RETURNED_TO_A6":
        failures.append("functional smoke outcome is not PASS_RETURNED_TO_A6")
    if result.get("rollback_requested") is not True or result.get("rollback_pass") is not True:
        failures.append("b rollback did not complete successfully")
    if not isinstance(result.get("rollback_status"), dict):
        failures.append("final rollback status is missing")
    settings = result.get("actual_serial_settings")
    if not isinstance(settings, dict) or settings.get("dtr") is not False or settings.get("rts") is not False:
        failures.append("serial line state was not proven DTR=False and RTS=False")
    for key in ("line_state_error", "rollback_error", "uart_audit_error", "close_error"):
        if key in result:
            failures.append(f"{key} was recorded")
    audit = result.get("uart_audit")
    if not isinstance(audit, dict):
        failures.append("raw UART audit result is missing")
    else:
        if audit.get("game_command_plan_exact_match") is not True:
            failures.append("raw UART game-command audit did not pass")
        if audit.get("tx_during_persisted_no_tx_windows") != 0:
            failures.append("raw UART shows TX during a persisted no-TX window")
        if not isinstance(audit.get("raw_uart_sha256"), str) or len(audit["raw_uart_sha256"]) != 64:
            failures.append("raw UART audit hash is missing")
    if result.get("host_freeze_after_close") != []:
        failures.append("frozen host inputs changed or post-close freeze check is missing")
    if result.get("postrun_source_package_validation") != "PASS_UNCHANGED":
        failures.append("post-run source/package validation did not pass")
    return failures


def capture_exit_code(result: dict) -> int:
    """Only the complete PASS+rollback+audit terminal record exits zero."""
    return 0 if not terminal_failure_reasons(result) else 1


def capture(args) -> int:
    repo = find_repo_root()
    package = admit_package(repo)
    require(args.physical is True, "physical mode requires --physical")
    require(args.port == "COM28", "this reviewed helper is bound to COM28")
    require(args.expected_mac == MAC, "this reviewed helper is bound to the new-board MAC")
    require(args.owner_confirmation == OWNER_CONFIRMATION,
            "owner confirmation phrase differs from the reviewed COM28 run")
    evidence_dir = args.evidence_dir.expanduser().resolve()
    evidence_dir.mkdir(parents=True, exist_ok=False)
    frozen = freeze_files(repo)
    result = {
        "schema": 1,
        "outcome": "RUNNING",
        "started_utc": datetime.now(timezone.utc).isoformat(),
        "port": args.port,
        "baud": 115200,
        "dtr": False,
        "rts": False,
        "target_mac": MAC,
        "package_zip": str(repo / PACKAGE_REL),
        "package_archive_sha256": package["archive_sha256"],
        "package_image_sha256": package["image_sha256"],
        "source_commit": package["source_commit"],
        "source_tree_sha256": package["source_tree_sha256"],
        "firmware_inputs_sha256": package["firmware_inputs_sha256"],
        "host_freeze_before_open": frozen,
        "committed": False,
        "lab_ready": None,
        "game_commands": [],
        "game_statuses": [],
        "game_save_events": [],
        "device_text": [],
        "no_tx_windows": [],
        "operator_visual_input": False,
        "touch_tested": False,
        "rts_reset_used": False,
    }
    raw = None
    port = None
    runner = None
    rollback_done = False
    try:
        require("serial" not in sys.modules, "pyserial was imported before physical mode")
        import serial
        raw = serial.Serial(port=None, baudrate=115200, timeout=0.1, write_timeout=3.0)
        raw.port = args.port
        raw.dtr = False
        raw.rts = False
        raw.open()
        if raw.dtr is not False or raw.rts is not False:
            raw.close()
            raise SmokeError("UART did not retain DTR=False and RTS=False after open")
        port = TeeAuditPort(adapter.AuditPort(raw, evidence_dir / "uart.jsonl"))
        runner = Runner(port)
        runner.result = result
        result["actual_serial_settings"] = {
            "port": args.port, "baud": 115200, "dtr": raw.dtr, "rts": raw.rts,
        }
        preflight = adapter.read_status(port)
        adapter.check_status_snapshot(preflight, MAC)
        result["preflight_a6_app0"] = preflight
        decoder = adapter.Decoder()
        hello_frame = adapter._request_hello(port, decoder)
        hello = adapter.check_hello(hello_frame, MAC, len(package["image"]))
        result["hello"] = hello

        # The package-specific COMMIT was authorized in the task. Supply this
        # exact token to the unchanged transfer guard without asking the owner.
        saved_stdin = sys.stdin
        try:
            sys.stdin = io.StringIO(EXPECTED_COMMIT_TOKEN + "\n")
            committed = adapter.transfer(
                port, package, commit=True, session=hello_frame.session, decoder=decoder,
            )
        finally:
            sys.stdin = saved_stdin
        require(committed is True, "the authorized package COMMIT was not accepted")
        result["committed"] = True
        result["commit_token"] = EXPECTED_COMMIT_TOKEN

        startup_line_start = len(port.lines)
        lab_ready = adapter.wait_lab_ready(port, package, timeout=30.0)
        result["lab_ready"] = lab_ready
        startup_lines = port.lines[startup_line_start:]
        result["startup_save_gate"] = startup_save_gate_record(startup_lines)

        first = runner.query_status("fresh-title-status")
        require(not result["game_save_events"],
                "unexpected save event appeared before the first fresh-journey input")
        verify_fresh_progress(first, "fresh-title-status")
        require(first["x_q8"] == 24 * 256 and first["lane_q8"] == 0,
                "fresh title camera does not match the source-defined camp start")
        result["fresh_state_gate"] = "PASS: region 0, zero beacons/surveys/relics, default camp coordinate"

        # Both slots were proven absent in this exact boot. Game::key maps Enter
        # from Title to New Journey, then Dialogue -> Help -> Explore.
        expected_transitions = [
            ("c", "Title-to-NewJourney-dialogue"),
            ("c", "Dialogue-to-Help"),
            ("c", "Help-to-Explore"),
        ]
        for index, (key, transition) in enumerate(expected_transitions, 1):
            runner.send_key(key)
            runner.no_tx_wait(0.25, f"fresh-journey-step-{index}")
            result.setdefault("source_defined_game_transitions", []).append({
                "command": key, "expected_transition": transition,
                "basis": "pinned src/game/game.cpp key/activate flow; screen name is not reported in serial status",
            })
        fresh_explore = runner.query_status("after-fresh-explore-sequence")
        verify_fresh_progress(fresh_explore, "after-fresh-explore-sequence")
        require(frame_delta(first, fresh_explore) > 0, "frames did not advance through fresh journey entry")

        # Ordinary software walking and reverse controls, two bounded windows.
        runner.send_key("w")
        runner.no_tx_wait(2.0, "walk-forward-2s")
        walked = runner.query_status("after-walk-forward")
        require(frame_delta(fresh_explore, walked) > 0, "frame counter did not advance while walking")

        runner.send_key("r")
        runner.no_tx_wait(2.0, "walk-reverse-2s")
        reversed_walk = runner.query_status("after-walk-reverse")
        require(frame_delta(walked, reversed_walk) > 0, "frame counter did not advance during reverse walk")
        forward_moved = position(fresh_explore) != position(walked)
        reverse_moved = position(walked) != position(reversed_walk)
        require(forward_moved and reverse_moved,
                "fresh route position did not change in both bounded walk directions")
        result["movement_check"] = {
            "forward_position_before": position(fresh_explore),
            "forward_position_after": position(walked),
            "reverse_position_after": position(reversed_walk),
            "forward_changed": forward_moved,
            "reverse_changed": reverse_moved,
            "scope": "software position/frame progression; no route-completeness or optical-FPS claim",
        }

        runner.send_key("w")  # Stop the reverse walk.
        stop_start = runner.query_status("after-walk-stop-key")
        runner.no_tx_wait(0.4, "walk-stop-stability-400ms")
        stop_end = runner.query_status("after-walk-stop-quiet")
        require(frame_delta(stop_start, stop_end) > 0, "frames stopped advancing after walk was stopped")
        require(position(stop_start) == position(stop_end), "position changed while software walk was stopped")
        result["walk_stop_check"] = "PASS: frames advanced and position stayed fixed through 400 ms"

        # M is source-defined Explore/Pause/Explore. Journal and Atlas are open
        # commands only: the serial control table has no Back key.
        for key, wait_s, label in (
            ("m", 0.30, "menu-pause"),
            ("m", 0.30, "menu-resume"),
            ("j", 0.30, "journal-open"),
            ("t", 0.30, "atlas-open"),
        ):
            runner.send_key(key)
            runner.no_tx_wait(wait_s, label)
            status = runner.query_status(f"status-after-{label}")
            require(status["frames"] > 0, f"{label}: game frame counter stopped")
            result.setdefault("navigation_checks", []).append({
                "command": key,
                "label": label,
                "frames_healthy": status["ready"] and status["frames"] > 0,
                "screen_claim": "not exposed by serial status",
            })
        # If this exact run yielded no ordinary successful save ACK, make one
        # bounded explicit save attempt only. Never erase or factory-reset NVS.
        explicit_s_sent = False
        if not result["game_save_events"]:
            runner.send_key("s")
            explicit_s_sent = True
            runner.no_tx_wait(0.75, "explicit-save-ack")
        require(result["game_save_events"] and
                all(event["ok"] is True for event in result["game_save_events"]),
                "normal game save did not produce a successful acknowledgement")
        result["save_check"] = {
            "successful_save_events": result["game_save_events"],
            "explicit_s_sent": explicit_s_sent,
            "reason": "explicit s is sent at most once and only if no successful autosave was observed",
        }
        final_game = runner.query_status("final-game-status")
        require(final_game["input_drops"] == 0 and final_game["heap_free"] >= MIN_HEAP_FREE_BYTES,
                "final game status failed the bounded health gate")
        result["final_game_status"] = final_game
        result["functional_checks"] = {
            "fresh_save_gate": True,
            "fresh_entry_sequence": True,
            "frames_advanced": True,
            "forward_and_reverse_position_changed": True,
            "walk_stop_stable": True,
            "menu_pause_resume_commands_sent": True,
            "journal_and_atlas_open_commands_sent": True,
            "successful_nvs_save_ack": True,
            "zero_input_drops": True,
            "minimum_free_heap_bytes": MIN_HEAP_FREE_BYTES,
            "no_ui_screen_or_physical_touch_claim": True,
        }
        result["rollback_requested"] = True
        result["rollback_status"] = adapter.return_to_resident(port, MAC)
        rollback_done = True
        result["outcome"] = "FUNCTIONAL_SMOKE_PASS_RETURNED_TO_A6"
    except BaseException as error:
        result["outcome"] = "FAILED_OR_ABORTED"
        result["error"] = f"{type(error).__name__}: {error}"
        raise
    finally:
        # Once the candidate is known to have committed, use the same open port
        # to return through b even if a bounded software check stops early.
        if (port is not None and result.get("committed") and not rollback_done and
                not result.get("rollback_requested")):
            try:
                result["rollback_requested"] = True
                result["rollback_status"] = adapter.return_to_resident(port, MAC)
                rollback_done = True
                if result["outcome"] == "RUNNING":
                    result["outcome"] = "STOPPED_AFTER_ROLLBACK"
            except BaseException as rollback_error:
                result["rollback_error"] = f"{type(rollback_error).__name__}: {rollback_error}"
                result["outcome"] = "FAILED_ROLLBACK"
        if port is not None:
            try:
                if raw is not None and (raw.dtr is not False or raw.rts is not False):
                    result["line_state_error"] = "DTR/RTS changed unexpectedly during run"
                result["uart_audit"] = audit_game_tx_and_quiet(result, evidence_dir)
            except BaseException as audit_error:
                result["uart_audit_error"] = f"{type(audit_error).__name__}: {audit_error}"
                result["outcome"] = "FAILED_UART_AUDIT"
            try:
                port.close()
            except Exception as close_error:
                result["close_error"] = f"{type(close_error).__name__}: {close_error}"
                result["outcome"] = "FAILED_CLOSE"
        elif raw is not None:
            try:
                if raw.is_open:
                    raw.close()
            except Exception as close_error:
                result["close_error"] = f"{type(close_error).__name__}: {close_error}"
                result["outcome"] = "FAILED_CLOSE"
        result["host_freeze_after_close"] = compare_freeze(frozen)
        if result["host_freeze_after_close"]:
            result["outcome"] = "FAILED_HOST_INPUT_DRIFT"
        try:
            postrun_package = adapter.validate_package(repo / PACKAGE_REL, MAC, root=SOURCE_ROOT)
            require(postrun_package["archive_sha256"] == EXPECTED_ARCHIVE and
                    postrun_package["source_commit"] == EXPECTED_COMMIT and
                    postrun_package["source_tree_sha256"] == EXPECTED_TREE and
                    postrun_package["firmware_inputs_sha256"] == EXPECTED_INPUTS,
                    "post-run TempWANDER package/source identity changed")
            result["postrun_source_package_validation"] = "PASS_UNCHANGED"
        except BaseException as source_error:
            result["postrun_source_package_validation"] = (
                f"FAIL: {type(source_error).__name__}: {source_error}"
            )
            result["outcome"] = "FAILED_HOST_INPUT_DRIFT"
        result["finished_utc"] = datetime.now(timezone.utc).isoformat()
        result["rollback_pass"] = rollback_done and "rollback_status" in result
        result["terminal_failure_reasons"] = terminal_failure_reasons(result)
        result["terminal_exit_code"] = capture_exit_code(result)
        if result["terminal_exit_code"] != 0 and result["outcome"] == "FUNCTIONAL_SMOKE_PASS_RETURNED_TO_A6":
            result["outcome"] = "FAILED_TERMINAL_VALIDATION"
        (evidence_dir / "session.json").write_text(
            json.dumps(result, indent=2, sort_keys=True, allow_nan=False) + "\n",
            encoding="utf-8",
        )
    return result["terminal_exit_code"]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("plan", help="offline source/package/preflight plan only")
    run = sub.add_parser("capture", help="root-owned one-session physical smoke")
    run.add_argument("--physical", action="store_true", help="required physical-action guard")
    run.add_argument("--port", required=True)
    run.add_argument("--expected-mac", required=True)
    run.add_argument("--owner-confirmation", required=True)
    run.add_argument("--evidence-dir", required=True, type=Path)
    args = parser.parse_args()
    try:
        if args.command == "plan":
            return plan()
        return capture(args)
    except (SmokeError, adapter.AdmissionError, OSError, RuntimeError, TimeoutError,
            KeyError, ValueError) as error:
        print(f"WANDER functional smoke stopped: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
