"""Install one app-only candidate and retain first-boot UART evidence.

This evidence harness reuses the resident OTA qualification primitives. It
captures the preflight, COMMIT transfer, the first-boot self-test, and final
identity/slot/source state on one DTR/RTS-low serial session. It does not use
ROM download mode or touch bootloader, partition, or eFuse regions.
"""
from __future__ import annotations

import argparse
from datetime import datetime, timezone
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[4]
OTA_DIR = ROOT / "experiments/voxel-worlds-003/serial-ota-prototype"
sys.path.insert(0, str(OTA_DIR))

import serial
import qualify


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--package", type=Path, required=True,
                        help="nested ota-app-only package")
    parser.add_argument("--port", default="COM28")
    parser.add_argument("--expected-mac", default="b8:bb:11:82:b2:24")
    parser.add_argument("--out-dir", type=Path, required=True,
                        help="new folder for receipt and raw UART records")
    args = parser.parse_args()
    args.expected_mac = qualify.uploader.normalize_mac(args.expected_mac)
    args.suite = "install-only-retained-session"
    args.fault_package = None

    package = qualify.package_info(args.package, args.expected_mac, fault=False)
    receipt = qualify.Receipt(args.out_dir, args)
    receipt.data["good_package"] = {
        key: package[key] for key in (
            "path", "source_commit", "source_tree_sha256", "source_dirty",
            "image_sha256", "image_bytes")
    }
    receipt.save()

    try:
        initial = qualify.prepare_physical(args, serial.Serial, receipt, package, None)
        receipt.data["last_valid_snapshot"] = initial
        receipt.save()
        result = qualify.commit_package_case(
            serial, serial.Serial, args, package, receipt,
            fault=False, case_name="commit-valid-retained-self-test")
        receipt.data["last_valid_snapshot"] = result["snapshot_after"]
        receipt.data["outcome"] = "PASS"
        receipt.data["finished_utc"] = datetime.now(timezone.utc).isoformat()
        receipt.save()
        print(f"PASS: committed app, captured first-boot self-test and valid slot; receipt {receipt.output / 'receipt.json'}")
        return 0
    except Exception as error:
        receipt.data["outcome"] = "FAIL"
        receipt.data["failure"] = f"{type(error).__name__}: {error}"
        receipt.data["finished_utc"] = datetime.now(timezone.utc).isoformat()
        receipt.save()
        raise


if __name__ == "__main__":
    raise SystemExit(main())
