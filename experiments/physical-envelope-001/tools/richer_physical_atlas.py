#!/usr/bin/env python3
"""Verify saved LCD GRAM captures and build a native contact sheet. No ports."""
from __future__ import annotations

import argparse
from collections import Counter
import hashlib
import json
import os
from pathlib import Path
from PIL import Image, ImageDraw
from compare_lcd_snapshots import parse_blocks
from evidence_image import resolve_firmware

DEFAULTS = dict(phase=0, scale_q8=256, speed=2, hue=0, amount=128, quality=0)
EXPERIMENT = Path(__file__).resolve().parents[1]
CLASSIFICATION = "LCD controller GRAM readback; not a camera photograph"


def require(ok: bool, message: str) -> None:
    if not ok:
        raise ValueError(message)


def load(path: Path) -> dict:
    return json.loads(path.read_text(encoding="utf-8"))


def sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def child(directory: Path, filename: str) -> Path:
    path = (directory / filename).resolve()
    require(path.is_relative_to(directory.resolve()), f"path escapes evidence directory: {filename}")
    return path


def fnv(raw: bytes) -> str:
    value = 2166136261
    for byte in raw:
        value = ((value ^ byte) * 16777619) & 0xffffffff
    return f"{value:08x}"


def decode(raw: bytes) -> Image.Image:
    require(len(raw) == 320 * 240 * 2, f"wrong native RGB565 size: {len(raw)}")
    decoded = bytearray(320 * 240 * 3)
    for i in range(320 * 240):
        value = raw[i * 2] | raw[i * 2 + 1] << 8
        decoded[i * 3] = ((value >> 11) & 31) * 255 // 31
        decoded[i * 3 + 1] = ((value >> 5) & 63) * 255 // 63
        decoded[i * 3 + 2] = (value & 31) * 255 // 31
    return Image.frombytes("RGB", (320, 240), bytes(decoded))


def link(path: Path, output: Path) -> str:
    return Path(os.path.relpath(path, output)).as_posix()


def complete_snap_blocks(raw: bytes, complete: bool) -> list:
    # A running writer can leave an unfinished row or END marker at EOF. Only
    # newline-terminated input and completed protocol blocks can prove pixels.
    if not complete:
        raw = raw[:raw.rfind(b"\n") + 1]
    lines = raw.decode("ascii", errors="strict").splitlines()
    active, blocks = None, []
    for line in lines:
        if line.startswith("BEGIN,SNAP,"):
            require(active is None, "nested SNAP block in raw serial")
            active = [line]
        elif active is not None:
            active.append(line)
            if line == "END,SNAP":
                blocks.extend(parse_blocks(active))
                active = None
    require(not complete or active is None, "completed capture has an incomplete SNAP block")
    return blocks


def provenance_key(metadata: dict) -> str:
    return json.dumps({"context": metadata["context"], "fnv32": metadata["fnv32"],
                       "firmware_sha256": metadata["firmware_sha256"],
                       "rgb565le": metadata["rgb565le"], "png": metadata["png"],
                       "rgb565le_sha256": metadata["rgb565le_sha256"],
                       "png_sha256": metadata["png_sha256"],
                       "classification": metadata["classification"]}, sort_keys=True)


def verify_snapshot(meta_path: Path, receipt: dict, host: Path, references: dict[str, dict]) -> tuple[dict, Image.Image]:
    metadata = load(meta_path)
    context = metadata["context"]
    scene = context["scene"]
    require(metadata.get("classification") == CLASSIFICATION, "wrong snapshot classification")
    require(context.get("source") == "lcd-gram" and context.get("format") == "rgb565", "wrong capture source/format")
    require((int(context["width"]), int(context["height"])) == (320, 240), "wrong snapshot dimensions")
    require(metadata.get("firmware_sha256") == receipt["firmware_sha256"], "snapshot firmware hash differs from receipt")
    raw_path = child(meta_path.parent, metadata["rgb565le"])
    png_path = child(meta_path.parent, metadata["png"])
    raw = raw_path.read_bytes()
    require(sha(raw) == metadata["rgb565le_sha256"], "RGB565 SHA-256 mismatch")
    require(fnv(raw) == metadata["fnv32"], "RGB565 FNV-32 mismatch")
    require(sha(png_path.read_bytes()) == metadata["png_sha256"], "PNG SHA-256 mismatch")
    decoded = decode(raw)
    with Image.open(png_path) as image:
        require(image.size == (320, 240), "PNG is not native 320x240")
        require(image.convert("RGB").tobytes() == decoded.tobytes(), "PNG pixels do not encode the raw GRAM")
    frame = int(context["frame"])
    requested_tick = receipt.get("plan", {}).get("tick")
    if requested_tick is not None:
        require(frame == int(requested_tick), "snapshot tick differs from capture plan")
    settings = receipt.get("plan", {}).get("settings")
    defaults_match = settings == DEFAULTS
    reference = references.get(scene)
    result = {"metadata": str(meta_path), "scene": scene, "frame": frame,
              "classification": CLASSIFICATION, "firmware_sha256": metadata["firmware_sha256"],
              "raw": str(raw_path), "png": str(png_path),
              "rgb565le_sha256": sha(raw), "png_sha256": metadata["png_sha256"],
              "metadata_sha256": sha(meta_path.read_bytes()), "fnv32": metadata["fnv32"],
              "dimensions": [320, 240], "default_settings_match": defaults_match,
              "host_comparison": "SKIPPED", "host_comparison_reason": ""}
    if reference:
        result["scene_id"] = int(reference["id"])
    if not reference:
        result["host_comparison_reason"] = "no named host reference"
    elif frame != int(reference["frame"]):
        result["host_comparison_reason"] = "snapshot tick differs from host reference"
    elif not defaults_match:
        result["host_comparison_reason"] = "receipt settings are absent or differ from host defaults"
    else:
        expected_path = child(host, reference["rgb565le"])
        expected = expected_path.read_bytes()
        require(sha(expected) == reference["rgb565le_sha256"], "host RGB565 reference SHA-256 mismatch")
        expected_png = child(host, reference["png"])
        require(sha(expected_png.read_bytes()) == reference["png_sha256"], "host PNG reference SHA-256 mismatch")
        require((int(reference["width"]), int(reference["height"])) == (320, 240), "wrong host dimensions")
        require(len(expected) == len(raw), "host raw reference byte length differs")
        exact = raw == expected
        result.update(host_comparison="PASS" if exact else "FAIL", host_raw=str(expected_path),
                      host_rgb565le_sha256=sha(expected), host_png_sha256=reference["png_sha256"],
                      different_pixels=sum(raw[i:i + 2] != expected[i:i + 2] for i in range(0, len(raw), 2)))
    return result, decoded


def build(capture: Path, host: Path, output: Path, requested: list[int], require_complete: bool = False) -> dict:
    receipt_path = capture / "receipt.json"
    receipt_bytes = receipt_path.read_bytes()
    receipt = json.loads(receipt_bytes)
    reference_path = host / "frames-manifest.json"
    manifest = load(reference_path)
    references = {item["name"]: item for item in manifest["frames"]}
    require(len(references) == len(manifest["frames"]), "host reference names are not unique")
    require(receipt.get("port") == "COM28", "receipt is not for mission COM28")
    image_path = resolve_firmware(capture, receipt, EXPERIMENT)
    require(sha(image_path.read_bytes()) == receipt["firmware_sha256"], "source firmware image SHA-256 mismatch")
    complete = receipt.get("status") == "complete"
    raw_serial = (capture / "serial-rx.bin").read_bytes()
    serial_verified = False
    if complete:
        require(sha(raw_serial) == receipt.get("serial_rx_sha256"),
                "completed serial capture SHA-256 mismatch")
        serial_verified = True
    blocks = complete_snap_blocks(raw_serial, complete)
    raw_matches = Counter((json.dumps(context, sort_keys=True), sha(packed), f"{checksum:08x}")
                          for context, packed, checksum in blocks)
    receipt_matches = Counter(provenance_key(item) for item in receipt.get("snapshots", []))
    if complete:
        require(len(blocks) == sum(receipt_matches.values()), "completed SNAP/receipt snapshot counts differ")
    output.mkdir(parents=True, exist_ok=True)
    records, images, errors, pending_provenance = [], {}, [], []
    # Snapshot JSON is written last, after native raw/PNG; directory scans work
    # while a campaign runs, without reading partially written raw serial data.
    for path in sorted((capture / "snapshots").glob("*.json")):
        try:
            metadata = load(path)
            membership = provenance_key(metadata)
            raw_key = (json.dumps(metadata["context"], sort_keys=True),
                       metadata["rgb565le_sha256"], metadata["fnv32"])
            if not receipt_matches[membership] or not raw_matches[raw_key]:
                reason = "snapshot lacks matching receipt membership or a verified complete raw SNAP block"
                if not complete:
                    pending_provenance.append({"metadata": str(path), "reason": reason})
                    continue
                raise ValueError(reason)
            record, image = verify_snapshot(path, receipt, host, references)
            receipt_matches[membership] -= 1
            raw_matches[raw_key] -= 1
            record["receipt_membership_verified"] = True
            record["raw_snap_payload_verified"] = True
            records.append(record)
            if "scene_id" in record:
                images[record["scene_id"]] = (record, image)
        except (ValueError, KeyError, OSError) as exc:
            errors.append({"metadata": str(path), "error": str(exc)})
    if complete and (any(receipt_matches.values()) or any(raw_matches.values())):
        errors.append({"error": "completed receipt/raw SNAP blocks have unmatched snapshot metadata"})
    requested_frames = {i: next((r for r in manifest["frames"] if int(r["id"]) == i), None) for i in requested}
    require(all(requested_frames.values()), "requested scene missing from host catalog")
    present = sorted(set(requested) & images.keys())
    pending = sorted(set(requested) - images.keys())
    columns, label, header = 4, 42, 56
    sheet = Image.new("RGB", (columns * 320, header + ((len(requested) + columns - 1) // columns) * (240 + label)), (14, 17, 23))
    draw = ImageDraw.Draw(sheet)
    draw.text((8, 8), f"PHYSICAL LCD GRAM | {len(present)}/{len(requested)} native scenes | capture {receipt.get('status', 'unknown')}", fill="white")
    draw.text((8, 29), "320x240 source pixels at native size; labels outside captured image. No optical cadence or motion claim.", fill=(170, 182, 195))
    for index, scene_id in enumerate(requested):
        x, y = index % columns * 320, header + index // columns * (240 + label)
        reference = requested_frames[scene_id]
        draw.text((x + 5, y + 3), f"{scene_id:03d} {reference['name']}", fill="white")
        if scene_id in images:
            record, image = images[scene_id]
            draw.text((x + 5, y + 20), f"frame {record['frame']} | host exact {record['host_comparison']}", fill=(150, 220, 175))
            sheet.paste(image, (x, y + label))
        else:
            draw.text((x + 5, y + 20), "PENDING LCD capture", fill=(210, 180, 125))
    atlas_path = output / f"atlas-{len(requested)}-lcd-gram.png"
    sheet.save(atlas_path)
    counts = dict(Counter(record["host_comparison"] for record in records))
    result = {"classification": "Verified LCD controller GRAM atlas; native pixels; not a camera photograph",
              "capture_status": receipt.get("status"), "capture": str(capture), "host_references": str(host),
              "receipt_sha256": sha(receipt_bytes), "host_manifest_sha256": sha(reference_path.read_bytes()),
              "source_firmware_path": str(image_path), "source_firmware_sha256": receipt["firmware_sha256"], "source_firmware_sha256_verified": True,
              "serial_capture_sha256_verified": serial_verified, "requested_scenes": requested,
              "captured_requested_scenes": present, "pending_requested_scenes": pending,
              "counts": counts, "records": records, "errors": errors, "pending_provenance": pending_provenance,
              "atlas": atlas_path.name, "atlas_sha256": sha(atlas_path.read_bytes())}
    result["result"] = "FAIL" if errors or counts.get("FAIL") else "PASS" if complete and not pending else "PARTIAL"
    if require_complete and (not complete or pending):
        result["result"] = "FAIL"
        errors.append({"error": "required completed capture and all requested scenes"})
    (output / "comparison-report.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    lines = ["# Physical richer-effects atlas", "", f"**{result['result']}** — {len(present)}/{len(requested)} requested scenes captured; campaign state `{receipt.get('status')}`.", "",
             "These images are native 320×240 LCD controller GRAM readbacks, not photographs. The contact sheet preserves each image at native size and places labels outside it. A static readback establishes pixel output, not animation quality or optical panel cadence.", "",
             f"![Native LCD GRAM contact sheet]({atlas_path.name})", "", f"Source firmware SHA-256: `{receipt['firmware_sha256']}` (verified against retained app image).", "",
             "Each captured raw image, FNV-32, PNG, PNG pixel conversion and metadata hash is checked. Every displayed image must also match a receipt snapshot entry and a complete, checksum-verified SNAP block in raw serial. Running captures retain only completed blocks; inflight tails and images without established membership remain pending. A byte-exact host comparison is performed only when the capture's receipt has the full default Rich parameters and its snapshot tick equals the reference tick. Other settings are reported as skipped.", "",
             f"Host comparisons: {counts}. Full hashes and mismatch pixel counts: [comparison-report.json](comparison-report.json).", "",
             "| ID | Scene | Frame | LCD RGB565 SHA-256 | Host comparison |", "| ---: | --- | ---: | --- | --- |"]
    for scene_id in requested:
        reference = requested_frames[scene_id]
        if scene_id not in images:
            lines.append(f"| {scene_id} | {reference['name']} | — | pending | — |")
            continue
        record, _ = images[scene_id]
        lines.append(f"| {scene_id} | [{record['scene']}]({link(Path(record['png']), output)}) | {record['frame']} | `{record['rgb565le_sha256']}` | {record['host_comparison']} |")
    if errors:
        lines += ["", "## Validation errors", ""] + [f"- {item}" for item in errors]
    lines += ["", f"Capture [receipt]({link(receipt_path, output)}), source [host references]({link(reference_path, output)}). Rerun this tool as snapshots accumulate; no ports are opened."]
    (output / "README.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
    return result


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path)
    parser.add_argument("--host", type=Path, default=EXPERIMENT / "evidence/richer-effects-001/lineup-host")
    parser.add_argument("--output", type=Path)
    parser.add_argument("--scenes", default="new", help="new (0..35), all (0..113), or comma-separated IDs")
    parser.add_argument("--require-complete", action="store_true")
    args = parser.parse_args()
    requested = list(range(36)) if args.scenes == "new" else list(range(114)) if args.scenes == "all" else [int(v) for v in args.scenes.split(",")]
    require(requested and len(set(requested)) == len(requested) and all(0 <= i < 114 for i in requested), "invalid requested IDs")
    result = build(args.capture.resolve(), args.host.resolve(), (args.output or args.capture / "physical-atlas").resolve(), requested, args.require_complete)
    print(json.dumps({key: result[key] for key in ("result", "capture_status", "captured_requested_scenes", "pending_requested_scenes", "counts", "errors")}, indent=2))
    if result["result"] == "FAIL":
        raise SystemExit(1)


if __name__ == "__main__":
    main()
