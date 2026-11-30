#!/usr/bin/env python3
"""Combine matching, verified Windows, firmware and visual-review artifacts."""
from __future__ import annotations
import argparse
import json
import shutil
import zipfile
from pathlib import Path
from package import manifest_for, verify

def load_package(folder: Path) -> dict:
    manifest=json.loads((folder/"manifest.json").read_text())
    verify(folder,manifest)
    if manifest.get("source_dirty") is not False or manifest.get("local_unqualified") is not False or manifest.get("disposition")!="DRAFT/HOLD":
        raise ValueError("Only clean Draft/HOLD packages may enter the evaluator bundle")
    return manifest

def copy_package(source: Path,target: Path,manifest: dict):
    for name in manifest["files"]:
        a,b=source/name,target/name;b.parent.mkdir(parents=True,exist_ok=True)
        if b.exists():
            if a.read_bytes()!=b.read_bytes():raise ValueError(f"Conflicting package member {name}")
        else:shutil.copy2(a,b)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--windows",type=Path,required=True)
    parser.add_argument("--firmware",type=Path,required=True)
    parser.add_argument("--gallery",type=Path,required=True)
    parser.add_argument("--experiments",type=Path)
    parser.add_argument("--out",type=Path,required=True)
    parser.add_argument("--archive",type=Path,required=True)
    args=parser.parse_args()
    windows,firmware=load_package(args.windows),load_package(args.firmware)
    if windows["source_commit"]!=firmware["source_commit"]:raise ValueError("Source mismatch between native and firmware artifacts")
    gallery=json.loads((args.gallery/"manifest.json").read_text())
    if gallery.get("source")!=windows["source_commit"][:12] or gallery.get("source_dirty") is not False or gallery.get("physical_qualification")!="NOT-RUN":
        raise ValueError("Gallery does not match this source and evidence scope")
    if args.out.exists() and any(args.out.iterdir()):raise ValueError("Output must be empty")
    args.out.mkdir(parents=True,exist_ok=True)
    copy_package(args.windows,args.out,windows);copy_package(args.firmware,args.out,firmware)
    shutil.copytree(args.gallery,args.out/"gallery")
    if args.experiments:
        for path in args.experiments.iterdir():
            if path.resolve()==args.gallery.resolve():continue
            destination=args.out/"experiments"/path.name
            destination.parent.mkdir(exist_ok=True)
            if path.is_file():
                shutil.copy2(path,destination)
            elif path.is_dir():
                shutil.copytree(path,destination)
    folder=args.out/"qualification";folder.mkdir(exist_ok=True)
    for name,manifest in (("windows-package",windows),("firmware-package",firmware)):
        (folder/(name+".json")).write_text(json.dumps(manifest,indent=2)+"\n")
    (args.out/"Open-Gallery.cmd").write_bytes(b'@echo off\r\nstart "" "%~dp0gallery\\index.html"\r\n')
    for title, name in (("Morphogen", "morphology"), ("Fluid", "fluid")):
        if not (args.out/"experiments"/name/"index.html").is_file():
            raise ValueError(f"Missing {title} comparison gallery")
        (args.out/f"Compare-{title}.cmd").write_bytes(
            f'@echo off\r\nstart "" "%~dp0experiments\\{name}\\index.html"\r\n'.encode("ascii"))
    (args.out/"START-HERE.md").write_text(
        "# CYD-VISI0NS owner evaluator\n\n"
        "Disposition: **DRAFT/HOLD**. Physical CYD qualification is **NOT-RUN**.\n\n"
        "1. Extract this entire ZIP into one folder. Open `Open-Gallery.cmd` for all specimens and presets.\n"
        "2. Open `Open-Visions.cmd` for the interactive Windows instrument. Arrow keys change scenes; P changes presets; C changes palette; Space pauses; drag changes the two parameters; M switches the MORPHOGEN/FLUID numerical model; F1 shows all controls.\n"
        "3. Read `docs/PHYSICAL-EVALUATION.md` before connecting a CYD. The guide separates identity checks, explicit installation and finite measurements.\n"
        "4. With Python 3.10 or newer, run `python tools/verify_delivery.py` in this pristine extracted folder to verify every delivered file and its execution/rebuild/gallery bindings. This offline command needs no third-party Python packages and does not connect hardware. Keep later captures outside this folder so its inventory remains unchanged. `manifest.json` records the source, dependencies and file hashes; `qualification/` holds the execution receipts.\n"
        "5. Preserve full failed captures as well as successful ones. Visual acceptance and physical display/touch/memory/endurance gates remain for the owner.\n\n"
        "`Compare-Morphogen.cmd` and `Compare-Fluid.cmd` open the matched numerical-model comparison galleries. `experiments/interference-motion/` contains boundary-error replays and deliberately slowed review clips; `experiments/projection-spectrum.csv` records the pressure solver's frequency-dependent residuals. These are native numerical observations, not physical speed measurements.\n\n"
        "`firmware/firmware.bin` is the application image for address 0x10000 with the included partition layout. The guide offers app-only installation for a matching layout and an explicitly selected full installation for a different layout. No script runs an installation automatically.\n\n"
        "`source.zip` contains the complete corresponding source. Host benchmark observations in `experiments/` are not target performance measurements.\n",encoding="utf-8")
    manifest=dict(firmware)
    manifest.update(kind="combined-windows-cyd-evaluator",visual_scenes=len(gallery["scenes"]),visual_presets=len(gallery["frames"]),
                    native_window_execution="PASS",firmware_independent_rebuild="PASS",files=manifest_for(args.out))
    # A combined receipt never infers qualification merely from artifact names.
    for path in (folder/"windows-window.bmp.json",folder/"firmware-reproducibility.json"):
        if json.loads(path.read_text()).get("pass") is not True:raise ValueError("Missing successful execution/rebuild proof")
    (args.out/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")
    verify(args.out,manifest)
    args.archive.parent.mkdir(parents=True,exist_ok=True)
    with zipfile.ZipFile(args.archive,"w",compression=zipfile.ZIP_DEFLATED,compresslevel=9) as archive:
        for path in sorted(args.out.rglob("*")):
            if path.is_file():archive.write(path,"CYD-VISI0NS/"+path.relative_to(args.out).as_posix())
    print(json.dumps({"archive":str(args.archive),"source":manifest["source_commit"],"files":len(manifest["files"]),"bytes":args.archive.stat().st_size}))

if __name__=="__main__":main()
