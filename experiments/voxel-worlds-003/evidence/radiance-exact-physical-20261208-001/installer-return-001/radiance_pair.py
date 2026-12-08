#!/usr/bin/env python3
"""Guarded paired-image installer/return helper for the Radiance exact trial.

The default `plan` command is offline. Serial I/O exists only behind the
explicit `run --physical --commit --confirm ...` path. This script never writes
the bootloader, partition table, eFuses, or any non-app region.
"""
from __future__ import annotations

import argparse
from datetime import datetime, timezone
import hashlib
import importlib
import json
from pathlib import Path
import subprocess
import sys
from typing import Any

sys.dont_write_bytecode = True


WORKSPACE = Path(r"C:\cyd-diviner")
ROOT = WORKSPACE / "CYD-VISI0NS-voxel-worlds-001"
R_CHECKOUT = WORKSPACE / "_radiance-exact-hotpath-20261208-001"
EVIDENCE = ROOT / "experiments" / "voxel-worlds-003" / "evidence" / "radiance-exact-physical-20261208-001" / "installer-return-001"
RECEIPTS = EVIDENCE / "receipts"
MAC = "b4:a6:4a:7a:fd:a8"
BOARD_STATUS = "ESP32-2432S028R-ILI9341"
BOARD_HELLO = "ESP32-2432S028R"
SLOT_BYTES = 0x180000
APP0 = 0x010000
APP1 = 0x190000
IMAGE_VALID = 2
PHYSICAL_PORT = "COM28"

R_COMMIT = "0b630a1f5b3614f489b61b36ed2f841cf809f811"
R_TREE = "9b46c1921c5095f39b24d4eac64d9616be8eb378627faf84434e07327aafc185"
A6_COMMIT = "244194ff7912dbb7edfe845def887e81677a584f"
A6_TREE = "ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b"

PACKAGES: dict[str, dict[str, Any]] = {
    "baseline": {
        "checkout": R_CHECKOUT,
        "package_path": ROOT / "experiments/voxel-worlds-003/evidence/radiance-exact-physical-20261208-001/packages/baseline",
        "environment": "cyd-serial-ota-pr-scenes-028-036",
        "manifest_sha256": "8c6c553e6fe4eab8e5aba0bcc158fd02af6e05bb32b3a3463bc57e3b3cfdb407",
        "image_sha256": "0a872f7e9834570918f663c272db0e4345fa6d390e96758b81a15217faea6f06",
        "image_bytes": 986112,
        "source_commit": R_COMMIT,
        "source_tree_sha256": R_TREE,
    },
    "combined": {
        "checkout": R_CHECKOUT,
        "package_path": ROOT / "experiments/voxel-worlds-003/evidence/radiance-exact-physical-20261208-001/packages/combined",
        "environment": "cyd-serial-ota-pr-scenes-radexact-combined",
        "manifest_sha256": "2ddf033885dd7ae30d11720fd602c0525ad50919a234331d0a26c02e333ec93b",
        "image_sha256": "2203c13334caeb5328282ed577c32ba798d5d1550c914b6d849f0e00f121e27d",
        "image_bytes": 986816,
        "source_commit": R_COMMIT,
        "source_tree_sha256": R_TREE,
    },
    "source244": {
        "checkout": ROOT,
        "relative": Path("experiments/voxel-worlds-003/evidence/fresh-cyd-intake-2026-12-08-001/bootstrap-source244-001/ota-app-only"),
        "environment": None,
        "manifest_sha256": "322e5e2199ae74f768356f1f4cce8dc2d98fc843ea2ad6b8b5fe039ab8d1927a",
        "image_sha256": "a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da",
        "image_bytes": 986112,
        "source_commit": A6_COMMIT,
        "source_tree_sha256": A6_TREE,
    },
}

A6_RECEIPT = ROOT / "experiments/voxel-worlds-003/research/cyd-wanderer-intake-20261208-001/return-source244-001/receipt.json"
A6_RECEIPT_SHA256 = "107ccb1fa8692651605c01f70bf1638ea6db0c8c77957c88a87964d6a7bd658b"

STAGES: dict[str, dict[str, Any]] = {
    "baseline-a1": {"variant": "baseline", "prior_stage": "source244-baseline", "prior_variant": "source244", "prior_offset": APP0, "target_offset": APP1},
    "combined-b1": {"variant": "combined", "prior_stage": "baseline-a1", "prior_variant": "baseline", "prior_offset": APP1, "target_offset": APP0},
    "baseline-a2": {"variant": "baseline", "prior_stage": "combined-b1", "prior_variant": "combined", "prior_offset": APP0, "target_offset": APP1},
    "a6-return": {"variant": "source244", "prior_stage": "baseline-a2", "prior_variant": "baseline", "prior_offset": APP1, "target_offset": APP0},
}

PROFILE = {
    "chip": "ESP32-D0WD-V3",
    "cores": 2,
    "cpu_mhz": 240,
    "flash_bytes": 4 * 1024 * 1024,
    "flash_hz": 40_000_000,
    "psram_bytes": 0,
    "lcd_hz": 40_000_000,
    "width": 320,
    "height": 240,
}


def require(condition: bool, message: str) -> None:
    if not condition:
        raise ValueError(message)


def validate_physical_port(port: str) -> None:
    require(port == PHYSICAL_PORT, f"physical access is pinned to {PHYSICAL_PORT}; got {port!r}")


def sha256_bytes(payload: bytes) -> str:
    return hashlib.sha256(payload).hexdigest()


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def git(checkout: Path, *args: str) -> str:
    result = subprocess.run(["git", "-C", str(checkout), *args], check=True,
                            text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    return result.stdout.strip()


def verify_r_checkout() -> dict[str, Any]:
    head = git(R_CHECKOUT, "rev-parse", "HEAD")
    status = git(R_CHECKOUT, "status", "--porcelain", "--untracked-files=all")
    require(head == R_COMMIT, f"R checkout HEAD changed: {head}")
    require(not status, f"R checkout is not clean: {status[:1000]}")
    return {"path": str(R_CHECKOUT), "head": head, "dirty": False, "tree_sha256": R_TREE}


def load_qualifier(checkout: Path):
    """Load one checkout's q/uploader pair without cross-checkout module reuse."""
    proto = checkout / "experiments/voxel-worlds-003/serial-ota-prototype"
    for name in ("qualify", "uploader", "protocol"):
        sys.modules.pop(name, None)
    sys.path.insert(0, str(proto))
    try:
        return importlib.import_module("qualify")
    except Exception:
        sys.path.remove(str(proto))
        raise


def package_path(name: str) -> Path:
    pin = PACKAGES[name]
    if "package_path" in pin:
        return Path(pin["package_path"])
    return pin["checkout"] / pin["relative"]


def check_package_pin(info: dict[str, Any], name: str) -> None:
    pin = PACKAGES[name]
    manifest_path = Path(info["path"]) / "manifest.json"
    manifest = info["manifest"]
    require(sha256_file(manifest_path) == pin["manifest_sha256"], f"{name}: manifest bytes differ from the frozen package")
    require(info["image_sha256"] == pin["image_sha256"], f"{name}: app image SHA-256 changed")
    require(info["image_bytes"] == pin["image_bytes"], f"{name}: app image size changed")
    require(info["source_commit"] == pin["source_commit"], f"{name}: source commit changed")
    require(info["source_tree_sha256"] == pin["source_tree_sha256"], f"{name}: source tree changed")
    require(info["source_dirty"] is False, f"{name}: package source is dirty")
    require(manifest.get("package_type") == "resident-serial-ota-app-only", f"{name}: not an app-only resident package")
    require(manifest.get("status") == "HOLD_BUILD_EVIDENCE_ONLY", f"{name}: unexpected package status")
    require(manifest.get("target_mac", "").lower() == MAC, f"{name}: package is bound to another MAC")
    require(manifest.get("qualification_fault") is False, f"{name}: qualification fault package is forbidden")
    require(manifest.get("ota_slot_bytes") == SLOT_BYTES, f"{name}: slot capacity differs")
    require(manifest.get("hardware", {}).get("board") == "ESP32-2432S028R", f"{name}: unexpected target board")
    require(manifest.get("hardware", {}).get("flash_bytes") == PROFILE["flash_bytes"], f"{name}: flash geometry differs")
    images = manifest.get("installation_images", [])
    require(images == [{"offset": APP0, "file": "firmware/firmware.bin"}], f"{name}: unexpected install image map")
    build_env = manifest.get("build", {}).get("environment")
    if pin["environment"] is not None:
        require(build_env == pin["environment"], f"{name}: build environment changed")
    file_entry = manifest.get("files", {}).get("firmware/firmware.bin", {})
    require(file_entry.get("sha256") == pin["image_sha256"] and file_entry.get("bytes") == pin["image_bytes"],
            f"{name}: manifest image record differs from pinned image")


def load_package(name: str) -> tuple[Any, dict[str, Any]]:
    pin = PACKAGES[name]
    q = load_qualifier(pin["checkout"])
    info = q.package_info(package_path(name), MAC, fault=False)
    check_package_pin(info, name)
    return q, info


def check_live_snapshot(snapshot: dict[str, Any], *, source: str, tree: str, offset: int) -> None:
    status = snapshot["status"]
    ota = snapshot["ota_status"]
    require(status.get("ready") is True, "live firmware is not ready")
    require(status.get("mac", "").lower() == MAC, "live MAC mismatch")
    require(status.get("board") == BOARD_STATUS, "live board profile mismatch")
    for field, expected in PROFILE.items():
        require(status.get(field) == expected, f"live {field} mismatch: {status.get(field)!r} != {expected!r}")
    require(status.get("touch_ready") is True, "touch is not ready")
    require(status.get("source_dirty") is False, "running image reports dirty source")
    require(status.get("build_identity") == f"VISIONS_BUILD:{source[:12]}:clean:{tree}", "running build identity mismatch")
    require(ota.get("state_result") == 0, "OTA image state read failed")
    require(ota.get("slot_bytes") == SLOT_BYTES, "live OTA slot capacity mismatch")
    require(ota.get("running_offset") == offset, f"running slot mismatch: {ota.get('running_offset')!r} != {offset:#x}")
    require(ota.get("selected_offset") == offset, "boot-selected slot is not the running slot")
    require(ota.get("inactive_offset") == (APP1 if offset == APP0 else APP0), "inactive slot offset mismatch")
    require(ota.get("source_commit") == source and ota.get("source_tree_sha256") == tree,
            "running source identity mismatch")
    require(ota.get("image_state") == IMAGE_VALID, "running image is not VALID")
    require(ota.get("qualification_reject") is False, "running image reports qualification rejection")


def validate_a6_baseline_receipt(path: Path = A6_RECEIPT) -> dict[str, Any]:
    require(path.resolve() == A6_RECEIPT.resolve(), "initial baseline must use the pinned source244 return receipt")
    require(path.is_file(), f"missing source244 return receipt: {path}")
    receipt_bytes = path.read_bytes()
    require(sha256_bytes(receipt_bytes) == A6_RECEIPT_SHA256, "source244 return receipt bytes changed")
    data = json.loads(receipt_bytes.decode("utf-8"))
    require(data.get("outcome") == "PASS", "source244 return receipt is not PASS")
    package = data.get("baseline_good_package", {})
    a6 = PACKAGES["source244"]
    require((package.get("source_commit"), package.get("source_tree_sha256"), package.get("source_dirty"),
             package.get("image_sha256"), package.get("image_bytes")) ==
            (A6_COMMIT, A6_TREE, False, a6["image_sha256"], a6["image_bytes"]),
            "source244 return receipt package identity differs")
    cases = data.get("cases", [])
    returned = next((case for case in cases if case.get("name") == "source244-return-retained-first-frame"), None)
    require(returned is not None and returned.get("status") == "PASS", "source244 retained first-frame case did not pass")
    self_test = returned.get("self_test_event", {})
    require(self_test.get("pass") is True, "source244 first-frame self-test is not PASS")
    final = data.get("last_valid_snapshot", {})
    check_live_snapshot(final, source=A6_COMMIT, tree=A6_TREE, offset=APP0)
    return {"path": str(path), "sha256": sha256_bytes(receipt_bytes), "data": data,
            "snapshot": final, "stage": "source244-baseline", "variant": "source244"}


def expected_token(stage: str) -> str:
    variant = STAGES[stage]["variant"]
    pin = PACKAGES[variant]
    return f"{stage}:{MAC.replace(':', '')}:{pin['image_sha256'][:8]}"


def validate_transition_receipt(path: Path, *, stage: str, variant: str) -> dict[str, Any]:
    require(path.is_file(), f"prior receipt is missing: {path}")
    resolved = path.resolve()
    require(resolved.is_relative_to(RECEIPTS.resolve()), "prior receipt must come from this evidence packet's receipts directory")
    raw = path.read_bytes()
    data = json.loads(raw.decode("utf-8"))
    require(data.get("schema") == 1 and data.get("outcome") == "PASS", "prior install receipt is not PASS")
    require(data.get("stage") == stage, f"prior receipt stage must be {stage}")
    require(data.get("expected_mac") == MAC and data.get("suite") == f"radiance-exact-{stage}",
            "prior receipt identity/suite mismatch")
    identity = data.get("package_identity", {})
    pin = PACKAGES[variant]
    require(identity.get("variant") == variant, f"prior receipt variant must be {variant}")
    for key, value in (("manifest_sha256", pin["manifest_sha256"]),
                       ("image_sha256", pin["image_sha256"]), ("image_bytes", pin["image_bytes"]),
                       ("source_commit", pin["source_commit"]), ("source_tree_sha256", pin["source_tree_sha256"]),
                       ("environment", pin["environment"])):
        require(identity.get(key) == value, f"prior receipt {key} mismatch")
    snapshot = data.get("last_valid_snapshot")
    offset = data.get("running_offset")
    require(offset in (APP0, APP1), "prior receipt has no valid running offset")
    check_live_snapshot(snapshot, source=pin["source_commit"], tree=pin["source_tree_sha256"], offset=offset)
    require(data.get("target_offset") == offset, "prior receipt target and running slot differ")
    cases = data.get("cases", [])
    install_case = next((case for case in cases if case.get("name") == f"{stage}-retained-first-frame"), None)
    require(install_case is not None and install_case.get("status") == "PASS", "prior retained install case is not PASS")
    require(install_case.get("self_test_event", {}).get("pass") is True, "prior first-frame self-test is not PASS")
    require(install_case.get("snapshot_after") == snapshot, "prior receipt snapshot differs from its install case")
    uart_log = resolved.parent / install_case.get("uart_log", "")
    require(uart_log.resolve().is_relative_to(resolved.parent), "prior UART log escapes its receipt directory")
    require(uart_log.is_file(), "prior install UART log is missing")
    require(sha256_file(uart_log) == install_case.get("uart_log_sha256"), "prior install UART log hash mismatch")
    return {"path": str(path.resolve()), "sha256": sha256_bytes(raw), "data": data, "snapshot": snapshot}


def validate_receipt_chain(data: dict[str, Any]) -> None:
    stage = data.get("stage")
    require(stage in STAGES, "receipt chain has an unknown stage")
    if stage == "baseline-a1":
        require(data.get("prior_receipt_path") == str(A6_RECEIPT), "baseline-a1 is not linked to the pinned A6 receipt")
        require(data.get("prior_receipt_sha256") == A6_RECEIPT_SHA256, "baseline-a1 A6 parent receipt hash mismatch")
        validate_a6_baseline_receipt()
        return
    rule = STAGES[stage]
    parent_path = Path(data.get("prior_receipt_path", "")).resolve()
    require(parent_path.is_relative_to(RECEIPTS.resolve()), "receipt chain parent is outside this evidence packet")
    require(parent_path.is_file(), "receipt chain parent receipt is missing")
    parent_sha = sha256_file(parent_path)
    require(parent_sha == data.get("prior_receipt_sha256"), "receipt chain parent receipt hash mismatch")
    parent = validate_transition_receipt(parent_path, stage=rule["prior_stage"], variant=rule["prior_variant"])
    validate_receipt_chain(parent["data"])


def validate_prior(stage: str, path: Path | None) -> dict[str, Any]:
    rule = STAGES[stage]
    if stage == "baseline-a1":
        require(path is None or path.resolve() == A6_RECEIPT.resolve(), "baseline-a1 accepts only the pinned source244 receipt")
        return validate_a6_baseline_receipt(A6_RECEIPT)
    require(path is not None, f"--prior is required for {stage}")
    previous = validate_transition_receipt(path, stage=rule["prior_stage"], variant=rule["prior_variant"])
    require(previous["data"].get("running_offset") == rule["prior_offset"], "prior receipt is from the wrong OTA slot")
    validate_receipt_chain(previous["data"])
    return previous


def build_plan() -> dict[str, Any]:
    checkout = verify_r_checkout()
    admission_modules: dict[str, dict[str, str]] = {}
    for label, repo in (("radiance", R_CHECKOUT), ("source244-return", ROOT)):
        module_dir = repo / "experiments/voxel-worlds-003/serial-ota-prototype"
        admission_modules[label] = {
            name: sha256_file(module_dir / name)
            for name in ("qualify.py", "uploader.py", "protocol.py")
        }
    checked = {}
    for variant in ("baseline", "combined"):
        _, info = load_package(variant)
        checked[variant] = {
            "package": info["path"], "environment": PACKAGES[variant]["environment"],
            "source_commit": info["source_commit"], "source_dirty": info["source_dirty"],
            "source_tree_sha256": info["source_tree_sha256"], "manifest_sha256": PACKAGES[variant]["manifest_sha256"],
            "image_sha256": info["image_sha256"], "image_bytes": info["image_bytes"],
            "status": info["manifest"]["status"],
        }
    _, a6_info = load_package("source244")
    a6 = validate_a6_baseline_receipt()
    checked["source244"] = {
        "package": a6_info["path"], "source_commit": a6_info["source_commit"], "source_dirty": False,
        "source_tree_sha256": a6_info["source_tree_sha256"], "manifest_sha256": PACKAGES["source244"]["manifest_sha256"],
        "image_sha256": a6_info["image_sha256"], "image_bytes": a6_info["image_bytes"],
        "status": a6_info["manifest"]["status"], "qualified_return_receipt": a6["path"],
        "qualified_return_receipt_sha256": a6["sha256"], "running_offset": APP0,
    }
    return {
        "schema": 1,
        "created_utc": datetime.now(timezone.utc).isoformat(),
        "scope": "Offline admission plan for app-only Radiance A/B OTA trial; no serial/flash action performed.",
        "workspace": str(WORKSPACE), "evidence_dir": str(EVIDENCE), "radiance_checkout": checkout,
        "board": {"mac": MAC, "identity": BOARD_STATUS, **PROFILE},
        "admission_modules_sha256": admission_modules,
        "partition_layout": {"app0_offset": APP0, "app1_offset": APP1, "slot_bytes": SLOT_BYTES,
                             "source": "Current qualified resident profile; manifest 0x10000 is the logical app entry, while HELLO binds the actual inactive target; no partition writes in this plan."},
        "packages": checked,
        "sequence": [
            {"stage": "baseline-a1", "variant": "baseline", "target_offset": APP1,
             "prior": "Pinned source244 App0 VALID/self-test receipt.", "flash": True},
            {"stage": "combined-b1", "variant": "combined", "target_offset": APP0,
             "prior": "Qualified baseline-a1 in App1.", "flash": True},
            {"stage": "combined-b2", "variant": "combined", "target_offset": APP0,
             "prior": "Reuse combined-b1 install; this stage must not upload or flash again.", "flash": False},
            {"stage": "baseline-a2", "variant": "baseline", "target_offset": APP1,
             "prior": "Qualified combined-b1 install (and completed B2 workload) in App0.", "flash": True},
            {"stage": "a6-return", "variant": "source244", "target_offset": APP0,
             "prior": "Qualified baseline-a2 in App1.", "flash": True},
        ],
        "invariants": [
            "Use the matching checkout's unchanged qualify.py/uploader.py admission for each package.",
            "Exact manifest bytes and full app BIN SHA-256 are pinned per environment; commit/tree alone do not distinguish the two Radiance variants.",
            "Each upload targets only the currently inactive app slot (0x10000 or 0x190000), capacity 0x180000.",
            "Each transfer retains the same UART session through COMMIT, first-frame self-test, and VALID status.",
            "No bootloader, partition table, NVS, eFuse, clock, or source inputs are written or changed.",
            "The B2 case reuses the existing combined B1 installation and must not trigger a second upload.",
            "Status/HELLO identify source commit/tree but do not expose the variant's full BIN hash; variant identity is carried by the just-qualified install receipt and ordered sequence.",
            "Packages remain HOLD_BUILD_EVIDENCE_ONLY until the separate physical review and qualification are complete.",
        ],
        "tokens": {stage: expected_token(stage) for stage in STAGES},
    }


def save_plan() -> Path:
    plan = build_plan()
    output = EVIDENCE / "offline-plan.json"
    output.write_text(json.dumps(plan, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    return output


def validate_hello(frame, q, *, expected_running_source: str, expected_running_tree: str,
                   target_offset: int, expected_mac: str = MAC) -> None:
    require(len(frame.payload) == q.protocol.HELLO.size, "HELLO payload size mismatch")
    mac_raw, board_raw, running_source, capacity, target, running_tree = q.protocol.HELLO.unpack(frame.payload)
    mac = ":".join(f"{item:02x}" for item in mac_raw)
    board = board_raw.split(b"\0", 1)[0].decode("ascii", "strict")
    require(mac == expected_mac, f"HELLO MAC mismatch: {mac}")
    require(board == BOARD_HELLO, f"HELLO board mismatch: {board}")
    require(capacity == SLOT_BYTES, f"HELLO slot capacity mismatch: {capacity:#x}")
    require(target == target_offset, f"HELLO target mismatch: expected {target_offset:#x}, got {target:#x}")
    require(running_source.hex() == expected_running_source, "HELLO running source commit mismatch")
    require(running_tree.hex() == expected_running_tree, "HELLO running source tree mismatch")


def physical_run(args: argparse.Namespace) -> int:
    stage = args.stage
    validate_physical_port(args.port)
    require(args.physical and args.commit, "physical operation requires both --physical and --commit")
    require(args.confirm == expected_token(stage), f"confirmation token mismatch; expected: {expected_token(stage)}")
    output = args.out_dir.expanduser().resolve()
    require(output.is_relative_to(RECEIPTS.resolve()), f"receipt output must be beneath {RECEIPTS}")
    require(not output.exists(), f"refusing to reuse existing receipt directory: {output}")
    prior = validate_prior(stage, args.prior.expanduser().resolve() if args.prior else None)
    rule = STAGES[stage]
    variant = rule["variant"]
    q, package = load_package(variant)
    pin = PACKAGES[variant]
    expected_before_source = PACKAGES[rule["prior_variant"]]["source_commit"]
    expected_before_tree = PACKAGES[rule["prior_variant"]]["source_tree_sha256"]
    check_live_snapshot(prior["snapshot"], source=expected_before_source,
                        tree=expected_before_tree, offset=rule["prior_offset"])

    # Import pySerial only after all offline gates and operator confirmation.
    import serial  # type: ignore[import-not-found]

    operation = argparse.Namespace(suite=f"radiance-exact-{stage}", port=args.port,
                                   expected_mac=MAC, package=Path(package["path"]), fault_package=None)
    receipt = q.Receipt(output, operation)
    receipt.data.update({
        "schema": 1, "stage": stage, "outcome": "RUNNING", "variant": variant,
        "package_identity": {"variant": variant, "environment": pin["environment"],
                             "manifest_sha256": pin["manifest_sha256"], "image_sha256": pin["image_sha256"],
                             "image_bytes": pin["image_bytes"], "source_commit": pin["source_commit"],
                             "source_tree_sha256": pin["source_tree_sha256"], "source_dirty": False},
        "prior_receipt_path": prior["path"], "prior_receipt_sha256": prior["sha256"],
        "target_offset": rule["target_offset"], "operator_confirmation": args.confirm,
        "scope": "Single app-only OTA install; matching source checkout admission; retained UART first-frame/VALID check.",
    })
    receipt.save()
    try:
        before = q.prepare_physical(operation, serial.Serial, receipt, package, None)
        check_live_snapshot(before, source=expected_before_source, tree=expected_before_tree,
                            offset=rule["prior_offset"])
        receipt.data["last_valid_snapshot"] = before
        receipt.data["preflight_source_identity"] = {"commit": expected_before_source,
                                                        "tree_sha256": expected_before_tree,
                                                        "running_offset": rule["prior_offset"]}
        receipt.save()

        original_hello = q.uploader.request_hello

        def guarded_hello(port, decoder, timeout=10.0):
            frame = original_hello(port, decoder, timeout)
            validate_hello(frame, q, expected_running_source=expected_before_source,
                           expected_running_tree=expected_before_tree,
                           target_offset=rule["target_offset"])
            return frame

        q.uploader.request_hello = guarded_hello
        try:
            result = q.commit_package_case(serial, serial.Serial, operation, package, receipt,
                                           fault=False, case_name=f"{stage}-retained-first-frame")
        finally:
            q.uploader.request_hello = original_hello

        post = result["snapshot_after"]
        check_live_snapshot(post, source=pin["source_commit"], tree=pin["source_tree_sha256"],
                            offset=rule["target_offset"])
        self_test = result.get("self_test_event", {})
        require(self_test.get("pass") is True, "first-frame self-test did not report PASS")
        receipt.data.update({"outcome": "PASS", "last_valid_snapshot": post,
                             "running_offset": rule["target_offset"],
                             "self_test_event": self_test,
                             "finished_utc": datetime.now(timezone.utc).isoformat()})
    except BaseException as error:
        receipt.data.update({"outcome": "FAIL", "failure": f"{type(error).__name__}: {error}",
                             "finished_utc": datetime.now(timezone.utc).isoformat()})
        raise
    finally:
        receipt.save()
    print(f"PASS: {stage} image is VALID in App{0 if rule['target_offset'] == APP0 else 1}; receipt={output / 'receipt.json'}")
    return 0


def make_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("plan", help="offline package/source/receipt admission and plan")
    run = commands.add_parser("run", help="guarded single app-slot commit; serial access is explicit")
    run.add_argument("--stage", choices=tuple(STAGES), required=True)
    run.add_argument("--prior", type=Path, help="previous qualified receipt; not accepted for baseline-a1")
    run.add_argument("--port", choices=(PHYSICAL_PORT,), default=PHYSICAL_PORT)
    run.add_argument("--out-dir", type=Path, required=True)
    run.add_argument("--physical", action="store_true")
    run.add_argument("--commit", action="store_true")
    run.add_argument("--confirm", required=True, help="exact stage/MAC/image confirmation token from offline-plan.json")
    return parser


def main() -> int:
    args = make_parser().parse_args()
    try:
        if args.command == "plan":
            path = save_plan()
            print(f"OFFLINE PLAN PASS: {path}")
            print(f"radiance-checkout={R_CHECKOUT} commit={R_COMMIT} tree={R_TREE}")
            for variant in ("baseline", "combined"):
                pin = PACKAGES[variant]
                print(f"{variant}: env={pin['environment']} bytes={pin['image_bytes']} sha256={pin['image_sha256']}")
            print(f"source244-return-receipt-sha256={A6_RECEIPT_SHA256}")
            return 0
        return physical_run(args)
    except Exception as error:
        print(f"BLOCKED: {type(error).__name__}: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
