#!/usr/bin/env python3
"""Bit-exact RGB565 comparison of the pre-optimization and optimized scenes."""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import shutil
import subprocess
from pathlib import Path
from struct import unpack

from PIL import Image

W, H, FRAME_BYTES = 320, 240, 320 * 240 * 2
ROW = re.compile(r"preset=(\d+) frame=(\d+) state=0x([0-9a-f]+) samples=(\d+) horizon=(\d+)")


def executable(build: Path, name: str) -> Path:
    for path in (build / "Release" / f"{name}.exe", build / f"{name}.exe",
                 build / "Release" / name, build / name):
        if path.exists():
            return path
    raise FileNotFoundError(f"could not find {name} under {build}")


def capture(exe: Path, output: Path, horizon: int | None = None) -> list[dict]:
    output.mkdir(parents=True, exist_ok=True)
    command = [str(exe), str(output)]
    if horizon is not None:
        command.append(str(horizon))
    result = subprocess.run(command, check=True, capture_output=True, text=True)
    (output / "stdout.txt").write_text(result.stdout, encoding="utf-8")
    rows = []
    for line in result.stdout.splitlines():
        match = ROW.fullmatch(line.strip())
        if match:
            preset, frame, state, samples, horizon = match.groups()
            rows.append({"preset": int(preset), "frame": int(frame), "state_hash": state,
                         "projection_samples": int(samples), "horizon_row": int(horizon)})
    if len(rows) != 3 * 37:
        raise RuntimeError(f"expected 111 frame records, got {len(rows)}")
    return rows


def capture_paused_horizon(exe: Path, output: Path, previews: Path) -> list[dict]:
    output.mkdir(parents=True, exist_ok=True)
    result = subprocess.run([str(exe), str(output)], check=True, capture_output=True, text=True)
    (output / "stdout.txt").write_text(result.stdout, encoding="utf-8")
    rows = [json.loads(line) for line in result.stdout.splitlines() if line.startswith("{")]
    if len(rows) != 3 or any(not row.get("passed") for row in rows):
        raise RuntimeError(f"paused horizon callback checks failed: {result.stdout}")
    for row in range(2):
        for preset in range(3):
            name = "default" if row == 0 else "paused-h32"
            raw = (output / f"p{preset}-{name}.rgb565").read_bytes()
            if len(raw) != FRAME_BYTES:
                raise RuntimeError(f"unexpected paused-horizon capture size for preset {preset}/{name}")
            write_preview(raw, previews / f"{name}-preset-{preset}.png")
    return rows


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def sha256_file(path: Path) -> str:
    return sha256(path.read_bytes())


def write_preview(data: bytes, path: Path) -> None:
    words = unpack("<" + "H" * (W * H), data)
    rgb = bytearray(W * H * 3)
    for i, value in enumerate(words):
        r = ((value >> 11) & 31) * 255 // 31
        g = ((value >> 5) & 63) * 255 // 63
        b = (value & 31) * 255 // 31
        at = i * 3
        rgb[at:at + 3] = bytes((r, g, b))
    Image.frombytes("RGB", (W, H), bytes(rgb)).save(path)


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--build", type=Path, required=True)
    ap.add_argument("--out", type=Path, required=True)
    args = ap.parse_args()
    out = args.out.resolve()
    repo = Path(__file__).resolve().parents[3]
    source_paths = {
        "reference_cpp_with_compile_time_counter": repo / "experiments/voxel-worlds-003/prototype-canopy-voxel-optimization-001/reference/canopy_voxel_reference.cpp",
        "optimized_cpp": repo / "src/population/canopy_voxel.cpp",
        "scene_header": repo / "src/population/canopy_voxel.h",
        "sprite_asset_header": repo / "src/population/canopy_voxel_assets.h",
        "native_capture_harness": repo / "experiments/voxel-worlds-003/prototype-canopy-voxel-optimization-001/native-harness/capture.cpp",
        "native_cmake_file": repo / "experiments/voxel-worlds-003/prototype-canopy-voxel-optimization-001/native-harness/CMakeLists.txt",
        "paused_horizon_test": repo / "experiments/voxel-worlds-003/prototype-canopy-voxel-optimization-001/native-harness/paused_horizon.cpp",
        "comparison_script": Path(__file__).resolve(),
        "lab_readme": repo / "experiments/voxel-worlds-003/prototype-canopy-voxel-optimization-001/README.md",
    }
    raw_root = out / "raw-transient"
    ref_dir, opt_dir = raw_root / "reference", raw_root / "optimized"
    ref_rows = capture(executable(args.build.resolve(), "canopy_reference"), ref_dir)
    opt_rows = capture(executable(args.build.resolve(), "canopy_optimized"), opt_dir)
    paused_rows = capture_paused_horizon(
        executable(args.build.resolve(), "canopy_paused_horizon"), raw_root / "paused-horizon", out)
    horizon_runs = {}
    for horizon in (31, 32, 54, 144, 145):
        horizon_runs[horizon] = capture(
            executable(args.build.resolve(), "canopy_optimized"),
            raw_root / f"optimized-horizon-{horizon}", horizon)
    ref_by_key = {(r["preset"], r["frame"]): r for r in ref_rows}
    opt_by_key = {(r["preset"], r["frame"]): r for r in opt_rows}
    horizon_by_row = {
        horizon: {(r["preset"], r["frame"]): r for r in rows}
        for horizon, rows in horizon_runs.items()
    }
    frame_rows = []
    preview_paths = []
    per_preset = {}
    horizon_parity = {}

    for preset in range(3):
        hashes = []
        sample_counts = []
        for frame in range(37):
            key = (preset, frame)
            filename = f"p{preset}-frame-{frame:02d}.rgb565"
            ref = (ref_dir / filename).read_bytes()
            opt = (opt_dir / filename).read_bytes()
            if len(ref) != FRAME_BYTES or len(opt) != FRAME_BYTES:
                raise RuntimeError(f"unexpected frame length for {key}")
            if ref != opt:
                first = next((i for i, (a, b) in enumerate(zip(ref, opt)) if a != b), None)
                raise RuntimeError(f"output/state mismatch at {key}, first differing byte={first}")
            digest = sha256(opt)
            hashes.append(digest)
            sample_counts.append(opt_by_key[key]["projection_samples"])
            frame_rows.append({"preset": preset, "frame": frame, "rgb565_sha256": digest,
                               "reference_state_hash": ref_by_key[key]["state_hash"],
                               "optimized_state_hash": opt_by_key[key]["state_hash"],
                               "projection_samples": opt_by_key[key]["projection_samples"],
                               "baseline_variable_projection_divides": opt_by_key[key]["projection_samples"],
                               "optimized_variable_projection_divides": 0})
            if frame in (0, 36):
                image_path = out / f"preset-{preset}-frame-{frame:02d}.png"
                write_preview(opt, image_path)
                preview_paths.append(image_path)
        per_preset[str(preset)] = {
            "frames": 37,
            "unique_rgb565_frames": len(set(hashes)),
            "max_projection_samples_per_frame": max(sample_counts),
            "total_projection_samples": sum(sample_counts),
            "max_variable_projection_divides_before": max(sample_counts),
            "variable_projection_divides_after": 0,
            "bit_exact_rgb565_output_parity": True,
        }

        default_changed = 0
        explicit_54_exact = True
        clamped_bounds_exact = True
        for frame in range(1, 37):
            filename = f"p{preset}-frame-{frame:02d}.rgb565"
            base = (opt_dir / filename).read_bytes()
            explicit = (raw_root / "optimized-horizon-54" / filename).read_bytes()
            low = (raw_root / "optimized-horizon-32" / filename).read_bytes()
            low_clamped = (raw_root / "optimized-horizon-31" / filename).read_bytes()
            high = (raw_root / "optimized-horizon-144" / filename).read_bytes()
            high_clamped = (raw_root / "optimized-horizon-145" / filename).read_bytes()
            if explicit != base or horizon_by_row[54][(preset, frame)]["state_hash"] != opt_by_key[(preset, frame)]["state_hash"]:
                explicit_54_exact = False
            if (low_clamped != low
                    or high_clamped != high
                    or horizon_by_row[31][(preset, frame)]["state_hash"] != horizon_by_row[32][(preset, frame)]["state_hash"]
                    or horizon_by_row[145][(preset, frame)]["state_hash"] != horizon_by_row[144][(preset, frame)]["state_hash"]):
                clamped_bounds_exact = False
            for horizon in (32, 144):
                variant = (raw_root / f"optimized-horizon-{horizon}" / filename).read_bytes()
                if variant != base:
                    default_changed += sum(
                        1 for i in range(0, FRAME_BYTES, 2)
                        if variant[i:i + 2] != base[i:i + 2]
                    )
        if not explicit_54_exact:
            raise RuntimeError(f"explicit H54 differs from auto/default in preset {preset}")
        for horizon in (31, 32, 54, 144, 145):
            expected_row = horizon_by_row[horizon][(preset, 1)]["horizon_row"]
            expected = max(32, min(144, horizon))
            if expected_row != expected:
                raise RuntimeError(f"horizon override {horizon} was not recorded for preset {preset}")
        if not clamped_bounds_exact:
            raise RuntimeError(f"out-of-range horizon did not clamp exactly in preset {preset}")
        horizon_parity[str(preset)] = {
            "explicit_h54_matches_auto_default": explicit_54_exact,
            "rows_31_and_145_clamp_to_32_and_144": clamped_bounds_exact,
            "h32_and_h144_change_pixels_vs_default": default_changed > 0,
            "changed_pixels_across_h32_h144_frames_1_to_36": default_changed,
            "status_hash_includes_active_horizon": (
                horizon_by_row[32][(preset, 1)]["state_hash"] != opt_by_key[(preset, 1)]["state_hash"]
                and horizon_by_row[144][(preset, 1)]["state_hash"] != opt_by_key[(preset, 1)]["state_hash"]
            ),
        }

    horizon_sheet = Image.new("RGB", (W * 3, H * 3), (0, 0, 0))
    for row, horizon in enumerate((32, 54, 144)):
        for preset in range(3):
            source = raw_root / f"optimized-horizon-{horizon}" / f"p{preset}-frame-36.rgb565"
            pixels = source.read_bytes()
            image_path = out / f"horizon-{horizon}-preset-{preset}.png"
            write_preview(pixels, image_path)
            horizon_sheet.paste(Image.open(image_path), (preset * W, row * H))
    horizon_sheet.save(out / "horizon-contact-sheet.png")

    paused_sheet = Image.new("RGB", (W * 3, H * 2), (0, 0, 0))
    for preset in range(3):
        paused_sheet.paste(Image.open(out / f"paused-default-preset-{preset}.png"), (preset * W, 0))
        paused_sheet.paste(Image.open(out / f"paused-h32-preset-{preset}.png"), (preset * W, H))
    paused_sheet.save(out / "paused-horizon-contact-sheet.png")

    sheet = Image.new("RGB", (W * 3, H * 2), (0, 0, 0))
    for preset in range(3):
        sheet.paste(Image.open(out / f"preset-{preset}-frame-00.png"), (preset * W, 0))
        sheet.paste(Image.open(out / f"preset-{preset}-frame-36.png"), (preset * W, H))
    sheet.save(out / "contact-sheet.png")

    report = {
        "schema": 1,
        "comparison": "pre-optimization C++ source snapshot versus optimized C++ source",
        "resolution": [W, H],
        "frames_per_preset": 37,
        "presets": ["Mosslight Creek", "Amberbreak Shallows", "Deep Canopy Basin"],
        "camera_constants_unchanged": {"horizon_y": 54, "max_depth": 32,
                                       "maximum_tree_forward_cells": 31},
        "host_build": {
            "compiler": "MSVC 19.38.33145.0, Windows x64 Release, C++17",
            "target": "isolated native Scene harness",
            "base_git_head": subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=repo, text=True).strip(),
            "source_state": "uncommitted working tree",
        "original_uninstrumented_reference_sha256": "0F24DD1DD282D81F58AFBD757B410B1F1F772A6C4C78A9C68E785073180739EB",
        "reference_file_note": "The retained reference copy has only compile-time projection-sample counter instrumentation added; the original uninstrumented SHA-256 above is recorded from the pre-instrumentation capture.",
            "source_sha256": {name: sha256_file(path) for name, path in source_paths.items()},
            "xtensa_syntax_only": {
                "toolchain": "PlatformIO toolchain-xtensa-esp32; xtensa-esp32-elf-g++ (crosstool-NG esp-2021r2-patch5) 8.4.0",
                "command": "-std=gnu++17 -fsyntax-only -Wall -Wextra -Wpedantic -Iinclude -Isrc/population src/population/canopy_voxel.cpp",
                "also_passed_with": "-DVISIONS_CANOPY_COUNT_WORK=1",
                "firmware_image_built": False,
            },
        },
        "work_change": {
            "old_variable_projection_divides_per_depth_sample": 1,
            "new_variable_projection_divides_per_depth_sample": 0,
            "new_method": "Q18 reciprocal table indexed by depth, followed by at most one exact integer correction",
            "maximum_map_samples_per_frame": 320 * (32 - 1),
            "maximum_variable_projection_divides_removed_per_frame": 320 * (32 - 1),
            "full_frame_timing_measured": False,
        },
        "live_horizon_control": {
            "field_source": "shared FrameContext/RenderContext horizon_row; -1 selects scene default",
            "scene_default_row": 54,
            "accepted_override_row_range_inclusive": [32, 144],
            "active_row_in_status_state_hash": True,
            "per_preset_checks": horizon_parity,
            "all_horizon_changes_are_pixel_exact_for_the_selected_row": "each output is deterministic; only default/explicit-H54 equivalence is expected to be bit-identical",
        },
        "paused_horizon_callback": {
            "callback": "setHorizonRow(int16_t,const Parameters&)",
            "projection_executor": "serial; does not advance route or frame",
            "checks": paused_rows,
            "evidence_boundary": "native C++ scene lifecycle simulation; no App pause-state integration or physical runtime measured",
        },
        "strict_physical_gate": {"max_inter_present_us": 50000,
                                 "all_samples_all_presets": True,
                                 "result": "not measured; root owns physical qualification"},
        "per_preset": per_preset,
        "frames": frame_rows,
        "raw_comparison": "all 111 default reference-versus-optimized RGB565 frames matched byte-for-byte; optimized explicit-H54 matched auto. Paused callback captures were checked against horizon-change, range-clamp, and exact default-restoration assertions. Reference/optimized state hashes intentionally differ because only optimized state includes active horizon.",
        "evidence_boundary": "Native x64 scene-level output comparison only; not an Xtensa runtime benchmark, LCD capture or CYD FPS result.",
    }
    (out / "comparison-report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    shutil.rmtree(raw_root)
    print(json.dumps({"report": str(out / "comparison-report.json"),
                      "contact_sheet": str(out / "contact-sheet.png"),
                      "paused_horizon_contact_sheet": str(out / "paused-horizon-contact-sheet.png"),
                      "paused_horizon_checks": paused_rows,
                      "per_preset": per_preset}, indent=2))


if __name__ == "__main__":
    main()
