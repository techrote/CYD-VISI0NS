#!/usr/bin/env python3
"""Verify an extracted owner evaluator without executing firmware or connecting hardware."""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path, PurePosixPath

sys.dont_write_bytecode = True
from package import (checked_file_record, file_record, load_object,
                     validate_rebuild_proof, validate_window_proof, verify)


def check_inventory(folder: Path, manifest: dict) -> int:
    """Require a pristine, portable extraction and verify every declared byte."""
    records = manifest.get("files")
    if not isinstance(records, dict) or not records:
        raise ValueError("Delivery manifest has no file inventory")
    folded = set()
    for name, record in records.items():
        if (not isinstance(name, str) or not name or "\\" in name or ":" in name
                or "\0" in name or PurePosixPath(name).is_absolute()
                or PurePosixPath(name).as_posix() != name
                or any(part in (".", "..") for part in name.split("/"))
                or name == "manifest.json"):
            raise ValueError("Invalid delivery member: " + repr(name))
        if name.casefold() in folded:
            raise ValueError("Case-colliding delivery member: " + name)
        folded.add(name.casefold())
        checked_file_record(record, name)
        path = folder / name
        while path != folder:
            if path.is_symlink():
                raise ValueError("Delivery members must not be symbolic links: " + name)
            path = path.parent
    present = {p.relative_to(folder).as_posix() for p in folder.rglob("*")
               if p.is_file() and p != folder / "manifest.json"}
    if present != set(records):
        raise ValueError("Delivery inventory mismatch; missing=" + repr(sorted(set(records)-present))
                         + "; extra=" + repr(sorted(present-set(records))))
    verify(folder, manifest)
    return len(records)


def verify_delivery(folder: Path) -> dict:
    folder = folder.resolve()
    manifest = load_object(folder / "manifest.json")
    if (type(manifest.get("schema")) is not int or manifest["schema"] != 1
            or manifest.get("kind") != "combined-windows-cyd-evaluator"
            or manifest.get("product") != "CYD-VISI0NS"
            or manifest.get("mission") != "VISIONS-FOUNDATION-001"
            or manifest.get("source_dirty") is not False
            or manifest.get("source_archive_matches_worktree") is not True
            or manifest.get("local_unqualified") is not False
            or manifest.get("disposition") != "DRAFT/HOLD"
            or manifest.get("physical_qualification") != "NOT-RUN"):
        raise ValueError("Manifest is not a clean Draft/HOLD foundation evaluator")
    source = manifest.get("source_commit")
    if not isinstance(source, str) or not re.fullmatch(r"[0-9a-f]{40}", source):
        raise ValueError("Missing complete source revision")
    count = check_inventory(folder, manifest)
    q = folder / "qualification"
    validate_rebuild_proof(load_object(q / "firmware-reproducibility.json"), folder / "firmware", source)
    validate_window_proof(load_object(q / "windows-window.bmp.json"), folder / "visions.exe",
                          q / "windows-window.bmp", q / "windows-window.bmp.raw.json", source)
    marker = ("VISIONS_BUILD:" + source[:12] + ":clean").encode("ascii")
    for name in ("visions.exe", "firmware/firmware.bin"):
        if marker not in (folder / name).read_bytes():
            raise ValueError("Delivered binary lacks the declared clean source marker: " + name)
    for name in ("windows-package.json", "firmware-package.json"):
        package = load_object(q / name)
        if (package.get("source_commit") != source or package.get("source_dirty") is not False
                or package.get("local_unqualified") is not False
                or package.get("disposition") != "DRAFT/HOLD"):
            raise ValueError("Constituent package identity disagrees: " + name)
        verify(folder, package)
    gallery = load_object(folder / "gallery/manifest.json")
    if (gallery.get("source") != source[:12] or gallery.get("source_dirty") is not False
            or gallery.get("physical_qualification") != "NOT-RUN"
            or gallery.get("build_identity") != marker.decode("ascii")):
        raise ValueError("Gallery identity or qualification scope disagrees")
    scenes, frames, animations = (gallery.get(key) for key in ("scenes", "frames", "animations"))
    if (not all(isinstance(x, list) and x for x in (scenes, frames, animations))
            or len(scenes) != manifest.get("visual_scenes")
            or len(frames) != manifest.get("visual_presets") or len(animations) != len(scenes)):
        raise ValueError("Gallery population differs from delivery manifest")
    for frame in frames:
        if (frame.get("source") != source[:12] or frame.get("source_dirty") is not False
                or frame.get("build_identity") != marker.decode("ascii")):
            raise ValueError("Gallery frame identity disagrees")
        path = "gallery/" + str(frame.get("file"))
        if path not in manifest["files"] or manifest["files"][path]["sha256"] != frame.get("png_sha256"):
            raise ValueError("Gallery PNG is not bound to its render receipt: " + path)
    for animation in animations:
        path = "gallery/" + str(animation.get("file"))
        if (animation.get("lossless_rgb_verified") is not True or path not in manifest["files"]
                or manifest["files"][path]["sha256"] != animation.get("sha256")):
            raise ValueError("Gallery animation binding disagrees: " + path)
    browser_dir = folder / "experiments/gallery-browser"
    browser = load_object(browser_dir / "gallery-browser.json")
    if (browser.get("pass") is not True or browser.get("source") != source[:12]
            or browser.get("source_dirty") is not False or browser.get("physical_cyd") != "NOT-RUN"
            or browser.get("evidence") != "offline-gallery-browser-execution"
            or browser.get("scenes") != len(scenes)
            or browser.get("offline_images_loaded") is not True
            or browser.get("reduced_motion_default") != "stills"
            or browser.get("motion_toggle") != "PASS" or browser.get("mobile_overflow") is not False
            or browser.get("javascript_errors") != []):
        raise ValueError("Offline browser qualification is incomplete or belongs to another source")
    screenshots = browser.get("files")
    if not isinstance(screenshots, dict) or set(screenshots) != {"gallery-desktop.png", "gallery-mobile.png"}:
        raise ValueError("Offline browser qualification lacks both captured viewports")
    for name, record in screenshots.items():
        if checked_file_record(record, name) != file_record(browser_dir / name):
            raise ValueError("Browser screenshot binding disagrees: " + name)
    return {"schema": 1, "evidence": "offline-delivery-integrity-and-proof-binding", "pass": True,
            "source": source, "files_verified": count, "scenes": len(scenes), "presets": len(frames),
            "firmware_rebuild_files": 5, "windows_proof": "PASS", "gallery_browser_proof": "PASS",
            "disposition": "DRAFT/HOLD", "physical_cyd": "NOT-RUN",
            "scope": "File integrity and existing receipt bindings; does not rerun builds, windows or hardware tests."}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--folder", type=Path, default=Path(__file__).resolve().parents[1],
                        help="Pristine extracted CYD-VISI0NS folder (defaults to this script's parent project)")
    args = parser.parse_args()
    try:
        result = verify_delivery(args.folder)
    except (OSError, ValueError, KeyError, TypeError) as error:
        print(json.dumps({"schema": 1, "pass": False, "error": str(error), "physical_cyd": "NOT-RUN"}))
        return 1
    print(json.dumps(result, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
