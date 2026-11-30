#!/usr/bin/env python3
"""Package build outputs with source, dependency and checksum receipts."""
from __future__ import annotations
import argparse
import hashlib
import json
import shutil
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()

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
    for name in ("README.md", "platformio.ini", "partitions.csv", "LICENSE_STATUS.md", "THIRD_PARTY_NOTICES.md"):
        if (ROOT / name).is_file(): shutil.copy2(ROOT / name, out / name)
    shutil.copytree(ROOT / "docs", out / "docs", ignore=shutil.ignore_patterns("gallery", "*.png", "*.gif"))
    shutil.copytree(ROOT / "third_party" / "notices", out / "third_party" / "notices")
    tools = out / "tools"
    tools.mkdir()
    for name in ("evaluate.py", "analyse_capture.py", "requirements-evaluator.txt"):
        path = ROOT / "tools" / name
        if path.exists(): shutil.copy2(path, tools / name)
    if args.native:
        shutil.copy2(args.native, out / args.native.name)
        (out / "Open-Visions.cmd").write_bytes(b'@echo off\r\ncd /d "%~dp0"\r\n"visions.exe" window\r\nif errorlevel 1 pause\r\n')
    if args.window_proof:
        proof=json.loads(args.window_proof.read_text())
        if proof.get("pass") is not True or proof.get("source")!=sha[:12]: raise ValueError("Windows proof does not qualify this source")
        folder=out/"qualification";folder.mkdir(exist_ok=True)
        shutil.copy2(args.window_proof,folder/"windows-window.bmp.json")
        shutil.copy2(args.window_proof.with_suffix(""),folder/"windows-window.bmp")
    if args.rebuild_proof:
        proof=json.loads(args.rebuild_proof.read_text())
        if proof.get("pass") is not True or proof.get("source")!=sha: raise ValueError("Rebuild proof does not qualify this source")
        folder=out/"qualification";folder.mkdir(exist_ok=True)
        shutil.copy2(args.rebuild_proof,folder/"firmware-reproducibility.json")
    resources = None
    if args.firmware:
        firmware = out / "firmware"
        firmware.mkdir()
        for name in ("firmware.bin", "firmware.elf", "partitions.bin", "bootloader.bin", "boot_app0.bin"):
            path = args.firmware / name
            if not path.is_file(): raise SystemExit(f"Required build output missing: {path}")
            shutil.copy2(path, firmware / name)
        resources = elf_report(args.firmware / "firmware.elf")
        (out / "resource-report.json").write_text(json.dumps(resources, indent=2) + "\n", encoding="utf-8")
    subprocess.run(["git", "-C", str(ROOT), "archive", "--format=zip", "--output", str(out / "source.zip"), "HEAD"], check=True)
    manifest = {
        "schema": 1, "product": "CYD-VISI0NS", "mission": "VISIONS-FOUNDATION-001",
        "source_commit": sha, "source_dirty": dirty, "source_archive_matches_worktree": not dirty,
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
