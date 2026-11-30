#!/usr/bin/env python3
"""Package build outputs with source, dependency and checksum receipts."""
from __future__ import annotations
import argparse
import hashlib
import json
import re
import shutil
import struct
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE_FILES = ("firmware.bin", "firmware.elf", "partitions.bin", "bootloader.bin", "boot_app0.bin")
def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()

def file_record(path: Path) -> dict:
    data = path.read_bytes()
    return {"sha256": hashlib.sha256(data).hexdigest(), "bytes": len(data)}

def load_object(path: Path) -> dict:
    def reject_constant(value: str):
        raise ValueError("Nonfinite proof value: " + value)
    value = json.loads(path.read_text(encoding="utf-8"), parse_constant=reject_constant)
    if not isinstance(value, dict): raise ValueError("Qualification proof must be an object")
    return value

def checked_file_record(value: object, name: str) -> dict:
    if not isinstance(value, dict) or set(value) != {"sha256", "bytes"}:
        raise ValueError("Missing or malformed file binding: " + name)
    if type(value["bytes"]) is not int or value["bytes"] <= 0:
        raise ValueError("Invalid bound file length: " + name)
    if not isinstance(value["sha256"], str) or not re.fullmatch(r"[0-9a-f]{64}", value["sha256"]):
        raise ValueError("Invalid bound file digest: " + name)
    return value

def validate_rebuild_proof(proof: dict, firmware: Path, source: str) -> None:
    if (type(proof.get("schema")) is not int or proof["schema"] != 1
            or proof.get("evidence") != "independent-path-firmware-rebuild"
            or proof.get("pass") is not True or proof.get("source") != source
            or proof.get("physical_qualification") != "NOT-RUN"):
        raise ValueError("Rebuild proof does not qualify this source and evidence scope")
    if not re.fullmatch(r"[0-9a-f]{40}", source):
        raise ValueError("Rebuild source must identify the complete commit")
    records = proof.get("files")
    if not isinstance(records, dict) or set(records) != set(FIRMWARE_FILES):
        raise ValueError("Rebuild proof must contain exactly the five firmware files")
    for name in FIRMWARE_FILES:
        record = records[name]
        if not isinstance(record, dict) or set(record) != {"reference_sha256", "rebuild_sha256", "bytes", "equal"}:
            raise ValueError("Malformed rebuild file record: " + name)
        expected = checked_file_record({"sha256": record["reference_sha256"], "bytes": record["bytes"]}, name)
        if record["equal"] is not True or record["rebuild_sha256"] != expected["sha256"]:
            raise ValueError("Rebuild files were not exactly equal: " + name)
        if file_record(firmware / name) != expected:
            raise ValueError("Rebuild proof does not bind the packaged file: " + name)

def validate_native_window_receipt(receipt: dict, source: str) -> None:
    if (type(receipt.get("schema")) is not int or receipt["schema"] != 1
            or receipt.get("evidence") != "native-Windows-GDI-execution"
            or receipt.get("pass") is not True or receipt.get("source") != source
            or receipt.get("physical_cyd") != "NOT-RUN" or receipt.get("interaction_pass") is not True
            or receipt.get("model_controls_pass") is not True or receipt.get("fullscreen_restore_pass") is not True):
        raise ValueError("Windows execution receipt does not qualify this source")
    for name, minimum in (("paint_calls", 2), ("pixel_probes", 101)):
        if type(receipt.get(name)) is not int or receipt[name] < minimum:
            raise ValueError("Incomplete Windows drawing checks: " + name)
    if (type(receipt.get("mismatches")) is not int or receipt["mismatches"] != 0
            or type(receipt.get("channel_tolerance")) is not int or receipt["channel_tolerance"] != 8):
        raise ValueError("Windows drawing checks failed or changed tolerance")
    if not re.fullmatch(r"[0-9a-f]{16}", str(receipt.get("frame_hash", ""))):
        raise ValueError("Missing Windows software frame hash")

def validate_bmp(path: Path) -> None:
    data = path.read_bytes()
    if len(data) < 54 or data[:2] != b"BM" or struct.unpack_from("<I", data, 2)[0] != len(data):
        raise ValueError("Missing or incomplete Windows BMP capture")

def validate_window_proof(proof: dict, executable: Path, capture: Path, raw_receipt: Path,
                          source: str, dirty: bool = False) -> None:
    validate_native_window_receipt(proof, source[:12])
    original = load_object(raw_receipt)
    validate_native_window_receipt(original, source[:12])
    if any(key not in proof or proof[key] != value for key, value in original.items()):
        raise ValueError("Augmented proof changed the original Windows receipt")
    binding = proof.get("artifact_binding")
    if not isinstance(binding, dict) or type(binding.get("schema")) is not int or binding["schema"] != 1:
        raise ValueError("Windows proof has no executable/capture binding")
    if (any(type(binding.get(key)) is not int or binding[key] != 0 for key in ("list_exit_code", "window_exit_code"))
            or proof.get("source_dirty") is not dirty or proof.get("wrapper_status") != "PASS"):
        raise ValueError("Windows execution did not complete in the declared source state")
    identity = {"source": source[:12], "source_dirty": dirty,
                "build_identity": "VISIONS_BUILD:" + source[:12] + (":dirty" if dirty else ":clean")}
    catalog = binding.get("catalog_identity")
    if not isinstance(catalog, dict) or catalog != identity or catalog.get("source_dirty") is not dirty:
        raise ValueError("Windows list and execution identities disagree")
    before = checked_file_record(binding.get("executable_before"), "executable_before")
    after = checked_file_record(binding.get("executable_after"), "executable_after")
    if before != after or before != file_record(executable):
        raise ValueError("Windows executable changed or differs from the executed file")
    for name, path in (("capture", capture), ("native_receipt", raw_receipt)):
        if checked_file_record(binding.get(name), name) != file_record(path):
            raise ValueError("Windows proof does not bind its " + name)
    validate_bmp(capture)

def git(*args: str) -> str:
    return subprocess.check_output(["git", "-C", str(ROOT), *args], text=True).strip()

def manifest_for(folder: Path) -> dict:
    return {p.relative_to(folder).as_posix(): {"sha256": digest(p), "bytes": p.stat().st_size}
            for p in sorted(folder.rglob("*")) if p.is_file() and p != folder/"manifest.json"}

def verify(folder: Path, manifest: dict) -> None:
    for name, record in manifest["files"].items():
        path = (folder / name).resolve()
        if not path.is_relative_to(folder.resolve()) or not path.is_file():
            raise ValueError(f"Missing or invalid package path: {name}")
        if digest(path) != record["sha256"] or path.stat().st_size != record["bytes"]:
            raise ValueError(f"Package mismatch: {name}")

def elf_report(path: Path) -> dict:
    from elftools.elf.elffile import ELFFile
    with path.open("rb") as stream:
        elf = ELFFile(stream)
        sections = {s.name: int(s["sh_size"]) for s in elf.iter_sections() if s["sh_flags"] & 2 and s["sh_size"]}
        sampler={}
        symbols=elf.get_section_by_name(".symtab")
        expected={"_ZN7visions5board12_GLOBAL__N_14tickEj":"code","_ZN7visions5board12_GLOBAL__N_15tick0Ev":"code",
                  "_ZN7visions5board12_GLOBAL__N_15tick1Ev":"code","xTaskGetCurrentTaskHandle":"code",
                  "_ZN7visions5board12_GLOBAL__N_14idleE":"data","_ZN7visions5board12_GLOBAL__N_18countersE":"data"}
        if symbols:
            for symbol in symbols.iter_symbols():
                if symbol.name not in expected:continue
                section=elf.get_section(symbol["st_shndx"]).name
                correct=section.startswith(".iram") if expected[symbol.name]=="code" else section.startswith(".dram")
                sampler[symbol.name]={"section":section,"address":hex(symbol["st_value"]),"bytes":symbol["st_size"],"internal_memory":correct}
        if set(sampler)!=set(expected) or not all(item["internal_memory"] for item in sampler.values()):
            raise ValueError("Final ELF does not establish CPU sampler code/data in internal memory")
    return {"allocated_sections": sections,
            "static_dram_bytes": sum(sections.get(n, 0) for n in (".dram0.data", ".dram0.bss", ".noinit")),
            "cpu_sampler_internal_memory": {"pass":True,"symbols":sampler},
            "dynamic_heap": "Runtime arena, DMA strips, driver and task allocations are additional; physical NOT-RUN."}

def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--native", type=Path)
    parser.add_argument("--firmware", type=Path)
    parser.add_argument("--window-proof", type=Path)
    parser.add_argument("--rebuild-proof", type=Path)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--allow-dirty", action="store_true")
    args = parser.parse_args()
    if not args.native and not args.firmware: parser.error("At least one build output is required")
    if args.window_proof and not args.native: parser.error("--window-proof requires --native")
    if args.rebuild_proof and not args.firmware: parser.error("--rebuild-proof requires --firmware")
    if not args.allow_dirty:
        if args.native and not args.window_proof:
            parser.error("Native qualification requires --window-proof; --allow-dirty selects an unqualified local package")
        if args.firmware and not args.rebuild_proof:
            parser.error("Firmware qualification requires --rebuild-proof; --allow-dirty selects an unqualified local package")
    dirty = bool(git("status", "--porcelain", "--untracked-files=normal"))
    if dirty and not args.allow_dirty:
        raise SystemExit("Commit source before packaging, or use --allow-dirty for an explicitly unqualified local package")
    out = args.out.resolve()
    if out.exists() and any(out.iterdir()): raise SystemExit("Output directory must be empty to prevent stale files")
    out.mkdir(parents=True, exist_ok=True)
    sha = git("rev-parse", "HEAD")
    expected_identity=("VISIONS_BUILD:"+sha[:12]+(":dirty" if dirty else ":clean")).encode("ascii")
    for binary in ([args.native] if args.native else [])+([args.firmware/"firmware.bin"] if args.firmware else []):
        if expected_identity not in binary.read_bytes():raise ValueError(f"Build identity is stale or unqualified: {binary}. Rebuild this exact source before packaging.")
    window_proof = rebuild_proof = None
    if args.window_proof:
        window_proof = load_object(args.window_proof)
        capture = args.window_proof.with_suffix("")
        raw_receipt = capture.with_name(capture.name + ".raw.json")
        validate_window_proof(window_proof, args.native, capture, raw_receipt, sha, dirty)
    if args.rebuild_proof:
        rebuild_proof = load_object(args.rebuild_proof)
        validate_rebuild_proof(rebuild_proof, args.firmware, sha)
    for name in ("README.md", "platformio.ini", "partitions.csv", "LICENSE_STATUS.md", "THIRD_PARTY_NOTICES.md"):
        if (ROOT / name).is_file(): shutil.copy2(ROOT / name, out / name)
    shutil.copytree(ROOT / "docs", out / "docs", ignore=shutil.ignore_patterns("gallery", "*.png", "*.gif"))
    shutil.copytree(ROOT / "third_party" / "notices", out / "third_party" / "notices")
    tools = out / "tools"
    tools.mkdir()
    for name in ("evaluate.py", "analyse_capture.py", "verify_delivery.py", "package.py", "requirements-evaluator.txt"):
        path = ROOT / "tools" / name
        if path.exists(): shutil.copy2(path, tools / name)
    if args.native:
        shutil.copy2(args.native, out / args.native.name)
        (out / "Open-Visions.cmd").write_bytes(b'@echo off\r\ncd /d "%~dp0"\r\n"visions.exe" window\r\nif errorlevel 1 pause\r\n')
    if args.window_proof:
        folder=out/"qualification";folder.mkdir(exist_ok=True)
        shutil.copy2(args.window_proof,folder/"windows-window.bmp.json")
        shutil.copy2(capture,folder/"windows-window.bmp")
        shutil.copy2(raw_receipt,folder/"windows-window.bmp.raw.json")
        # Validate the copied proof against the copied artifacts too: a build or
        # test changing its input files during packaging must not be admitted.
        validate_window_proof(load_object(folder/"windows-window.bmp.json"), out/args.native.name,
                              folder/"windows-window.bmp", folder/"windows-window.bmp.raw.json", sha, dirty)
    if args.rebuild_proof:
        folder=out/"qualification";folder.mkdir(exist_ok=True)
        shutil.copy2(args.rebuild_proof,folder/"firmware-reproducibility.json")
    resources = None
    if args.firmware:
        firmware = out / "firmware"
        firmware.mkdir()
        for name in FIRMWARE_FILES:
            path = args.firmware / name
            if not path.is_file(): raise SystemExit(f"Required build output missing: {path}")
            shutil.copy2(path, firmware / name)
        if args.rebuild_proof:
            validate_rebuild_proof(load_object(out/"qualification/firmware-reproducibility.json"), firmware, sha)
        resources = elf_report(firmware / "firmware.elf")
        (out / "resource-report.json").write_text(json.dumps(resources, indent=2) + "\n", encoding="utf-8")
    subprocess.run(["git", "-C", str(ROOT), "archive", "--format=zip", "--output", str(out / "source.zip"), "HEAD"], check=True)
    manifest = {
        "schema": 1, "product": "CYD-VISI0NS", "mission": "VISIONS-FOUNDATION-001",
        "source_commit": sha, "source_dirty": dirty, "source_archive_matches_worktree": not dirty,
        "local_unqualified": bool(args.allow_dirty),
        "disposition": "DRAFT/HOLD", "physical_qualification": "NOT-RUN", "owner_visual_acceptance": "PENDING",
        "hardware": {"board": "ESP32-2432S028R", "chip": "classic dual-core ESP32", "width": 320, "height": 240,
                     "panel": "ILI9341", "rotation": 5, "lcd_spi_hz": 40000000, "cpu_mhz": 240,
                     "flash_hz": 40000000, "flash_bytes": 4194304, "requires_psram": False,
                     "application_offset": 65536, "application_capacity": 3145728},
        "dependencies": {"platformio": "6.1.18", "espressif32": "7.1.3", "arduino_framework": "4.20017.260907+sha.dcc1105b",
                         "xtensa_gcc": "8.4.0+2021r2-patch5", "esptool_package": "2.41100.260830",
                         "LovyanGFX": "1.2.32", "XPT2046_Touchscreen": "d57f64c8b5f2bc5b8d10d121550806eeff7b06d9"},
        "resources": resources, "files": manifest_for(out)}
    if args.firmware:
        manifest["installation_images"]=[{"offset":offset,"file":"firmware/"+name} for offset,name in
            ((0x1000,"bootloader.bin"),(0x8000,"partitions.bin"),(0xe000,"boot_app0.bin"),(0x10000,"firmware.bin"))]
    (out / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    verify(out, manifest)
    print(json.dumps({"package": str(out), "source": sha, "files": len(manifest["files"]), "source_dirty": dirty}))

if __name__ == "__main__": main()
