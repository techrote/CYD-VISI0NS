# Squallglass source review from Solar Flux

**Scope:** static review of `src/population/ocean.cpp`, its header and registry,
the scene/arena contract, and the row executor contract. No source changes,
builds, tests, or hardware access were made for this review.

## Findings

1. **The short sun ray is unreachable.** In `renderSpan`, the disk test
   `d2 < 121` runs before `dy == 7 && dx in [-8,8]`. Every pixel matching the
   latter has `d2 <= 113`, so it is always consumed by the disk branch and
   never receives code 27. If the ray is meant to be visible, move its test
   before the disk or place it outside the disk.

2. **The public header has stale registration guidance.** `ocean.h` says the
   scene is not in the central registry, but `common.h` declares `OceanIndex`
   and `population.cpp` includes its metadata and factory in the registry.
   Remove or update that comment so future integration work is not misled.

3. **The seed currently does not affect the scene.** `init` stores the supplied
   seed, and `stateHash` hashes it, but neither `buildWaveMap` nor `buildClouds`
   uses it. Different seeds therefore render the same sequence for a fixed
   preset. This is fine only if the seed is intentionally metadata; otherwise
   seed a small deterministic phase/foam variation.

4. **The shared application palette is ignored.** `renderSpan` leaves its
   `RenderContext` unnamed and indexes the scene-local `kOceanPalette`. The
   global palette action therefore cannot recolor Squallglass. The internal
   palette itself is bounded correctly: sky 0–31, water 32–143, foam 144–191,
   and sunset glints 192–223. Entries 224–255 duplicate foam white and are
   unused by current code. Confirm that a fixed scene palette is intended.

5. **Most scene-update work remains serial.** Every update rebuilds all
   16,384 wave cells with five sine-table samples per cell (81,920 lookups),
   then projects up to 320 × 176 = 56,320 column samples. `ComputeExecutor`
   only divides the projection columns; map generation and cloud construction
   remain on the caller. This is a likely performance focus for later
   measurement, not a demonstrated FPS result.

## Bounds and concurrency checks

- `SceneInfo::state_bytes` is documented as arena-only. Squallglass allocates
  one 16,384-byte map and one 76,800-byte indexed frame; the 93,184-byte
  metadata value and source `static_assert` match exactly. The scene object
  also embeds two 3×320 byte cloud-bound arrays (1,920 bytes total), outside
  that arena figure by contract, plus its scalar and pointer members.
- The fixed-point path appears bounded for normal scene parameters. Map
  interpolation intermediates, height/slope palette arithmetic, and the
  projected-height product fit signed/unsigned 32-bit ranges. Negative camera
  sway is converted to unsigned intentionally: world coordinates are periodic
  at a 65,536-Q8-unit tile, and 32-bit wrap preserves that period.
- The projection worker ranges are disjoint x-column ranges, even though the
  executor API is named `forRows`. Both workers read the same completed map
  and camera state and write distinct `image_` byte positions; the synchronous
  executor barrier completes before `update` returns. Under that contract the
  current split has no data race. It may still have cache-line contention at
  the shared x boundary, which is a performance question for target evidence.
- `renderSpan` uses sky codes 0–31 and the scene-local palette consistently;
  cloud and sun overlays are drawn only over zero/background pixels. The
  sunset horizon, cloud-band ranges, and water/foam/reflection indices remain
  in their allocated palette sections.

This review is source inspection only. It does not establish target compile
status, arena high-water, task-stack use, visual acceptance, or physical
performance.
