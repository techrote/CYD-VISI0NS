#!/usr/bin/env python3
"""Hash v2m source inputs and local build/evidence outputs."""
from __future__ import annotations

import hashlib
import json
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[5]
REL = "experiments/voxel-worlds-003/prototype-stormglass-v2x/v2m"
INPUTS = [
    f"{REL}/.gitignore",
    f"{REL}/README.md",
    f"{REL}/src/stormglass_v2m.cpp",
    f"{REL}/src/stormglass_v2m.h",
    f"{REL}/tools/build-host.cmd",
    f"{REL}/tools/run-previews.cmd",
    f"{REL}/tools/render_preview.cpp",
    f"{REL}/tools/preview.py",
    f"{REL}/tools/provenance.py",
    f"{REL}/platformio.v2m-probe.ini",
    f"{REL}/target_src/probe.cpp",
    "include/visions/scene.h",
    "include/visions/population/common.h",
    "include/visions/population/voxel_projection.h",
    "include/visions/population/signed_quotient_stepper.h",
    "include/visions/compute.h",
    "src/population/worlds.cpp",
    "tests/population/test_voxel_renaissance.cpp",
    "tests/population/benchmark_voxel_renaissance.cpp",
    "docs/PERFORMANCE.md",
    "experiments/voxel-worlds-001/evidence/native-rendering-renaissance-001/final-physical-campaign-002/PHYSICAL-QUALIFICATION.md",
]


def sha(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def entry(relative: str, description: str) -> dict[str, object]:
    path = ROOT / relative
    return {"path": relative.replace("\\", "/"), "bytes": path.stat().st_size,
            "sha256": sha(path), "description": description}


def git(args: list[str]) -> str:
    return subprocess.check_output(["git", *args], cwd=ROOT, text=True).strip()


def main() -> None:
    input_rows = []
    for relative in sorted(INPUTS):
        path = ROOT / relative
        input_rows.append({"path": relative.replace("\\", "/"),
                           "bytes": path.stat().st_size, "sha256": sha(path)})
    tree_body = "".join(f"{row['path']}\t{row['sha256']}\n" for row in input_rows)
    tree_hash = hashlib.sha256(tree_body.encode("utf-8")).hexdigest()

    output_root = ROOT / REL
    previews = sorted((output_root / "evidence" / "previews").glob("*.png"))
    artifacts = [
        entry(f"{REL}/build/stormglass_v2m_preview.exe", "MSVC host audition and parity tool; locally generated, build directory ignored"),
        entry(f"{REL}/target-build/v2m-probe/firmware.elf", "Generic ESP32 compile/link-only probe ELF; not a production app and not flashed"),
        entry(f"{REL}/target-build/v2m-probe/firmware.bin", "Generic ESP32 compile/link-only probe binary; not flashed"),
        entry(f"{REL}/evidence/host-build-001.log", "MSVC host build log"),
        entry(f"{REL}/evidence/host-replay-001.log", "20 deterministic route/control replays with exact direct-reference parity"),
        entry(f"{REL}/evidence/target-build-001.log", "PlatformIO generic ESP32 probe build log"),
    ]
    for path in previews:
        relative = path.relative_to(ROOT).as_posix()
        artifacts.append(entry(relative, "Host-rendered native 320x240 preview; not an LCD capture"))
    manifest = output_root / "evidence" / "previews" / "preview-manifest.json"
    artifacts.append(entry(manifest.relative_to(ROOT).as_posix(), "Deterministic frame hashes, parameters and source-work counters"))

    data = {
        "scene": "Stormglass v2m — Amber Shear",
        "status": "isolated native host prototype; target compile/link probe only; not registered or physically qualified",
        "git": {
            "branch": git(["branch", "--show-current"]),
            "checkout_head": git(["rev-parse", "HEAD"]),
            "pr27_merge_commit": "8a5cab55e814993361ba0aa3724746eacaa110a4",
            "scope": "v2m-specific inputs listed below; no registry integration, hardware or serial access",
        },
        "reference": {
            "pull_request": "https://github.com/techrote/CYD-VISI0NS/pull/27",
            "techniques": ["voxelVisible", "voxelDivideByDepth", "voxelLastDepth", "voxelFog", "detail::SignedQuotientStepper"],
            "integrated_o3_context": "48 cohorts / 4608 frames; pooled median 20.74 FPS; worst interval 55.169 ms; zero samples met 28 FPS. Exact-image scope belongs to PR #27 and is not transferred to this prototype.",
        },
        "input_tree_fingerprint_sha256": tree_hash,
        "fingerprint_rule": "SHA-256 of sorted repo-relative path + TAB + individual input SHA-256 lines, UTF-8, LF terminated.",
        "inputs": input_rows,
        "toolchains": {
            "host": "MSVC 19.38.33145.0 x64, C++17 /O2 /W4 /fp:precise",
            "python": subprocess.check_output(["python", "--version"], text=True).strip(),
            "target_probe": "PlatformIO Espressif32 7.1.3 / Arduino ESP32 2.0.17 / Xtensa GCC 8.4.0 / generic esp32dev",
        },
        "host_validation": {
            "result": "PASS; 20 cases (12 route views, 6 isolated control endpoints, 2 extended route samples); deterministic optimized/reference replays all equal in state hash and full RGB565 pixels",
            "canvas": "native 320x240; Ember palette for previews; no scaling, HUD or text",
            "arena_bytes": 101376,
            "maximum_projection_visits": 13440,
            "reference_comparison": "Straight signed division and per-row fog versus PR #27 SignedQuotientStepper plus per-span fog variants; exact image/state parity in every case.",
        },
        "sample_operation_counts": {
            "preset": "Saffron Divide",
            "frame": 64,
            "projection_visits": 12854,
            "accepted_spans": 4965,
            "reference_signed_row_divisions": 57884,
            "optimized_stepper_spans": 4965,
            "reference_fog_evaluations": 57884,
            "optimized_fog_evaluations": 19860,
            "note": "Source-operation counts and one-run desktop timings are not target-cycle estimates or FPS.",
        },
        "target_probe": {
            "result": "PASS compile and link; probe factory-constructs/deletes the scene but does not init or render it",
            "static_ram_bytes": 21032,
            "flash_bytes": 242701,
            "scope": "Generic minimal Arduino probe/framework totals, not CYD production image size or free runtime heap.",
            "physical": "NOT RUN; no board/serial access and no FPS claim.",
        },
        "artifacts": artifacts,
    }
    destination = output_root / "evidence" / "source-provenance.json"
    destination.parent.mkdir(parents=True, exist_ok=True)
    destination.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")
    print(f"wrote {destination.relative_to(ROOT)}")
    print(f"input-tree-fingerprint={tree_hash}")
    print(f"inputs={len(input_rows)} artifacts={len(artifacts)} previews={len(previews)}")


if __name__ == "__main__":
    main()
