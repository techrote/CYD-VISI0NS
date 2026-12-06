# Vault Performance 001 — kinetic acceleration and performance-built worlds

## Scope

Separate Draft/HOLD successor to Vault Expansion #38, based on exact corrected head `4345d25513edc88698c50f9f855a6c9c3b0607a9`. This PR exists specifically to chase higher frame rate while preserving the established solid-voxel visual direction.

## Exact-output renderer optimisations

Existing 45 Vault effects retain their exact imagery. The performance path:

1. Precomputes the 64 route-centre/datum samples once per projection pass instead of evaluating route sine functions per dynamic source-cell sample.
2. Precomputes the 8×8 procedural block keys and block wave values used by the existing kinetic worlds.
3. Precomputes global shutter/slide/gate/counterweight phases once per frame.
4. Shares one immutable frame-preparation block between the two projection lanes rather than recomputing it on each lane.
5. Uses the existing grouped four-column two-core work permutation to improve source/image locality without changing ownership or pixels.
6. Stops rebuilding the sky gradient every frame when the horizon did not change.

The old 45 effects remain at their existing 168-sample maximum depth and 101,376-byte arena.

## Twelve performance-built worlds

Four new families deliberately use cheaper geometry and motion:

- **Rapid Machina:** Crankshaft Hall, Shutterworks, Lift Array.
- **Lean Monuments:** Split Citadel, Phase Viaduct, Aperture Furnace.
- **Pulse Biomes:** Cilia Reactor, Anemone Vault, Cellheart Gate.
- **Velocity Descents:** Railfall, Ore Elevator, Lava Lock.

These worlds retain finite moving occluding voxel solids but use sparse predicates and frame-global phases rather than per-cell procedural sine/hash work. Their far field is capped at 144 samples instead of 168; this is an intentional new-scene performance/visibility tradeoff and does not affect any pre-existing Vault effect. Velocity Descents continuously descend 56, 64 and 72 height units and recover over the final periodic route segment.

Persistent arena remains exactly **101,376 bytes**: 16,384 B occupancy + 8,192 B material bands + 76,800 B indexed image. No second volume, heap allocation, PSRAM requirement, clock change or reduced display resolution.

## Local executed evidence

Exact base source was recovered from successful Windows evaluator artifact for `4345d25513edc88698c50f9f855a6c9c3b0607a9`; `source.zip` SHA-256 is `48654181f03920c5b48dd55cc6489b45cb0ca42e6765a330da3762ca0e621895`.

Candidate GCC 14.2 / CMake 3.31.6 / Ninja Release evidence:

- **57/57 Vault route cohorts PASS** plus catalogue-diversity witness (**58/58 Vault gates**).
- **233,472 route steps** and **10,944 exact serial/parallel frame + state comparisons** across 57 Vault effects.
- Twelve new performance-built worlds pass moving-solid state diversity, emissive visibility, route continuity, arena guards, immutable backing volume/materials and short-arena refusal.
- Python tooling: **71/71 PASS**.
- Cumulative population qualification: **PASS — 291 presets + 3 FP32 variants**.
- Previous 45 Vault effects: **8,640/8,640 exact frame hashes PASS** (45 presets × 2 controls × 96 measured frames, 30 warmup).
- New native gallery: 12 native 320×240 PNGs + 12 lossless WebP animations; serial/parallel native stills and 96-frame benchmark cohorts match exactly.

### Performance evidence

Pinned-host matched measurements are host-only and do not establish physical ESP32 FPS.

For the preceding twelve kinetic Vault effects, the final two-repetition matched run reports **1.1346× serial geomean speedup** (reference median 1,193 µs; candidate median 1,056.5 µs) and **1.0741× two-core geomean speedup** (831.25 µs → 788 µs). Every shared serial cohort improved; worst measured shared speedup was 1.0949× serial and 1.0243× two-core.

For the new performance-built twelve worlds, the final matched run reports a **957 µs serial median** versus **1,193 µs** for the reference kinetic generation (**1.2466× generation-to-generation**), and **714.5 µs two-core median** versus **831.25 µs** (**1.1634×**).

Physical CYD frame rate, LCD transfer cost and target stack high-water remain **NOT RUN** for this candidate.

## Hosted evidence

The `vault-performance` workflow builds exact base `4345d255...` and candidate on the same runner, executes all Vault gates, generates the selected native gallery, verifies all 8,640 retained frame pairs, and produces interleaved matched host benchmark evidence. Performance guards are intentionally conservative to avoid claiming noisy cloud-run microseconds as physical target FPS.

Draft/HOLD. No hardware access, flashing, merge or Ready promotion.
