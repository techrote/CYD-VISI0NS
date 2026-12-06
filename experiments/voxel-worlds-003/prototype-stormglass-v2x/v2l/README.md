# Stormglass v2l — Lantern Gorge

**Status:** isolated native-resolution prototype. It is not in the scene registry, has not been flashed, and has no physical FPS or visual qualification. Host evidence is not a CYD performance result.

Lantern Gorge is a low forward flight along a winding river between dark, terraced basalt walls. Cyan seep falls and lantern-like mineral seams break up the cliffs; three view/palette moods provide Blue Hour, Seep Lanterns, and warm Ember Strata. Seep Lanterns raises only the seep highlight palette index, so it reads brighter without adding projection work. It uses the shared 320×240 renderer at native resolution, with no HUD, text or scaling.

![Lantern Gorge — 12 native-resolution host frames](evidence/previews/stormglass-v2l-contact-sheet.png)

The third preset now deliberately uses the Ember palette in the audition, so the warm strata is visible beside the two Tidal moods. The kernel experiment itself is unchanged: all three execution paths use the same scene data, controls and palette for any one replay.

## Scene controls and budget

`params.x` controls flight pace (0–1); `params.y` controls camera eye height (0–1). The shared horizon override accepts rows 32–144; `-1` uses the default row 118. Each control has an isolated endpoint preview, and both endpoints produce distinct native frames. The curved river route repeats through a wrapped 128×128 map.

| Scene storage | Bytes |
|---|---:|
| 128×128 height field, 8-bit | 16,384 |
| 128×128 packed 4-bit material field | 8,192 |
| Native 320×240 indexed frame | 76,800 |
| **Arena total** | **101,376** |

The projection visits at most 48 depth samples for each of 320 columns per update: **15,360 visits/frame** before early column coverage or the optimized far-depth bound. `static_assert`s enforce both the arena total and sample ceiling. The reciprocal lookup table is 386 bytes of read-only data; the sine table comes from the shared population library. Arena use does not include the scene object or platform stack/heap.

Counter-enabled instances deliberately report `supportsParallelUpdate() == false`, so benchmark instrumentation is race-free and does not add contention. An instance created without a stats sink reports parallel-update support and writes disjoint column ranges, matching the engine's column executor contract. The host operation-count comparisons are serial; they do not establish multi-core timing.

## PR #27 inspired experiment

The isolated native harness compares the following methods on identical seeded scene updates:

1. **Reference:** signed integer division and all 48 depth samples (up to the existing ceiling early-out).
2. **Visibility only:** `voxelVisible()` before material lookup plus PR #27's one-correction reciprocal quotient, with the reference depth limit.
3. **Bounded:** visibility and reciprocal quotient plus conservative `voxelLastDepth()` pruning.

The oracle and both optimized paths are compared for the full internal state hash after initialization and after every update. The final rendered RGB565 arrays are also compared byte-for-byte. A frame passes only when all three agree. The scene uses the helpers from `include/visions/population/voxel_projection.h`; PR #27's projection integration and evidence were reviewed at merge commit `8a5cab55e814993361ba0aa3724746eacaa110a4`.

The contact sheet has 12 route panels: three initialization renders at frame 0 and nine nonzero-update snapshots (frames 48, 144, and 288 in each preset). The table below aggregates the nine nonzero-update snapshots only:

| Variant | Sample visits | Quotient divisions | Material reads |
|---|---:|---:|---:|
| Reference | 20,547,387 | 20,547,387 | 20,547,387 |
| Visibility only | 20,547,387 | 3,094,623 | 3,094,623 |
| Bounded | 4,653,387 | 3,094,623 | 3,094,623 |

This is **84.94% fewer quotient divisions/material reads** with the visibility pretest and **77.35% fewer depth-sample loop visits** with the added conservative depth bound, while retaining exact host RGB565/state parity. These are operation counts for these routes, not elapsed time or FPS. The exact records and hashes are in [`preview-manifest.json`](evidence/previews/preview-manifest.json); the full replay receipt is [`host-replay-001.log`](evidence/host-replay-001.log).

PR #27's separate physical qualification had measured a 20.74 FPS median across 48 cohorts / 4,608 frames, with a worst frame interval of 55.169 ms and no 28 FPS result. That is context for the existing application and does not characterize this prototype. The best next step is an isolated device timing comparison of these three kernels, with panel transfer measured separately. Keep the optimized path only if the physical update time improves and the equal-output visual check still passes.

## Build and replay

From the repository root on Windows, with Visual Studio 2022 Build Tools, Python 3 and Pillow:

```powershell
cmd.exe /c experiments\voxel-worlds-003\prototype-stormglass-v2x\v2l\tools\build-host.cmd
python experiments\voxel-worlds-003\prototype-stormglass-v2x\v2l\tools\preview.py
```

The preview script checks exact state and pixel parity, native dimensions, projection-work ceilings, distinct route frames, distinct preset output and independent pace/eye/horizon endpoints. It generates individual previews, the contact sheet, manifest and ignored PPM intermediates. `evidence/host-build-001.log` and `evidence/host-replay-001.log` record the successful runs.

An isolated **compile-only classic ESP32 probe** is also provided. It uses the ESP32 Dev Module platform definition and matching Xtensa ESP32 compiler/toolchain used in the neighboring voxel probe. It is not a CYD application image and was never uploaded:

```powershell
python -m platformio run -d . -c experiments/voxel-worlds-003/prototype-stormglass-v2x/v2l/platformio.v2l-probe.ini -e v2l-probe
```

The compile/link completed with Xtensa GCC 8.4.0 and `-O2`. The minimal Arduino probe reported 21,032 B static RAM and 245,497 B flash in its probe image; these values do not estimate the complete Visi0ns application or runtime heap. Full output: [`target-build-001.log`](evidence/target-build-001.log).

## Provenance and limits

The implementation is private to this folder (`include/stormglass_v2l.h`, `src/stormglass_v2l.cpp`) and adds no registry entry. The worktree base was `4dbf341a60c164134a85a7b4ad572b2fc629640a`; the PR #27 commit above is its source reference. File SHA-256 values for source, toolchain config, reproducible tools, logs, manifest and previews are recorded in [`provenance-001.json`](evidence/provenance-001.json) and can be regenerated with `tools/provenance.py`. Its top-level tree fingerprint is calculated deterministically: sort the listed POSIX repository paths lexically, then concatenate UTF-8 `path`, NUL, lowercase file SHA-256 hex digest, and LF for each path/hash pair; SHA-256 that byte stream. The fingerprint deliberately excludes the provenance JSON itself to avoid self-reference.

Only host-rendered RGB565 output and a compile-only target probe have been validated. No physical CYD, LCD GRAM readback, controller scanout, DMA/display bandwidth, sustained frame timing or touch interaction was tested. No firmware was flashed and no hardware was accessed for v2l.
