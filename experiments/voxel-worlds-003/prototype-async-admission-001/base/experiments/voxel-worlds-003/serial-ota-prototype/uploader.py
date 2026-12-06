"""Host uploader for the compile-gated CYD resident serial OTA candidate.

The default firmware does not expose this receiver, and no physical board has
been qualified. It opens no port until the package and expected MAC are checked
locally. COMMIT is opt-in; stage-only is the default.
"""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import re
import sys
import time
ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "tools"))
from source_tree_fingerprint import source_tree_sha256

from protocol import ACK, HELLO, Kind, Decoder, Frame, ProtocolError, encode, upload_frames

EXPECTED_BOARD = "ESP32-2432S028R"
APP_OFFSET = 0x10000
OTA_PACKAGE_TYPE = "resident-serial-ota-app-only"
STATUS_ACCEPTED = 0
STATUS_VERIFIED = 1
STATUS_COMMIT_SELECTED = 2
STATUS_ABORTED = 3


def normalize_mac(value: str) -> str:
    compact = value.replace(":", "").replace("-", "").lower()
    if not re.fullmatch(r"[0-9a-f]{12}", compact):
        raise ValueError("expected MAC must be 12 hexadecimal digits")
    return ":".join(compact[i:i + 2] for i in range(0, 12, 2))


def checked_package(package: Path, allow_dirty: bool = False,
                    current_tree_sha256: str | None = None,
                    allow_qualification_fault: bool = False) -> tuple[dict, bytes, str, str, bool]:
    manifest_path = package / "manifest.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    if type(manifest.get("schema")) is not int or manifest["schema"] != 1:
        raise ValueError("unsupported serial OTA package schema")
    if manifest.get("package_type") != OTA_PACKAGE_TYPE:
        raise ValueError("resident OTA uploader accepts only an app-only package; full-system migration bundles are rejected")
    installation_images = manifest.get("installation_images")
    if not isinstance(installation_images, list) or len(installation_images) != 1:
        raise ValueError("resident OTA package must contain exactly one app-only installation image")
    image_record = installation_images[0]
    if image_record != {"offset": APP_OFFSET, "file": "firmware/firmware.bin"}:
        raise ValueError("resident OTA package must contain only firmware/firmware.bin at 0x10000")
    files = manifest.get("files")
    if not isinstance(files, dict) or set(files) != {"firmware/firmware.bin"}:
        raise ValueError("resident OTA package manifest must describe only its app image")
    qualification_fault = manifest.get("qualification_fault")
    if type(qualification_fault) is not bool:
        raise ValueError("app-only package must explicitly record qualification_fault")
    if qualification_fault and not allow_qualification_fault:
        raise ValueError("rollback-reject test image requires --allow-qualification-fault")
    if not isinstance(manifest.get("hardware"), dict) or manifest["hardware"].get("board") != EXPECTED_BOARD:
        raise ValueError("package targets a different board")
    if manifest["hardware"].get("flash_bytes") != 4194304 or manifest["hardware"].get("requires_psram") is not False:
        raise ValueError("package does not match the 4 MiB classic CYD profile")
    if manifest.get("ota_slot_bytes") != 0x180000:
        raise ValueError("app-only package does not declare the 1.5 MiB OTA slot capacity")
    normalize_mac(manifest.get("target_mac", ""))
    source_dirty = manifest.get("source_dirty")
    if not isinstance(source_dirty, bool):
        raise ValueError("package must record source_dirty as a boolean")
    if source_dirty and not allow_dirty:
        raise ValueError("package is from a dirty source tree; pass --allow-dirty for an explicit development upload")
    source = manifest.get("source_commit", "")
    if not re.fullmatch(r"[0-9a-fA-F]{40}", source):
        raise ValueError("manifest lacks a full 40-character source commit")
    source_tree = manifest.get("source_tree_sha256", "")
    if not re.fullmatch(r"[0-9a-fA-F]{64}", source_tree):
        raise ValueError("manifest lacks a full source-tree SHA-256")
    current_tree = current_tree_sha256 or source_tree_sha256(ROOT)
    if source_tree.lower() != current_tree.lower():
        raise ValueError("package source-tree SHA-256 is stale for this checkout; rebuild and package the current source")
    image_path = package / Path(image_record["file"])
    image = image_path.read_bytes()
    record = files["firmware/firmware.bin"]
    if (not isinstance(record, dict) or type(record.get("bytes")) is not int or
            not re.fullmatch(r"[0-9a-fA-F]{64}", record.get("sha256", "")) or
            len(image) != record["bytes"]):
        raise ValueError("app image size disagrees with package manifest")
    digest = hashlib.sha256(image).hexdigest()
    if digest != record.get("sha256"):
        raise ValueError("app image SHA-256 disagrees with package manifest")
    if len(image) < 4 or image[0] != 0xE9:
        raise ValueError("app image does not have ESP image magic")
    source_state = "dirty" if source_dirty else "clean"
    marker = (b"VISIONS_BUILD:" + source[:12].encode("ascii") + b":" +
              source_state.encode("ascii") + b":" + source_tree.lower().encode("ascii"))
    if marker not in image:
        raise ValueError("app image source/tree marker disagrees with package manifest")
    return manifest, image, source.lower(), source_tree.lower(), source_dirty


def read_frame(port, decoder: Decoder, timeout: float) -> Frame:
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        # ACK/NAK is only 25 bytes. Reading 128 with a timed serial port adds
        # a complete timeout to every chunk after the short reply arrives.
        # One byte blocks only until data arrives; Decoder assembles the frame.
        chunk = port.read(1)
        if chunk:
            for frame in decoder.feed(chunk):
                return frame
    raise TimeoutError("timed out waiting for a framed receiver response")


def expect_ack(port, decoder: Decoder, frame: Frame, expected_status: int, timeout: float = 5.0) -> None:
    response = read_frame(port, decoder, timeout)
    if response.session != frame.session or response.sequence != frame.sequence:
        raise ProtocolError("receiver response does not match the sent session/sequence")
    if response.kind == Kind.NAK:
        _, reason = ACK.unpack(response.payload)
        raise ProtocolError(f"receiver rejected sequence {frame.sequence} (error {reason})")
    if response.kind != Kind.ACK:
        raise ProtocolError(f"expected ACK, received frame kind {response.kind}")
    sequence, status = ACK.unpack(response.payload)
    if sequence != frame.sequence or status != expected_status:
        raise ProtocolError(f"unexpected ACK for sequence {sequence}, status {status}")


def request_hello(port, decoder: Decoder, timeout: float = 10.0) -> Frame:
    port.reset_input_buffer()
    port.write(b"upload 1\n")
    port.flush()
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        chunk = port.read(128)
        if not chunk:
            continue
        for frame in decoder.feed(chunk):
            if frame.kind == Kind.HELLO:
                if len(frame.payload) != HELLO.size:
                    raise ProtocolError("HELLO payload has the wrong size")
                return frame
    raise TimeoutError("no serial OTA HELLO; this app may not include the experimental receiver")


def upload(port_name: str, package: Path, expected_mac: str, commit: bool = False,
           confirm_commit=None, allow_dirty: bool = False,
           allow_qualification_fault: bool = False) -> None:
    manifest, image, source, source_tree, source_dirty = checked_package(
        package, allow_dirty, allow_qualification_fault=allow_qualification_fault)
    if source_dirty and not (allow_dirty and commit):
        raise ValueError("dirty development images require both --allow-dirty and explicit --commit")
    expected_mac = normalize_mac(expected_mac)
    if normalize_mac(manifest.get("target_mac", "")) != expected_mac:
        raise ValueError("app-only package is pinned to a different mission MAC")

    try:
        import serial
    except ImportError as error:
        raise RuntimeError("pyserial is required for serial upload") from error

    # Set modem lines before opening so the uploader does not request DTR/RTS
    # reset transitions. The resident receiver should already be running.
    port = serial.Serial(port=None, baudrate=115200, timeout=0.2, write_timeout=3)
    port.port = port_name
    port.dtr = False
    port.rts = False
    port.open()
    try:
        decoder = Decoder()
        hello_frame = request_hello(port, decoder)
        mac, board_raw, running_source_raw, slot_capacity, slot_offset, running_tree_raw = HELLO.unpack(hello_frame.payload)
        observed_mac = ":".join(f"{byte:02x}" for byte in mac)
        board = board_raw.split(b"\0", 1)[0].decode("ascii", errors="strict")
        running_source = running_source_raw.hex()
        running_tree = running_tree_raw.hex()
        if observed_mac != expected_mac:
            raise ProtocolError(f"mission MAC mismatch: expected {expected_mac}, got {observed_mac}")
        if board != EXPECTED_BOARD:
            raise ProtocolError(f"receiver board mismatch: {board}")
        if not slot_capacity or len(image) > slot_capacity:
            raise ProtocolError(f"image size {len(image)} exceeds inactive slot capacity {slot_capacity}")
        print(f"Receiver: {board}, MAC {observed_mac}, running {running_source[:12]} tree {running_tree[:12]}, "
              f"inactive slot 0x{slot_offset:06x} ({slot_capacity} bytes)")
        print(f"Package: source {source[:12]}, image {len(image)} bytes, "
              f"SHA-256 {hashlib.sha256(image).hexdigest()}, tree {source_tree}, "
              f"state {'dirty' if source_dirty else 'clean'}")

        frames = list(upload_frames(image, observed_mac, source, hello_frame.session,
                                    source_tree_sha256=source_tree, source_dirty=source_dirty))
        transferred = 0
        for frame in frames:
            status = STATUS_VERIFIED if frame.kind == Kind.END else STATUS_ACCEPTED
            port.write(encode(frame))
            port.flush()
            expect_ack(port, decoder, frame, status)
            if frame.kind == Kind.DATA:
                transferred += len(frame.payload) - 4
                if frame.sequence % 64 == 0 or transferred == len(image):
                    print(f"Transferred {transferred}/{len(image)} bytes")

        print("Image SHA and ESP image validation passed. Current app remains active until COMMIT.")
        if not commit:
            abort_frame = Frame(Kind.ABORT, frames[-1].sequence + 1, hello_frame.session, b"")
            port.write(encode(abort_frame))
            port.flush()
            expect_ack(port, decoder, abort_frame, STATUS_ABORTED)
            print("Verified image staged then aborted; old app remains selected for boot.")
            return
        print(f"Commit target MAC {observed_mac}; app SHA-256 {hashlib.sha256(image).hexdigest()}; "
              f"source tree {source_tree}; state {'dirty' if source_dirty else 'clean'}.")
        if confirm_commit is None or not confirm_commit(board, observed_mac, source, len(image)):
            abort_frame = Frame(Kind.ABORT, frames[-1].sequence + 1, hello_frame.session, b"")
            port.write(encode(abort_frame))
            port.flush()
            expect_ack(port, decoder, abort_frame, STATUS_ABORTED)
            print("Commit declined; staged image aborted and old app remains selected for boot.")
            return
        commit_frame = Frame(Kind.COMMIT, frames[-1].sequence + 1, hello_frame.session, b"")
        port.write(encode(commit_frame))
        port.flush()
        expect_ack(port, decoder, commit_frame, STATUS_COMMIT_SELECTED)
        print("Receiver selected the verified image. It may now restart in software.")
    finally:
        port.close()


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--package", type=Path, required=True, help="checked package folder containing manifest.json")
    parser.add_argument("--port", required=True, help="USB-UART port, for example COM28")
    parser.add_argument("--expected-mac", help="mission CYD MAC; prompted if omitted")
    parser.add_argument("--commit", action="store_true",
                        help="after full verification, ask for typed confirmation before selecting the inactive slot and restarting; default is stage-only")
    parser.add_argument("--allow-dirty", action="store_true",
                        help="developer-only: accept a dirty source package; requires --commit and still verifies the embedded tree marker, app SHA and expected MAC")
    parser.add_argument("--allow-qualification-fault", action="store_true",
                        help="test-only: permit a deliberately unhealthy rollback-reject image; use only in the controlled rollback qualification procedure")
    args = parser.parse_args()
    try:
        expected_mac = args.expected_mac or input("Type the expected mission CYD MAC: ").strip()
        def confirm_commit(board: str, mac: str, source: str, size: int) -> bool:
            print("\nThe device has not selected the staged image. COMMIT will select it and restart.")
            print("ESP-IDF bootloader rollback is enabled in this candidate, but physical rollback has not been qualified.")
            print(f"Board {board}, MAC {mac}, image {size} bytes, source {source}.")
            return input("Type COMMIT to activate this image: ").strip() == "COMMIT"
        upload(args.port, args.package, expected_mac, args.commit,
               confirm_commit if args.commit else None, args.allow_dirty,
               args.allow_qualification_fault)
        return 0
    except (OSError, ValueError, ProtocolError, TimeoutError, RuntimeError) as error:
        print(f"ERROR: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
