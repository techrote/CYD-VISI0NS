# Cross-review 001: Solar Flux, Rift Causeway, and Canopy framing

Read-only review of the Solar Flux and Rift Causeway scene sources, their
prototype documentation/evidence, and the current Canopy framing. No source,
hardware or COM changes were made.

## Findings

- **Solar Flux — bounded and LX6-compatible in source.** Both solar and rift
  translation units pass the installed Xtensa compiler's C++17
  `-fsyntax-only -Wall -Wextra -Wpedantic` check without diagnostics. Solar's
  static assertion fixes the arena state at 5,232 bytes inside a declared
  6,144-byte budget. Each of four filament paths is clamped to a valid 1–319
  pixel span; Q16 interpolation and parabola products fit 32-bit unsigned
  arithmetic. The largest persistent buffers are in the arena; render/update
  locals are small and fixed. Host evidence verifies exact silhouette masking,
  determinism, >500 changed pixels over nine updates per preset, native
  dimensions and the 3,673-byte immutable table total. The centered convex
  photosphere, black field and front/back loop occlusion read clearly in the
  previews. The `<=50,000 µs` gate remains unmeasured.

- **Solar Flux — one useful zero-quality-loss optimization target.** The
  current renderer visits four path-order entries for every output pixel
  (307,200 mask checks/frame worst case), even though a row mask has already
  filtered inactive paths. If physical timing is over budget, make a compact
  active-path list once per scanline and test only those paths; optionally
  clamp their x ranges too. This preserves geometry and color. The documented
  30.72 ms full-frame SPI lower bound leaves at most 19.28 ms for uncovered
  work at the 20 FPS gate, so actual DMA overlap and full-frame interval are
  the deciding evidence.

- **Rift Causeway — fixed-work shape and parity evidence are credible.** The
  scene uses an exact 101,376-byte arena, no second frame buffer, a 48-step
  maximum per ray, and disjoint column writes for `ComputeExecutor`. Its native
  harness reports serial/split-range output and state parity through 36
  updates in each preset; the split work is sequential, so this supports
  correctness only. The host work-count files record 36 unique frames per
  preset and maximum observed sample counts of 5,630–6,353, below the C++ hard
  bound of 15,360. Terrain-span writes exclude sky and rib painting, as the
  docs disclose. The preview reads as a coherent fault corridor with legible
  route gates; the native C++ Amber frame is quite dark in the near floor and
  lower flanks. During LCD audition, check that these shadows retain texture;
  if they crush, lift only the fixed RGB565 floor/strata colors by one or two
  levels before changing geometry.

- **Rift Causeway — shared reciprocal bound comment needs alignment.**
  `depth_reciprocal.h` documents `divideVoxelDepth` for
  `|numerator| < 8,000`, while Rift's own projection assertion permits
  `(112-12)*142 = 14,200`. The reciprocal plus one-step correction remains
  mathematically exact at that magnitude (the reciprocal truncation error is
  below `14,200/65,536 < 1`), so this is a stale documented bound rather than
  an observed output defect. Update the helper comment to the actual proven
  range, or give Rift a local helper with its own bound, before treating the
  proof as reusable elsewhere.

- **Canopy framing — current revision meets the requested direction.** The
  current horizon `y=60`, terrain depth 36 and tree cutoff 35 move the view
  downward and bring the banks/creek forward; the preview now devotes most of
  its height to terrain and still retains route context. I would keep this as
  the review baseline. If later physical samples miss the strict gate, a
  separately auditioned `horizon=54`, `depth=32` variant would reduce the ray
  ceiling from 11,200 to 9,920 samples/frame (about 11.4%) while showing more
  near ground, at the cost of less distant forest context. That is a proposed
  A/B, not a measured speedup or a recommended default.

## Qualification boundary

These findings establish source bounds, host/native behavior and review
observations only. Neither Solar Flux nor Rift Causeway has a target build or
physical FPS result in the reviewed evidence. Require the unified classic
ESP32 build, internal-heap/largest-block observation, and every-sample
inter-present `<=50,000 µs` checks in all presets before calling either scene
qualified.
