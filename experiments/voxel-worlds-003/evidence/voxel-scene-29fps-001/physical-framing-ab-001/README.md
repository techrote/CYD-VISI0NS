# Physical voxel framing and draw-depth campaign

**Date:** 2026-12-04. **Board:** mission CYD, COM28, MAC
`b8:bb:11:82:b2:24`. **Firmware:** O2 resident-updater application, 240 MHz
CPU, 40 MHz flash and LCD SPI, 320×240 RGB565, no PSRAM. COM16 and COM27
were not opened or changed.

This campaign physically compared max-depth 48/56/72 Saltglass builds and
live horizon/parameter settings across registered voxel worlds. It answers
whether reduced projection depth or a steeper horizon materially improves
complete displayed-frame timing, and records which live view controls change
the software-rendered image. This is physical UART timing and software-frame
hash evidence; the CYD LCD does not expose GRAM readback.

## Last verified board state

The full-quality Saltglass max-depth-72 application is installed and running
VALID in slot `0x010000` after the experiments. Its application SHA-256 is
`bd241542e986a061536fc5541a446bdfeb090b0f6ff38f8967ca34423039987c`, and its
source-tree fingerprint is
`ecb014ae275ebe0176319b0b60b49b5ff912b29eabf603a41d056f028416d23f`. The last
capture restored the screen to Solar Flux preset 0, HUD off, normal 30 FPS
cap, automatic horizon and window transport. The matching read-only final
status is in `solarflux-horizon-001/results.json`.

## Results

| Question | Physical evidence | Finding |
|---|---|---|
| Does reducing Saltglass maximum depth improve displayed FPS? | [Matched 48/56/72 comparison](depth-comparison-001/PHYSICAL-RESULTS-001.md): six cohorts × 96 frames at each depth, same source tree, route, parameters, transport and pipeline | No meaningful whole-frame cadence gain. All three medians are ~37.0 ms, while the projection-visit ceiling falls 22.2% at 56 and 33.3% at 48. Keep full-quality 72 as default; reduced depths remain optional. |
| Do live horizon and camera-related parameters work across voxel scenes? | [99-cohort physical camera matrix](scene-camera-matrix-001/analysis/PHYSICAL-RESULTS-001.md) and [Solar Flux horizon cohort](solarflux-horizon-001/results.json) | Automatic/42/32 horizon settings changed the end-frame hash in every one of 33 tested scene/preset/parameter groups. Low/high `param_y` changed the hash in 42 of 45 direct low/high comparisons; Canopy preset 1 is the exception. `param_y` has scene-specific meaning. |
| Do the tested worlds meet the revised 12 FPS floor? | 9,504 full-frame samples across Voxel Worlds, Tidelock, Rift Causeway, Canopy, Saltglass and Solar Flux | Yes: pooled median/p95/max 41.751/52.974/56.059 ms. Every sample is below the 83.333 ms 12 FPS limit. The slowest measured sample is about 17.8 FPS. This exploratory matrix is not a multi-day endurance qualification. |
| Does moving the horizon materially change timing? | Per-cohort medians in the camera matrix | Usually only a small change. Some route/preset combinations gain around 1–2 ms at row 32, while others are effectively flat. Horizon changes are primarily a framing choice, not a reliable performance control. |
| Does raising the camera cost the same on each scene? | Matched low/high `param_y` results per scene, preset and horizon | No. Saltglass is nearly cadence-neutral; Rift is a small change; Voxel Worlds' Amber Rift high-eye case rises from ~49 to ~55 ms. It remains above 12 FPS but uses more compute headroom. |

## Controls and fixed limits

- `horizon auto` restores a scene's authored framing. `horizon 32` through
  `horizon 144` is the shared live row override. These experiments tested
  `auto`, `42` and `32`; changes affect scene projection and sky/material
  framing. The command does not add per-pixel work to unrelated 2D scenes.
- `params X Y` is scene-specific. In these worlds `Y` may be camera eye
  height, Canopy density or Solar Flux flare lift. Do not interpret one common
  Y value as a universal camera-height unit.
- The installed Saltglass app has no live draw-distance command. Its maximum
  projection depth is selected at compile time (72 default, or experimental
  56/48 builds), with 2-unit steps. Current reference source is
  `src/population/saltglass_dunes_voxel.cpp`.
- Full-frame transfer remained 76,800 pixels across these captures. At the
  40 MHz LCD bus, presentation and transfer set a strong floor near 37 ms for
  Saltglass. Lowering projection work did not materially change that floor.

## Reproduction

From the repository root, after building or installing the matching package:

```powershell
python experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/analyze_physical_depth_sweep.py
python experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/analyze_scene_camera_matrix.py
```

The depth analysis validates application/source hashes, exact matched case
settings, 576 samples per candidate, full-frame pixel counts, fixed update
steps and zero serial telemetry loss. The camera analysis validates 96 samples
per cohort, full-frame transfer, one simulation step, zero telemetry loss,
end-frame hash changes and the all-samples 12 FPS limit.

| Evidence | Contents |
|---|---|
| `depth48-install-001/`, `depth56-install-001/`, `depth72-install-001/` | Post-install read-only identity and OTA validity receipts |
| `depth48-benchmark-001/`, `depth56-benchmark-001/`, `depth72-benchmark-001/` | Raw UART, full 96-frame samples and compact summaries |
| `depth-comparison-001/` | Validated pooled comparison and per-artifact hashes |
| `scene-camera-matrix-001/` | 90 cohorts (8,640 frames) for five terrain families, raw UART and analyzer output |
| `solarflux-horizon-001/` | Nine centered Solar Flux horizon cohorts, raw UART and full samples |
| `candidates/depth-48/`, `candidates/depth-56/`, `candidates/depth-72/` | Exact app-only packages used for the physical depth sweep |
| `../native-framing-audition-003/` | Native 320×240 comparison views and measured host-pixel differences; no physical readback |

All results are tied to the exact dirty source fingerprint and app image shown
in each report. No OTA writes changed partitions, loader or calibration data;
only authorized app-only images were staged/selected by the resident updater.
