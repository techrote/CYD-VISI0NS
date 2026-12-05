"""Write source, host-preview, and physical-qualification provenance."""
from __future__ import annotations

import hashlib
import json
from pathlib import Path
import subprocess

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
TARGET_SOURCE = "../../../../src/population/verdant_sink_voxel.cpp"
PHYSICAL_REPORT = "../../evidence/voxel-scene-29fps-001/scene-trio-stress-spatial-fix-001/analysis/PHYSICAL-RESULTS-001.md"
FILES = [
    "README.md", "CMakeLists.txt", ".gitignore", "jungle_scene.h",
    "jungle_scene.cpp", "preview.cpp", "make_gallery.py", "make_manifest.py",
    "host-run-001.txt", "evidence/spatial-coherence-after-002/host-run-002.txt",
    TARGET_SOURCE, PHYSICAL_REPORT,
    "previews/mosslight.ppm", "previews/amberbreak.ppm", "previews/deep-cyan.ppm",
    "previews/camera-low.ppm", "previews/camera-mid.ppm", "previews/camera-high.ppm",
    "previews/horizon-row-32.ppm", "previews/horizon-row-60.ppm",
    "previews/horizon-row-112.ppm", "previews/mosslight-repeat.ppm",
    "previews/jungle-comparison.png", "previews/motion/verdant-sink-motion.gif",
]
FILES.extend(f"previews/motion/frame-{frame}.ppm" for frame in range(160, 172))

def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()

head = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
files = {name: {"bytes": (HERE / name).stat().st_size, "sha256": sha256(HERE / name)} for name in FILES}
aggregate = hashlib.sha256("\n".join(f"{files[name]['sha256']}  {name}" for name in sorted(files)).encode("utf-8")).hexdigest()
manifest = {
    "schema": 2,
    "candidate": "VERDANT SINK",
    "qualification": "PHYSICALLY_STRESS_QUALIFIED_AT_12_FPS_TESTED_CONFIGURATION",
    "fps_target": "At least 12 FPS in every measured frame of the documented physical stress run",
    "repo_head": head,
    "repo_worktree_dirty": True,
    "source_layout": "host_candidate_and_separately_ported_registered_firmware_scene",
    "host_candidate": {
        "source": "jungle_scene.cpp",
        "role": "isolated native host prototype used for design audition and native preview generation",
        "is_firmware_source": False,
        "latest_run": "evidence/spatial-coherence-after-002/host-run-002.txt",
        "toolchain": "MSVC 19.38.33145, Visual Studio 2022, x64 Release /O2",
    },
    "target_firmware": {
        "source": TARGET_SOURCE,
        "scene_id": "verdantsink",
        "registered": True,
        "relationship": "separately ported target implementation; host prototype is not compiled into firmware",
    },
    "physical_qualification": {
        "report": PHYSICAL_REPORT,
        "mission_board_mac": "b8:bb:11:82:b2:24",
        "app_sha256": "cf365ff510855d192faa80e6621fcf589336c07c26123d485b7e1551ff33b16c",
        "source_tree_sha256": "375f40b016d68a6b8d29dc678a981af4c82e43d144b4c187c0e6abff053d92b1",
        "verdant_sink_cohorts": 9,
        "verdant_sink_frames": 864,
        "median_frame_us": 71676,
        "p95_frame_us": 72796,
        "maximum_frame_us": 73323,
        "slowest_observed_fps": 13.64,
        "minimum_free_heap_bytes": 127020,
        "minimum_largest_free_block_bytes": 86004,
        "all_frames_within_12_fps_deadline": True,
        "operating_point": "native 320x240 RGB565; O2; 240 MHz CPU; 40 MHz LCD SPI; 16-row window transfers; dual-core raster and compute enabled; normalized route pace and eye height 1.0; horizon row 32",
        "limits": "UART timing and firmware-rendered hashes; LCD GRAM readback is unavailable, so this does not prove panel-pixel identity or optical presentation quality. This is not multi-day endurance qualification.",
    },
    "native_output": [320, 240],
    "scene_arena_bytes": 101376,
    "max_projection_depth": 56,
    "terrain_depth_step": 2,
    "max_terrain_samples_per_frame": 6720,
    "tree_descriptors": 80,
    "max_sprites_per_frame": 24,
    "max_tree_candidates_per_frame": 80,
    "max_tree_insertion_shifts_per_frame": 1920,
    "max_sprite_pixel_writes_per_frame": 287376,
    "aggregate_sha256": aggregate,
    "files": files,
}
(HERE / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
(HERE / "SHA256SUMS.txt").write_text("".join(f"{files[name]['sha256']}  {name}\n" for name in sorted(files)), encoding="ascii")
print(json.dumps({"outcome": "MANIFEST_WRITTEN", "repo_head": head, "files": len(files), "aggregate_sha256": aggregate}, indent=2))
