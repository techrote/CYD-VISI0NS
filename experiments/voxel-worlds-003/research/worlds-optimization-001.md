# Worlds renderer optimization 001

## Summary

The city route's renderer now avoids repeated static window hashes, its voxel
column writes advance through the output buffer with a row stride, and its
projection quotient uses an exact single-correction reciprocal division.
Native image output is unchanged. The city preset's host update/projection
median was lower in both measured orderings, while the other presets exposed
enough host timing drift that the result should be treated as a promising
native comparison, not a target claim.

## Changes

- `src/population/worlds.cpp` adds `BuildingLit` as material code 10. The
  existing 4-bit material map stores the same deterministic lit-window
  decision previously recomputed with `mix()` for every projected Building
  sample. The material code maps to the existing Building palette and renders
  with the same row pattern. The material nibble already supported this code,
  so scene Arena use remains 101,376 bytes.
- Both column fill paths walk the destination pointer by `kWidth` instead of
  recomputing `y * kWidth + x` for every pixel.
- `include/visions/population/depth_reciprocal.h` factors the projection's
  reciprocal table into a testable helper. Since the reciprocal is floored,
  its initial quotient cannot exceed exact division. Under the renderer's
  supported range, the error is less than 8,000 / 65,536, so one conditional
  upward correction is sufficient.
- `tests/population/test_population.cpp` checks the helper against native
  signed division for all 16, -7,999 through 7,999, at each supported depth
  from 2 through 168: **2,671,833 exact cases**.

The city scene's internal material-map hash changes because lit windows are
now tagged in the packed material nibble. The displayed pixel sequence remains
identical to baseline.

## Host comparison

Evidence was collected with the existing `display_scene_benchmark`, using
MSVC Release builds in the same `build-voxel-worlds` directory. Each run used
`--scene voxelworld --frames 120 --warmup 20`. The reported
`simulation_us` samples measure `App::step()` (scene update and voxel
projection). The baseline and candidate were rebuilt alternately from the
same working source state, then run in both orders. For each preset, the
table uses the 120 scored samples from the serial, one-row benchmark path.

| World preset | Baseline → candidate, first ordering | Candidate → baseline, reverse ordering |
|---|---:|---:|
| Cloudsea (0) | 158 → 177 µs median (+12.0%) | 157 → 175.5 µs median (-10.5%) |
| Rift (1) | 337 → 332 µs median (-1.5%) | 335 → 367.5 µs median (-8.8%) |
| City (2) | 212.5 → 199 µs median (-6.4%) | 207.5 → 231.5 µs median (-10.4%) |

The city candidate median is lower in both orderings. The opposite-order runs
also show substantial host drift in unaffected presets, so these figures are
not an ESP32 speedup estimate. The benchmark's memory sink does not model SPI
or LCD transfer.

For all three presets, the 120 sampled rendered-frame hashes match the
baseline sequence exactly in both orderings. The population qualification
also passed with the original `voxelworld` frame hashes for all presets.

## Verification

- Native Release build of `display_scene_benchmark` and `population_tests`
  passed.
- `population_tests.exe` passed all 45 scene presets and 3 FP32 variants,
  including replay, span partition, Arena bounds, and the new reciprocal
  oracle.
- `pio run -e cyd` compiled the classic ESP32 application successfully. The
  build reported 40,732 / 327,680 bytes static RAM (12.4%) and 554,737 /
  3,145,728 bytes flash (17.6%). This was a compile only; no image was flashed.
- No target FPS, SPI rate, LCD behavior, or CYD memory timing is claimed.
  The source change has not been physically tested on the mission CYD.

## Reproduction and raw evidence

From the repository root, with the configured MSVC CMake directory:

```powershell
cmake --build build-voxel-worlds --config Release --target display_scene_benchmark population_tests
& "./build-voxel-worlds/Release/display_scene_benchmark.exe" --scene voxelworld --frames 120 --warmup 20
& "./build-voxel-worlds/Release/population_tests.exe"
```

Raw CSV files in this directory:

- `worlds-benchmark-baseline-matched.csv`
- `worlds-benchmark-candidate-matched.csv`
- `worlds-benchmark-candidate-reverse.csv`
- `worlds-benchmark-baseline-reverse.csv`
