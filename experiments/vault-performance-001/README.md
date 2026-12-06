# Vault Performance 001 — higher-frame-rate kinetic voxel continuation

Performance-focused stacked successor to Vault Expansion #38. Exact base: `4345d25513edc88698c50f9f855a6c9c3b0607a9`, the corrected moving-solid head whose Vault-focused and ESP32 jobs passed and whose effective occupancy audit covers static plus moving geometry.

## Mandate

Keep the finite solid-voxel identity and kinetic machinery, but make it materially cheaper per frame. Preserve the existing 45 Vault effects exactly, add a new twelve-effect performance-first cohort, and turn matched performance into a CI admission gate rather than an informal observation.

## Output-exact renderer optimisations

The existing 45 effects retain their frame output while the projection hot path is reorganised:

- Consecutive ray steps that hit the same 64×64 world cell reuse the already-generated moving column.
- A 16-entry direct-mapped per-worker dynamic-cell cache reuses generated moving occupancy/materials across adjacent rays.
- A 64-byte per-worker centreline cache avoids repeated route sine evaluation for the same world-x column.
- Conservative world-specific rejection runs before centreline evaluation, hashing or per-cell sine.
- Coarse cell hashes are calculated only after exact geometric admission, and are eliminated entirely from several moving worlds.
- Global motion phases for shutters, sliding bastions, gates, counterweights and forge cages are evaluated once per current-frame projection and reused.
- Camera direction sine values and the horizon-dependent sky gradient are cached at projection scope.
- Immutable neighbour occupancy/materials are cached per sampled cell; fog distance is hoisted out of the occupied-run loop.

Persistent scene arena is unchanged at **101,376 bytes**. Host `sizeof(Vault)` is **1,080 bytes**, still below the existing 1,152-byte compile-time cap. New per-worker stack caches are 128 bytes for 16 dynamic entries plus 64 bytes for the centreline table; physical target stack high-water remains NOT RUN.

## Twelve performance-first worlds

Four append-only families deliberately use sparse global-phase or integer-phase moving solids rather than per-cell hash/trig-heavy motion:

- **Velocity Machina:** Ram Array, Pulse Shutters, Lift Cascade.
- **Adaptive Structures:** Folding Causeway, Slideworks, Phase Terraces.
- **Rapid Biosystems:** Gill Engine, Tendril Mill, Spore Bellows.
- **High-Speed Descents:** Rail Drop, Turbine Chasm, Cooling Shaft.

The new worlds use a designed far-depth of 136 samples versus the inherited 168 for earlier Vault worlds, with composition concentrated in nearer geometry. Their moving solids still participate in the same nearest-span occlusion, material shading, camera-corridor reservation and effective-occupancy clearance model. High-Speed Descents use continuous periodic drops of 56, 64 and 72 height units followed by recovery.

## Executed local evidence

The corrected local baseline was manually reconciled to `4345d25513edc88698c50f9f855a6c9c3b0607a9` and verified against the clean hosted `vault-focused-4345d255…` artifact: all 96 benchmark frame hashes matched for every one of the twelve pre-existing kinetic presets.

Candidate qualification:

- All **57 Vault route cohorts PASS** plus catalogue diversity.
- Previous **45 Vault effects: 8,640 / 8,640 exact matched frame hashes PASS** (45 effects × 2 controls × 96 measured frames, 30 warmup).
- Python tooling: **71 / 71 PASS**.
- New twelve native gallery: exact serial/parallel renders and 96-frame benchmark hashes for every preset; 12 PNG stills plus 12 lossless animations. The final gallery was regenerated after the fast-world projection-dispatch correction, so moving fast-world solids are present in rendered occlusion rather than only in audit state.
- The cumulative all-renderers population executable exceeded the local single-command execution window after catalogue expansion and is intentionally **not claimed PASS locally**; inherited hosted Foundation CI remains authoritative for that gate.

### Matched host performance

A 180-sample, 45-warmup matched cohort on the same host showed the twelve pre-existing kinetic effects at:

- **Serial simulation:** aggregate **13.8% faster**; median p50 1,104.25 µs → 951.0 µs.
- **Compute simulation:** aggregate **16.3% faster**; median p50 824.25 µs → 712.25 µs.
- Aggregate simulation+raster total across the matched cohort improved **12.0% serial** and **13.8% compute**.
- No matched frame hashes changed.

After correcting the projection dispatch so the new moving solids participate in rendered occlusion, a three-repetition interleaved rehearsal (40 samples / 20 warmup per repetition, alternating baseline/candidate order) measured:

- Existing kinetic cohort median aggregate simulation ratio: **0.857 serial** and **0.857 compute** — about **14.3% faster** in both modes.
- New performance-first cohort median simulation ratio versus the contemporaneous corrected-baseline kinetic median: **0.768 serial** and **0.812 compute**.
- Across the three repetitions, new-cohort serial simulation medians were **879–899.5 µs**; compute medians were **686–807.25 µs**.
- Every matched existing-effect frame hash remained exact.

The committed `tools/vault_performance.py` establishes clean-source hosted admission using **three interleaved repetitions** with alternating baseline/candidate order to suppress shared-runner drift. Default hosted cohorts use 60 samples / 30 warmup per repetition. Admission requires median existing-cohort aggregate simulation ratio <= **0.95** in each mode, median new-cohort ratio <= **0.98**, exact existing-effect frame hashes, and a per-scene median regression guard <= **1.15×** baseline. The aggregate gates remain intentionally strict while the per-scene guard is loose enough to tolerate isolated scheduler jitter.

These are host measurements, not ESP32 FPS claims. Physical CYD frame rate, stack high-water and panel visual acceptance remain outstanding.
