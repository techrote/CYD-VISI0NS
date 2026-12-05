"""Opt-in physical qualification for the resident CYD serial OTA receiver.

This script has no port side effects unless --physical is supplied. Full mode
also requires --commit-full and --allow-qualification-fault. It never invokes
esptool, ROM download mode, DTR/RTS reset transitions, or a hardware reset.
"""

from __future__ import annotations

import argparse
from contextlib import redirect_stderr, redirect_stdout
from datetime import datetime, timezone
import hashlib
import io
import json
from pathlib import Path
import sys
import time
from typing import Any, Callable

ROOT = Path(__file__).resolve().parents[3]
OTA_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(OTA_DIR))

import protocol
import uploader

from protocol import ACK, HELLO, Kind, Decoder, Frame, encode, upload_frames

APP0_OFFSET = 0x10000
APP1_OFFSET = 0x190000
SLOT_BYTES = 0x180000
IMAGE_VALID = 2  # ESP_OTA_IMG_VALID from esp_ota_ops.h.
TIMEOUT_NAK = 14
BAD_CRC_NAK = 2
BAUD = 115200


def digest_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


class Receipt:
    def __init__(self, output: Path, args: argparse.Namespace):
        output = output.expanduser().resolve()
        if output.exists():
            raise FileExistsError(f"refusing to reuse qualification output directory: {output}")
        output.mkdir(parents=True, exist_ok=False)
        self.output = output
        self.data: dict[str, Any] = {
            "schema": 1,
            "started_utc": datetime.now(timezone.utc).isoformat(),
            "suite": args.suite,
            "port": args.port,
            "expected_mac": args.expected_mac,
            "baud": BAUD,
            "dtr": False,
            "rts": False,
            "good_package": str(args.package.resolve()),
            "fault_package": str(args.fault_package.resolve()) if args.fault_package else None,
            "cases": [],
            "outcome": "running",
        }
        self.save()

    def save(self) -> None:
        temporary = self.output / "receipt.json.tmp"
        final = self.output / "receipt.json"
        temporary.write_text(json.dumps(self.data, indent=2, sort_keys=True) + "\n", encoding="utf-8")
        temporary.replace(final)

    def case(self, name: str, action: Callable[["RawUartLog"], dict[str, Any]]) -> dict[str, Any]:
        log_path = self.output / f"{len(self.data['cases']) + 1:02d}-{name}.uart.jsonl"
        logger = RawUartLog(log_path)
        started = time.monotonic()
        try:
            details = action(logger)
            result = {"name": name, "status": "PASS", "elapsed_s": round(time.monotonic() - started, 3),
                      **details}
        except Exception as error:
            result = {"name": name, "status": "FAIL", "elapsed_s": round(time.monotonic() - started, 3),
                      "error": f"{type(error).__name__}: {error}"}
            raise
        finally:
            logger.close()
            result["uart_log"] = str(log_path.relative_to(self.output))
            result["uart_log_sha256"] = digest_file(log_path)
            self.data["cases"].append(result)
            self.save()
        return result


class RawUartLog:
    """JSONL raw-byte capture; each record preserves exact RX/TX bytes."""

    def __init__(self, path: Path):
        self.started_ns = time.monotonic_ns()
        self.file = path.open("x", encoding="ascii", newline="\n")
        self.closed = False

    def event(self, event: str, **fields: Any) -> None:
        record = {"t_ns": time.monotonic_ns() - self.started_ns, "event": event, **fields}
        self.file.write(json.dumps(record, sort_keys=True) + "\n")
        self.file.flush()

    def bytes(self, direction: str, payload: bytes) -> None:
        if payload:
            self.event(direction, length=len(payload), hex=payload.hex())

    def close(self) -> None:
        if not self.closed:
            self.file.close()
            self.closed = True


class LoggedSerial:
    """PySerial-compatible wrapper which sets DTR/RTS low before open."""

    def __init__(self, serial_class, log: RawUartLog, *, hold_open_after_close: bool = False,
                 **kwargs: Any):
        self._serial_class = serial_class
        self._log = log
        self._kwargs = dict(kwargs)
        self.port = kwargs.get("port")
        self.baudrate = kwargs.get("baudrate", BAUD)
        self.timeout = kwargs.get("timeout", 0.2)
        self.write_timeout = kwargs.get("write_timeout", 3)
        self.dtr: bool | None = None
        self.rts: bool | None = None
        self._raw = None
        self._hold_open_after_close = hold_open_after_close
        self._close_deferred = False
        self.rx_capture = bytearray()

    def open(self) -> None:
        if self._raw is not None:
            raise RuntimeError("serial port is already open")
        if not self.port or self.dtr is not False or self.rts is not False:
            raise RuntimeError("refusing open unless a named port has DTR=False and RTS=False")
        self._raw = self._serial_class(port=None, baudrate=self.baudrate,
                                       timeout=self.timeout, write_timeout=self.write_timeout)
        self._raw.port = self.port
        self._raw.dtr = False
        self._raw.rts = False
        self._raw.open()
        self._close_deferred = False
        if self._raw.dtr is not False or self._raw.rts is not False:
            self._raw.close()
            self._raw = None
            raise RuntimeError("pySerial did not retain DTR/RTS low")
        self._log.event("open", port=self.port, baud=self.baudrate, dtr=False, rts=False)

    def close(self) -> None:
        if self._raw is not None:
            if self._hold_open_after_close:
                # uploader.upload() closes in its finally block. For COMMIT,
                # defer that close so fast self-test/rollback UART records are
                # still read from the same resident session.
                self._close_deferred = True
                self._log.event("close_deferred")
            else:
                self.force_close()

    def force_close(self) -> None:
        if self._raw is not None:
            self._raw.close()
            self._log.event("close")
            self._raw = None
            self._close_deferred = False

    def write(self, data: bytes) -> int:
        if self._raw is None:
            raise RuntimeError("write on closed serial port")
        count = self._raw.write(data)
        self._log.bytes("tx", data[:count])
        if count != len(data):
            raise OSError(f"short serial write: {count}/{len(data)}")
        return count

    def read(self, size: int = 1) -> bytes:
        if self._raw is None:
            raise RuntimeError("read on closed serial port")
        payload = self._raw.read(size)
        self._log.bytes("rx", payload)
        self.rx_capture.extend(payload)
        return payload

    def flush(self) -> None:
        if self._raw is None:
            raise RuntimeError("flush on closed serial port")
        self._raw.flush()

    def reset_input_buffer(self) -> None:
        if self._raw is None:
            raise RuntimeError("input reset on closed serial port")
        self._log.event("reset_input_buffer")
        self._raw.reset_input_buffer()

    @property
    def is_open(self) -> bool:
        return bool(self._raw is not None and self._raw.is_open)


class JsonLines:
    def __init__(self):
        self.buffer = bytearray()
        self.mixed_buffer = bytearray()
        self.records: list[dict[str, Any]] = []
        self._capture_cursor = 0

    def feed(self, data: bytes) -> list[dict[str, Any]]:
        self.buffer.extend(data)
        found: list[dict[str, Any]] = []
        while b"\n" in self.buffer:
            line, _, rest = self.buffer.partition(b"\n")
            self.buffer[:] = rest
            line = line.strip(b"\r\t ")
            if not line:
                continue
            try:
                value = json.loads(line.decode("utf-8"))
                if isinstance(value, dict):
                    found.append(value)
                    self.records.append(value)
            except (UnicodeDecodeError, json.JSONDecodeError):
                self.records.append({"type": "non_json", "line": line.decode("utf-8", "replace")})
        return found

    def feed_mixed(self, data: bytes) -> list[dict[str, Any]]:
        """Parse JSON telemetry interleaved with framed OTA replies.

        The host frame decoder can consume a 128-byte read containing both an
        ACK/NAK and later text bytes. LoggedSerial retains that exact RX stream;
        this parser removes valid binary frames and forwards complete JSON
        lines to feed(), so telemetry after a frame is not lost.
        """
        self.mixed_buffer.extend(data)
        found: list[dict[str, Any]] = []
        while self.mixed_buffer:
            magic_at = self.mixed_buffer.find(protocol.MAGIC)
            json_at = self.mixed_buffer.find(b"{")

            if magic_at == 0:
                if len(self.mixed_buffer) < protocol.HEADER.size:
                    break
                try:
                    magic, version, _kind, length, _sequence, _session = protocol.HEADER.unpack_from(
                        self.mixed_buffer)
                    if magic != protocol.MAGIC or version != protocol.VERSION or length > protocol.MAX_PAYLOAD:
                        raise protocol.ProtocolError("invalid captured frame header")
                except (ValueError, protocol.ProtocolError):
                    del self.mixed_buffer[0]
                    continue
                frame_size = protocol.HEADER.size + length + protocol.CRC.size
                if len(self.mixed_buffer) < frame_size:
                    break
                # Decode for framing/CRC validation, then discard the complete
                # response regardless of CRC; binary details remain in UART log.
                try:
                    protocol.decode(bytes(self.mixed_buffer[:frame_size]))
                except protocol.ProtocolError:
                    pass
                del self.mixed_buffer[:frame_size]
                continue

            if json_at >= 0 and (magic_at < 0 or json_at < magic_at):
                if json_at:
                    del self.mixed_buffer[:json_at]
                newline = self.mixed_buffer.find(b"\n")
                if newline < 0:
                    break
                line = bytes(self.mixed_buffer[:newline + 1])
                del self.mixed_buffer[:newline + 1]
                found.extend(self.feed(line))
                continue

            if magic_at > 0:
                del self.mixed_buffer[:magic_at]
                continue

            # Preserve only a possible split MAGIC token; other bytes are
            # serial prompt/debug noise before the next JSON record.
            keep = len(protocol.MAGIC) - 1
            if len(self.mixed_buffer) > keep:
                del self.mixed_buffer[:-keep]
            break
        return found

    def feed_captured(self, port: LoggedSerial) -> list[dict[str, Any]]:
        """Replay RX bytes already consumed by the binary uploader/decoder."""
        end = len(port.rx_capture)
        if end <= self._capture_cursor:
            return []
        payload = bytes(port.rx_capture[self._capture_cursor:end])
        self._capture_cursor = end
        return self.feed_mixed(payload)

    def read_until(self, port: LoggedSerial, predicate: Callable[[list[dict[str, Any]]], bool],
                   timeout: float) -> None:
        deadline = time.monotonic() + timeout
        self.feed_captured(port)
        if predicate(self.records):
            return
        while time.monotonic() < deadline:
            chunk = port.read(256)
            if chunk:
                self.feed_mixed(chunk)
                self._capture_cursor = len(port.rx_capture)
                if predicate(self.records):
                    return
        raise TimeoutError("timed out waiting for expected JSON telemetry")

    def drain_quiet(self, port: LoggedSerial, quiet_s: float = 0.25, maximum_s: float = 1.0) -> None:
        self.feed_captured(port)
        deadline = time.monotonic() + maximum_s
        last_data = time.monotonic()
        while time.monotonic() < deadline and time.monotonic() - last_data < quiet_s:
            chunk = port.read(256)
            if chunk:
                self.feed_mixed(chunk)
                self._capture_cursor = len(port.rx_capture)
                last_data = time.monotonic()


def open_logged(serial_class, port_name: str, log: RawUartLog) -> LoggedSerial:
    port = LoggedSerial(serial_class, log, port=None, baudrate=BAUD, timeout=0.2, write_timeout=3)
    port.port = port_name
    port.dtr = False
    port.rts = False
    port.open()
    return port


def snapshot_from(records: list[dict[str, Any]], start: int = 0) -> dict[str, Any] | None:
    events = records[start:]
    statuses = [item for item in events if item.get("type") == "status"]
    ota_statuses = [item for item in events if item.get("type") == "ota_status"]
    for status in reversed(statuses):
        request_id = status.get("request_id", 0)
        matching = [item for item in ota_statuses if item.get("request_id", 0) == request_id]
        if matching:
            return {"status": status, "ota_status": matching[-1]}
    return None


def check_snapshot(snapshot: dict[str, Any], expected_mac: str) -> None:
    status = snapshot["status"]
    ota = snapshot["ota_status"]
    if status.get("ready") is not True:
        raise RuntimeError(f"app is not ready: {status.get('failure')}")
    if status.get("mac", "").lower() != expected_mac:
        raise RuntimeError(f"mission MAC mismatch: expected {expected_mac}, got {status.get('mac')}")
    if status.get("board") != "ESP32-2432S028R-ILI9341":
        raise RuntimeError(f"unexpected board identity: {status.get('board')}")
    if ota.get("state_result") != 0:
        raise RuntimeError(f"cannot read running OTA image state: {ota.get('state_result')}")


def check_dual_slot_snapshot(snapshot: dict[str, Any], expected_mac: str,
                             *, allow_bootstrap_state: bool = False) -> None:
    check_snapshot(snapshot, expected_mac)
    ota = snapshot["ota_status"]
    running, selected, inactive = (ota.get("running_offset"), ota.get("selected_offset"), ota.get("inactive_offset"))
    if ota.get("slot_bytes") != SLOT_BYTES:
        raise RuntimeError(f"inactive slot size is not 0x{SLOT_BYTES:x}: {ota.get('slot_bytes')}")
    if {running, inactive} != {APP0_OFFSET, APP1_OFFSET}:
        raise RuntimeError(f"dual OTA offsets do not match the reviewed layout: running={running}, inactive={inactive}")
    if selected != running:
        raise RuntimeError(f"boot selection is not the running slot: selected={selected}, running={running}")
    image_state = ota.get("image_state")
    bootstrap_states = {-1, 0xFFFFFFFF}
    if image_state != IMAGE_VALID and not (allow_bootstrap_state and image_state in bootstrap_states):
        expected = "2 or the pinned bootstrap UNDEFINED state" if allow_bootstrap_state else "2"
        raise RuntimeError(f"running app image state is not {expected}: {image_state}")


def assert_selection_unchanged(before: dict[str, Any], after: dict[str, Any], expected_mac: str) -> None:
    # A pinned boot_app0 seed can legitimately report ESP_OTA_IMG_UNDEFINED
    # before the first OTA commit. Non-commit probes must preserve that exact
    # state; they must not silently promote or otherwise mutate selection.
    check_dual_slot_snapshot(after, expected_mac, allow_bootstrap_state=True)
    fields = ("running_offset", "selected_offset", "inactive_offset", "slot_bytes", "image_state")
    old = before["ota_status"]
    new = after["ota_status"]
    if any(old.get(field) != new.get(field) for field in fields):
        raise RuntimeError(f"OTA selection/state changed unexpectedly: before={old}, after={new}")


def package_info(package: Path, expected_mac: str, fault: bool) -> dict[str, Any]:
    manifest, image, source, tree, dirty = uploader.checked_package(
        package, allow_dirty=True, allow_qualification_fault=fault)
    if uploader.normalize_mac(manifest["target_mac"]) != expected_mac:
        raise ValueError(f"package MAC {manifest['target_mac']} does not match {expected_mac}")
    if manifest.get("qualification_fault") is not fault:
        raise ValueError(f"package qualification_fault must be {fault}")
    return {"path": str(package.resolve()), "manifest": manifest, "image": image,
            "source_commit": source, "source_tree_sha256": tree, "source_dirty": dirty,
            "image_sha256": hashlib.sha256(image).hexdigest(), "image_bytes": len(image)}


def uploader_upload(serial_module, serial_class, port_name: str, info: dict[str, Any],
                    expected_mac: str, log: RawUartLog, *, commit: bool,
                    confirm: bool, allow_fault: bool,
                    retain_port: bool = False) -> tuple[str, LoggedSerial | None]:
    stdout = io.StringIO()
    stderr = io.StringIO()

    created: list[LoggedSerial] = []

    def factory(**kwargs: Any) -> LoggedSerial:
        port = LoggedSerial(serial_class, log, hold_open_after_close=retain_port, **kwargs)
        created.append(port)
        return port

    original = serial_module.Serial
    serial_module.Serial = factory
    try:
        with redirect_stdout(stdout), redirect_stderr(stderr):
            uploader.upload(port_name, Path(info["path"]), expected_mac,
                            commit=commit,
                            confirm_commit=(lambda *_args: confirm) if commit else None,
                            allow_dirty=True,
                            allow_qualification_fault=allow_fault)
    except Exception:
        for port in created:
            port.force_close()
        raise
    finally:
        serial_module.Serial = original
    if retain_port and len(created) != 1:
        for port in created:
            port.force_close()
        raise RuntimeError(f"expected one retained uploader port, got {len(created)}")
    retained = created[-1] if retain_port else None
    return stdout.getvalue() + stderr.getvalue(), retained


def new_receiver_session(port: LoggedSerial, reader: JsonLines, package: dict[str, Any],
                         expected_mac: str) -> tuple[Frame, Decoder, dict[str, Any]]:
    reader.drain_quiet(port)
    decoder = Decoder()
    hello = uploader.request_hello(port, decoder, timeout=10.0)
    # read_frame can consume a larger chunk than the HELLO frame itself. Parse
    # any telemetry coalesced after it before the binary decoder's read bytes
    # are otherwise forgotten.
    reader.feed_captured(port)
    if len(hello.payload) != HELLO.size:
        raise protocol.ProtocolError("HELLO has invalid payload length")
    mac_raw, board_raw, running_source, slot_capacity, slot_offset, running_tree = HELLO.unpack(hello.payload)
    mac = ":".join(f"{byte:02x}" for byte in mac_raw)
    board = board_raw.split(b"\0", 1)[0].decode("ascii", "strict")
    if mac != expected_mac:
        raise RuntimeError(f"HELLO MAC mismatch: expected {expected_mac}, got {mac}")
    if board != uploader.EXPECTED_BOARD:
        raise RuntimeError(f"HELLO board mismatch: {board}")
    if slot_capacity != SLOT_BYTES or slot_offset not in (APP0_OFFSET, APP1_OFFSET):
        raise RuntimeError(f"HELLO inactive slot is outside expected layout: {slot_offset:#x}/{slot_capacity:#x}")
    if len(package["image"]) > slot_capacity:
        raise RuntimeError("package image exceeds inactive slot capacity")
    hello_data = {"mac": mac, "board": board, "running_source_commit": running_source.hex(),
                  "slot_capacity": slot_capacity, "inactive_offset": slot_offset,
                  "running_source_tree_sha256": running_tree.hex(), "session": hello.session}
    start = next(upload_frames(package["image"], mac, package["source_commit"], hello.session,
                               source_tree_sha256=package["source_tree_sha256"],
                               source_dirty=package["source_dirty"]))
    return start, decoder, hello_data


def expect_nak(port: LoggedSerial, decoder: Decoder, sequence: int, session: int,
               expected_reason: int, timeout: float) -> dict[str, Any]:
    frame = uploader.read_frame(port, decoder, timeout)
    if frame.kind != Kind.NAK or frame.session != session:
        raise RuntimeError(f"expected NAK for session {session}, received kind={frame.kind} session={frame.session}")
    response_sequence, reason = ACK.unpack(frame.payload)
    if response_sequence != sequence or reason != expected_reason:
        raise RuntimeError(f"unexpected NAK sequence/reason {response_sequence}/{reason}; expected {sequence}/{expected_reason}")
    return {"kind": "NAK", "sequence": response_sequence, "reason": reason}


def wait_ota_session_event(port: LoggedSerial, reader: JsonLines, state: str, timeout: float = 4.0) -> dict[str, Any]:
    reader.read_until(port, lambda records: any(
        r.get("type") == "ota_session" and r.get("state") == state for r in records), timeout)
    return next(r for r in reversed(reader.records)
                if r.get("type") == "ota_session" and r.get("state") == state)


def open_status_port(serial_class, port_name: str, log: RawUartLog) -> tuple[LoggedSerial, JsonLines]:
    port = open_logged(serial_class, port_name, log)
    return port, JsonLines()


def read_status(port: LoggedSerial, reader: JsonLines, timeout: float = 4.0) -> dict[str, Any]:
    reader.drain_quiet(port)
    start = len(reader.records)
    port.write(b"status\n")
    port.flush()
    reader.read_until(port, lambda records: snapshot_from(records, start) is not None, timeout)
    snapshot = snapshot_from(reader.records, start)
    if snapshot is None:
        raise RuntimeError("status response omitted status/ota_status pair")
    return snapshot


def wait_status(port: LoggedSerial, reader: JsonLines,
                predicate: Callable[[dict[str, Any]], bool], timeout: float) -> dict[str, Any]:
    deadline = time.monotonic() + timeout
    last_error = "no status response"
    while time.monotonic() < deadline:
        try:
            snapshot = read_status(port, reader, timeout=min(3.0, max(0.5, deadline - time.monotonic())))
            if predicate(snapshot):
                return snapshot
            last_error = f"status not yet at expected state: {snapshot}"
        except TimeoutError as error:
            last_error = str(error)
        time.sleep(0.2)
    raise TimeoutError(last_error)


def prepare_physical(args: argparse.Namespace, serial_class, receipt: Receipt,
                     good: dict[str, Any], fault: dict[str, Any] | None) -> dict[str, Any]:
    def action(log: RawUartLog) -> dict[str, Any]:
        port, reader = open_status_port(serial_class, args.port, log)
        try:
            snapshot = read_status(port, reader, 8.0)
            check_dual_slot_snapshot(snapshot, args.expected_mac, allow_bootstrap_state=True)
            return {"snapshot": snapshot}
        finally:
            port.close()
    result = receipt.case("preflight", action)
    initial = result["snapshot"]
    receipt.data["initial_snapshot"] = initial
    receipt.data["baseline_good_package"] = {k: good[k] for k in
        ("path", "source_commit", "source_tree_sha256", "source_dirty", "image_sha256", "image_bytes")}
    if fault:
        receipt.data["fault_package"] = {k: fault[k] for k in
            ("path", "source_commit", "source_tree_sha256", "source_dirty", "image_sha256", "image_bytes")}
    receipt.save()
    return initial


def binary_rejection_case(serial_class, args: argparse.Namespace, package: dict[str, Any],
                          receipt: Receipt, *, timeout_case: bool) -> dict[str, Any]:
    name = "interrupted-timeout" if timeout_case else "bad-crc"

    def action(log: RawUartLog) -> dict[str, Any]:
        port = open_logged(serial_class, args.port, log)
        reader = JsonLines()
        try:
            start, decoder, hello = new_receiver_session(port, reader, package, args.expected_mac)
            if timeout_case:
                port.write(encode(start))
                port.flush()
                uploader.expect_ack(port, decoder, start, uploader.STATUS_ACCEPTED, timeout=5.0)
                began = time.monotonic()
                nak = expect_nak(port, decoder, start.sequence + 1, start.session,
                                 TIMEOUT_NAK, timeout=12.5)
                elapsed = time.monotonic() - began
                if elapsed > 12.5:
                    raise TimeoutError(f"receiver timeout exceeded bound: {elapsed:.3f}s")
                reader.feed_captured(port)
                terminal = wait_ota_session_event(port, reader, "error", timeout=4.0)
            else:
                damaged = bytearray(encode(start))
                damaged[-1] ^= 1
                port.write(bytes(damaged))
                port.flush()
                nak = expect_nak(port, decoder, start.sequence, start.session,
                                 BAD_CRC_NAK, timeout=5.0)
                elapsed = 0.0
                reader.feed_captured(port)
                terminal = wait_ota_session_event(port, reader, "error", timeout=4.0)
            snapshot = read_status(port, reader, timeout=5.0)
            assert_selection_unchanged(receipt.data["initial_snapshot"], snapshot, args.expected_mac)
            return {"hello": hello, "nak": nak, "wait_s": round(elapsed, 3),
                    "terminal": terminal, "snapshot_after": snapshot}
        finally:
            port.close()
    return receipt.case(name, action)


def stage_abort_case(serial_module, serial_class, args: argparse.Namespace, good: dict[str, Any],
                     receipt: Receipt) -> dict[str, Any]:
    # Keep uploader traffic and the post-abort status in a single raw log.
    def combined(log: RawUartLog) -> dict[str, Any]:
        output, _ = uploader_upload(serial_module, serial_class, args.port, good,
                                    args.expected_mac, log, commit=True,
                                    confirm=False, allow_fault=False)
        log.event("uploader_output", text=output)
        port = open_logged(serial_class, args.port, log)
        reader = JsonLines()
        try:
            snapshot = read_status(port, reader, timeout=8.0)
        finally:
            port.close()
        assert_selection_unchanged(receipt.data["initial_snapshot"], snapshot, args.expected_mac)
        return {"uploader_output": output, "snapshot_after": snapshot}

    return receipt.case("stage-abort", combined)


def commit_package_case(serial_module, serial_class, args: argparse.Namespace,
                        package: dict[str, Any], receipt: Receipt, *, fault: bool,
                        case_name: str | None = None) -> dict[str, Any]:
    name = case_name or ("fault-rollback" if fault else "commit-valid")
    before = receipt.data["last_valid_snapshot"]
    before_ota = before["ota_status"]
    if fault:
        expected_running = before_ota["running_offset"]
        expected_inactive = before_ota["inactive_offset"]
    else:
        expected_running = before_ota["inactive_offset"]
        expected_inactive = before_ota["running_offset"]

    def action(log: RawUartLog) -> dict[str, Any]:
        output, port = uploader_upload(serial_module, serial_class, args.port, package,
                                       args.expected_mac, log, commit=True,
                                       confirm=True, allow_fault=fault,
                                       retain_port=True)
        if port is None:
            raise RuntimeError("uploader did not return the retained resident serial port")
        log.event("uploader_output", text=output)
        # The uploader's close was deferred. Replay UART bytes read while it
        # awaited the COMMIT ACK before waiting for quick app self-test output.
        reader = JsonLines()
        try:
            reader.feed_captured(port)
            if fault:
                reader.read_until(port, lambda records: any(
                    r.get("type") == "ota_self_test" and r.get("pass") is False
                    and "deliberate first-boot rejection" in r.get("reason", "")
                    for r in records), timeout=20.0)
                fault_event = next(r for r in reversed(reader.records)
                                   if r.get("type") == "ota_self_test" and r.get("pass") is False)
                fault_status = next((r for r in reversed(reader.records)
                                     if r.get("type") == "ota_status"
                                     and r.get("qualification_reject") is True), None)
                if fault_status is None:
                    raise RuntimeError("fault image did not report qualification_reject=true before rollback")
                if fault_status.get("source_commit") != package["source_commit"]:
                    raise RuntimeError("rollback test booted a different fault package source")
                snapshot = wait_status(port, reader, lambda value:
                    value["status"].get("ready") is True and
                    value["ota_status"].get("running_offset") == expected_running and
                    value["ota_status"].get("image_state") == IMAGE_VALID,
                    timeout=25.0)
                ota = snapshot["ota_status"]
                if ota.get("source_commit") != before_ota.get("source_commit"):
                    raise RuntimeError("rollback did not return to the previously qualified source commit")
                if ota.get("source_tree_sha256") != before_ota.get("source_tree_sha256"):
                    raise RuntimeError("rollback did not return to the previously qualified source tree")
                if ota.get("selected_offset") != expected_running or ota.get("inactive_offset") != expected_inactive:
                    raise RuntimeError("rollback slot offsets do not match the pre-fault selection")
                if ota.get("qualification_reject") is not False:
                    raise RuntimeError("post-rollback app still reports qualification_reject")
                return {"uploader_output": output, "fault_status": fault_status,
                        "fault_reject_event": fault_event,
                        "snapshot_after": snapshot}

            # Both the normal pending-verify app and its self-test event must
            # arrive before it is considered qualified.
            reader.read_until(port, lambda records: any(
                r.get("type") == "ota_self_test" and r.get("pass") is True for r in records), timeout=20.0)
            self_test = next(r for r in reversed(reader.records)
                             if r.get("type") == "ota_self_test" and r.get("pass") is True)
            snapshot = wait_status(port, reader, lambda value:
                value["status"].get("ready") is True and
                value["ota_status"].get("source_commit") == package["source_commit"] and
                value["ota_status"].get("source_tree_sha256") == package["source_tree_sha256"] and
                value["ota_status"].get("running_offset") == expected_running and
                value["ota_status"].get("image_state") == IMAGE_VALID,
                timeout=20.0)
            ota = snapshot["ota_status"]
            if ota.get("selected_offset") != expected_running or ota.get("inactive_offset") != expected_inactive:
                raise RuntimeError("committed app did not occupy the previous inactive slot")
            if ota.get("qualification_reject") is not False:
                raise RuntimeError("normal candidate reports qualification_reject")
            return {"uploader_output": output, "self_test_event": self_test,
                    "snapshot_after": snapshot}
        finally:
            port.force_close()

    return receipt.case(name, action)


def run(args: argparse.Namespace) -> int:
    if not args.physical:
        raise ValueError("no port access without --physical; root review and deliberate invocation are required")
    if args.suite == "full" and not args.commit_full:
        raise ValueError("full suite requires --commit-full because it selects two OTA images")
    if args.suite == "full" and not args.allow_qualification_fault:
        raise ValueError("full suite requires explicit --allow-qualification-fault")
    if args.suite == "full" and not args.fault_package:
        raise ValueError("full suite requires --fault-package")

    expected_mac = uploader.normalize_mac(args.expected_mac)
    args.expected_mac = expected_mac
    good = package_info(args.package, expected_mac, fault=False)
    fault = package_info(args.fault_package, expected_mac, fault=True) if args.fault_package else None
    receipt = Receipt(args.out_dir, args)
    receipt.data["good_package"] = {k: good[k] for k in
        ("path", "source_commit", "source_tree_sha256", "source_dirty", "image_sha256", "image_bytes")}
    if fault:
        receipt.data["fault_package"] = {k: fault[k] for k in
            ("path", "source_commit", "source_tree_sha256", "source_dirty", "image_sha256", "image_bytes")}
    receipt.save()

    try:
        import serial
    except ImportError as error:
        raise RuntimeError("pyserial is required for physical qualification") from error
    serial_class = serial.Serial
    try:
        initial = prepare_physical(args, serial_class, receipt, good, fault)
        receipt.data["last_valid_snapshot"] = initial
        receipt.save()
        for is_timeout in (False, True):
            binary_rejection_case(serial_class, args, good, receipt, timeout_case=is_timeout)
        stage_abort_case(serial, serial_class, args, good, receipt)
        # Refresh known-good state after all non-commit cases.
        receipt.data["last_valid_snapshot"] = receipt.data["cases"][-1]["snapshot_after"]
        receipt.save()
        if args.suite == "full":
            committed = commit_package_case(serial, serial_class, args, good, receipt, fault=False)
            receipt.data["last_valid_snapshot"] = committed["snapshot_after"]
            receipt.save()
            assert fault is not None
            rolled_back = commit_package_case(serial, serial_class, args, fault, receipt, fault=True)
            receipt.data["last_valid_snapshot"] = rolled_back["snapshot_after"]
            receipt.save()
            final = commit_package_case(serial, serial_class, args, good, receipt,
                                        fault=False, case_name="commit-valid-final")
            receipt.data["last_valid_snapshot"] = final["snapshot_after"]
            receipt.save()
        receipt.data["outcome"] = "PASS"
        receipt.data["finished_utc"] = datetime.now(timezone.utc).isoformat()
        receipt.save()
        print(f"PASS: {args.suite} serial OTA qualification; receipt {receipt.output / 'receipt.json'}")
        return 0
    except Exception as error:
        receipt.data["outcome"] = "FAIL"
        receipt.data["failure"] = f"{type(error).__name__}: {error}"
        receipt.data["finished_utc"] = datetime.now(timezone.utc).isoformat()
        receipt.save()
        raise


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--physical", action="store_true",
                        help="explicitly authorize resident serial communication; never uses ROM flashing")
    parser.add_argument("--suite", choices=("smoke", "full"), default="smoke")
    parser.add_argument("--port", help="already-running resident app serial port, e.g. COM28")
    parser.add_argument("--expected-mac", help="mission board MAC; must match status, HELLO and packages")
    parser.add_argument("--package", type=Path, help="reviewed good app-only OTA package")
    parser.add_argument("--fault-package", type=Path, help="explicit qualification-fault app-only package (full suite)")
    parser.add_argument("--out-dir", type=Path, help="new, non-existing directory for UART logs and receipt")
    parser.add_argument("--commit-full", action="store_true",
                        help="allow the full suite to select the good app and then the fault-test app")
    parser.add_argument("--allow-qualification-fault", action="store_true",
                        help="explicitly allow the rollback-reject package in full suite")
    args = parser.parse_args()
    if not args.physical:
        parser.error("refusing all serial access unless --physical is explicitly supplied")
    for name in ("port", "expected_mac", "package", "out_dir"):
        if getattr(args, name) is None:
            parser.error(f"--{name.replace('_', '-')} is required")
    if args.suite == "full" and not args.fault_package:
        parser.error("--fault-package is required for --suite full")
    try:
        return run(args)
    except Exception as error:
        print(f"QUALIFICATION FAILED: {type(error).__name__}: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
