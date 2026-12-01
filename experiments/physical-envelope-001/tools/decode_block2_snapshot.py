"""Decode one retained SNAPBLOCK2 capture without opening a serial port.

The source is a receipt plus serial-rx.bin from capture.py. Output is explicitly
named <scene>-block2-t<tick>.{rgb565le,png,json}. This is controller readback data,
not a camera image or a display-cadence measurement. Synthetic test receipts
remain explicitly identified as synthetic in the output metadata.
"""

import argparse
import hashlib
import io
import json
from pathlib import Path
import re

from PIL import Image


EFFECTS = frozenset(("ice", "mercury", "lava"))
EXPECTED_CONTEXT = {
    "width": "320", "height": "240", "format": "rgb565",
    "source": "lcd-gram", "quality": "block2",
}


def _fields(cells):
    result = {}
    for cell in cells:
        if "=" not in cell:
            raise ValueError("Malformed snapshot metadata field")
        key, value = cell.split("=", 1)
        if not key or key in result:
            raise ValueError("Empty or duplicate snapshot metadata field")
        result[key] = value
    return result


def _hash(value, digits, label):
    if not isinstance(value, str) or not re.fullmatch(r"[0-9a-fA-F]{" + str(digits) + r"}", value):
        raise ValueError("Invalid " + label)
    return value.lower()


def _command(receipt):
    commands, completed = receipt.get("commands"), receipt.get("completed")
    if (receipt.get("status") != "complete" or not isinstance(commands, list)
            or not commands or any(not isinstance(c, str) or not c.split() for c in commands)
            or commands != completed):
        raise ValueError("Capture is incomplete or completed commands differ from requested commands")
    snapshots = [c for c in commands if c.split()[0].upper() in {"SNAP", "SNAPBLOCK2"}]
    if len(snapshots) != 1 or snapshots[0].split()[0].upper() != "SNAPBLOCK2":
        raise ValueError("Need exactly one SNAPBLOCK2 command and no canonical SNAP command")
    command = snapshots[0]
    args = command.split()
    if len(args) not in (2, 3) or args[1] not in EFFECTS:
        raise ValueError("SNAPBLOCK2 requires canonical ice, mercury, or lava")
    if len(args) == 3 and not re.fullmatch(r"[0-9]+", args[2]):
        raise ValueError("Snapshot tick must be uint32")
    tick = int(args[2]) if len(args) == 3 else 17
    if not 0 <= tick <= 0xffffffff:
        raise ValueError("Snapshot tick must be uint32")
    return command, args[1], tick


def _fnv(data):
    value = 2166136261
    for byte in data:
        value = ((value ^ byte) * 16777619) & 0xffffffff
    return value


def read_capture(path):
    """Validate the complete retained capture before creating any output."""
    path = Path(path)
    receipt_bytes = (path / "receipt.json").read_bytes()
    receipt = json.loads(receipt_bytes)
    if not isinstance(receipt, dict):
        raise ValueError("Receipt must be a JSON object")
    command, effect, tick = _command(receipt)
    firmware_hash = _hash(receipt.get("firmware_sha256"), 64, "firmware SHA-256")
    expected_raw_hash = _hash(receipt.get("serial_rx_sha256"), 64, "serial SHA-256")
    raw = (path / "serial-rx.bin").read_bytes()
    raw_hash = hashlib.sha256(raw).hexdigest()
    if raw_hash != expected_raw_hash:
        raise ValueError("Serial bytes differ from the receipt SHA-256")
    try:
        lines = raw.decode("ascii", errors="strict").splitlines()
    except UnicodeDecodeError as exc:
        raise ValueError("Serial snapshot is not ASCII") from exc

    for key, prefix in (("identity", "IDENTITY,"), ("provenance", "PROVENANCE,")):
        value = receipt.get(key)
        if not isinstance(value, str) or not value.startswith(prefix):
            raise ValueError("Missing receipt " + key)
        _fields(value.split(",")[1:])
        observed = [line for line in lines if line.startswith(prefix)]
        if not observed or any(line != value for line in observed):
            raise ValueError("Receipt " + key + " differs from retained serial identities")

    state = "before"
    context = result = None
    pixels = bytearray()
    row_count = 0
    for line in lines:
        if line.startswith("ERROR") or "Guru Meditation" in line:
            raise ValueError("Serial capture contains a reported failure")
        if line.startswith("BEGIN,SNAPBLOCK2,"):
            if state != "before":
                raise ValueError("Repeated or nested snapshot block")
            context = _fields(line.split(",")[2:])
            if (context.get("scene") != effect or context.get("frame") != str(tick)
                    or any(context.get(k) != v for k, v in EXPECTED_CONTEXT.items())):
                raise ValueError("Snapshot context differs from command or BLOCK2 mode")
            state = "rows"
        elif line.startswith("LCDROW,"):
            if state != "rows":
                raise ValueError("LCD row outside the snapshot row block")
            cells = line.split(",")
            if (len(cells) != 3 or cells[1] != str(row_count) or row_count >= 240
                    or not re.fullmatch(r"[0-9a-fA-F]{1280}", cells[2])):
                raise ValueError("Duplicate, missing, out-of-order, or malformed LCD row")
            for offset in range(0, 1280, 4):
                value = int(cells[2][offset:offset + 4], 16)
                pixels.extend((value & 255, value >> 8))
            row_count += 1
        elif line.startswith("SNAPBLOCK2_RESULT,"):
            if state != "rows" or row_count != 240:
                raise ValueError("Snapshot result before complete row coverage or duplicate result")
            cells = line.split(",")
            if len(cells) < 3 or cells[1] != "PASS":
                raise ValueError("Snapshot result did not pass")
            result = _fields(cells[2:])
            if result.get("rows") != "240" or result.get("pixels") != "76800":
                raise ValueError("Snapshot result coverage differs")
            observed_hash = _hash(result.get("fnv32"), 8, "snapshot FNV-1a")
            if observed_hash != f"{_fnv(pixels):08x}":
                raise ValueError("LCD readback FNV-1a differs")
            state = "result"
        elif line == "END,SNAPBLOCK2":
            if state != "result":
                raise ValueError("Missing or repeated snapshot result/boundary")
            state = "done"
        elif line.startswith(("BEGIN,SNAP", "END,SNAP", "SNAP_RESULT", "SNAPBLOCK2_RESULT")):
            raise ValueError("Unexpected snapshot mode or malformed boundary")
        elif state in ("rows", "result") and line:
            raise ValueError("Unexpected record inside SNAPBLOCK2 block")
    if state != "done" or row_count != 240 or len(pixels) != 153600:
        raise ValueError("Missing complete SNAPBLOCK2 data or end boundary")
    return {
        "receipt": receipt, "receipt_sha256": hashlib.sha256(receipt_bytes).hexdigest(),
        "serial_rx_sha256": raw_hash, "firmware_sha256": firmware_hash,
        "command": command, "effect": effect, "tick": tick,
        "context": context, "result": result,
    }, bytes(pixels)


def decode_capture(capture_dir, output_dir):
    details, data = read_capture(capture_dir)
    pixels = [int.from_bytes(data[i:i + 2], "little") for i in range(0, len(data), 2)]
    rgb = bytes(channel for value in pixels for channel in (
        ((value >> 11) & 31) * 255 // 31,
        ((value >> 5) & 63) * 255 // 63,
        (value & 31) * 255 // 31,
    ))
    image_bytes = io.BytesIO()
    Image.frombytes("RGB", (320, 240), rgb).save(image_bytes, format="PNG")
    png = image_bytes.getvalue()
    output_dir = Path(output_dir)
    stem = f"{details['effect']}-block2-t{details['tick']:03d}"
    paths = {suffix: output_dir / (stem + suffix) for suffix in (".rgb565le", ".png", ".json")}
    if any(path.exists() for path in paths.values()):
        raise FileExistsError("BLOCK2 output already exists; choose a new output directory")
    metadata = {
        "schema": 1,
        "classification": "Decoded SNAPBLOCK2 receipt reporting LCD controller GRAM; not a photograph or cadence measurement",
        "evidence_classification": details["receipt"].get("evidence_classification", "retained_capture_receipt"),
        "source_capture": str(Path(capture_dir).resolve()),
        "quality": "block2", "effect": details["effect"], "tick": details["tick"],
        "width": 320, "height": 240, "format": "rgb565le",
        "rgb565le_bytes": len(data), "rgb565le_sha256": hashlib.sha256(data).hexdigest(),
        "png_sha256": hashlib.sha256(png).hexdigest(), "fnv32": f"{_fnv(data):08x}",
        "receipt_sha256": details["receipt_sha256"],
        "serial_rx_sha256": details["serial_rx_sha256"],
        "firmware_sha256": details["firmware_sha256"],
        "identity": details["receipt"]["identity"], "provenance": details["receipt"]["provenance"],
        "command": details["command"], "context": details["context"],
        "result": details["result"], "original_receipt": details["receipt"],
        "files": {suffix[1:]: path.name for suffix, path in paths.items()},
    }
    encoded_metadata = (json.dumps(metadata, indent=2) + "\n").encode("utf-8")
    output_dir.mkdir(parents=True, exist_ok=True)
    created = []
    try:
        for suffix, payload in ((".rgb565le", data), (".png", png), (".json", encoded_metadata)):
            with paths[suffix].open("xb") as file:
                created.append(paths[suffix])
                file.write(payload)
    except Exception:
        for path in created:
            path.unlink(missing_ok=True)
        raise
    return metadata


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path, help="Existing directory containing receipt.json and serial-rx.bin")
    parser.add_argument("--output", type=Path, required=True, help="Directory for explicitly named BLOCK2 files")
    args = parser.parse_args()
    metadata = decode_capture(args.capture, args.output)
    print(json.dumps({"effect": metadata["effect"], "tick": metadata["tick"],
                      "rgb565le_sha256": metadata["rgb565le_sha256"],
                      "files": metadata["files"]}, indent=2))


if __name__ == "__main__":
    main()
