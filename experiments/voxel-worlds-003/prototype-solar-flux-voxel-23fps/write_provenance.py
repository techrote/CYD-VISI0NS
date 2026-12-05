from __future__ import annotations

import hashlib
from importlib import metadata
import importlib.util
import json
import platform
import subprocess
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
FILES = (
    "include/visions/scene.h",
    "include/visions/population/common.h",
    "src/population/sine.cpp",
    "src/population/solar_flux_voxel.cpp",
    "src/population/solar_flux_voxel.h",
    "src/population/solar_flux_voxel_tables.h",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/render.py",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/test_render.py",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/render_presets.py",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/export_target_tables.py",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/write_provenance.py",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/README.md",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/target-port.md",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/target_tables.h",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/material-64x64-4bpp.bin",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/inside-mask-80x60-1bpp.bin",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/preview.png",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/preset-0.png",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/preset-1.png",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/preset-2.png",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/preset-atlas.png",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/motion.gif",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/orbit-contact-sheet.png",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/work-counts.json",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/work-counts-presets.json",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/path-work-counts.py",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/path-work-counts.json",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/cross-review-001.md",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/native-parity-001/CMakeLists.txt",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/native-parity-001/parity_harness.cpp",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/native-parity-001/solar_flux_voxel_baseline.cpp",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/native-parity-001/native-parity-check-001.txt",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/native-parity-001/xtensa-syntax-only.txt",
    "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/native-parity-001/README.md",
)


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def git(*args: str) -> str:
    result = subprocess.run(
        ["git", *args], cwd=ROOT, check=True, capture_output=True, text=True
    )
    return result.stdout.strip()


spec = importlib.util.spec_from_file_location("solar_flux_renderer", HERE / "render.py")
renderer = importlib.util.module_from_spec(spec)
assert spec.loader is not None
spec.loader.exec_module(renderer)

files = {name: sha256(ROOT / name) for name in FILES}
payload = {
    "schema": 1,
    "scene_id": "solarflux",
    "implementation": "isolated unregistered native-resolution Scene candidate",
    "base_git_commit": git("rev-parse", "HEAD"),
    "branch": git("branch", "--show-current"),
    "source_changes_committed": False,
    "target": {
        "board": "classic ESP32 CYD; no board access in this workstream",
        "resolution": "320x240 RGB565 direct scanline generation",
        "clock_assumption": "CPU 240 MHz, LCD SPI 40 MHz for later matched comparison",
        "engineering_gate": "every post-warmup full-frame interval <= 50000 us in all three presets",
        "xtensa_syntax_only": {
            "compiler": "xtensa-esp32-elf-g++ (crosstool-NG esp-2021r2-patch5) 8.4.0",
            "command": "xtensa-esp32-elf-g++ -std=gnu++17 -O2 -DVISIONS_ESP32=1 -DLGFX_USE_V1 -I include -I src/population -fsyntax-only src/population/solar_flux_voxel.cpp",
            "result": "PASS; separate -Wall -Wextra -Wconversion -Werror=conversion audit also passed; see native-parity-001/xtensa-syntax-only.txt",
            "full_target_build": False,
        },
        "native_parity": "PASS; frozen baseline and candidate matched state/pixels over 192 updates per preset in full-row and irregular-span modes; all 113 accepted horizon rows and the immediate setter passed",
        "path_work_model": "192 frames per preset; full-width path-mask checks 307200->960; clipped filament-y candidate and cached far-side mask counts are in path-work-counts.json; operation counts do not establish timing",
        "fps_gate_qualified": False,
        "firmware_sha256": None,
        "physical_tested": False,
        "serial_or_COM_accessed": False,
    },
    "host_evidence": {
        "model": "deterministic integer fixed-point Python renderer",
        "python": platform.python_version(),
        "pillow": metadata.version("Pillow"),
        "preview_sha256": files[
            "experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/preview.png"
        ],
        "host_tests": "test_render.py passed for all three presets; no target timing inference",
        "exact_silhouette_mask_errors": 0,
        "split_radial_term_max_error": 1,
        "read_only_target_table_bytes_authored": 3793,
        "target_scene_state_bytes": 5248,
        "declared_arena_bytes": 5248,
    },
    "sha256": files,
}
(HERE / "provenance.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
sum_lines = [f"{digest}  {name}" for name, digest in sorted(files.items())]
sum_lines.append(f"{sha256(HERE / 'provenance.json')}  experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/provenance.json")
(HERE / "SHA256SUMS.txt").write_text("\n".join(sum_lines) + "\n", encoding="utf-8")
print(f"wrote {HERE / 'provenance.json'} and {HERE / 'SHA256SUMS.txt'}")
