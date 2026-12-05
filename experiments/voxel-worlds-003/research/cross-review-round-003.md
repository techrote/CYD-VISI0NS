# Voxel worlds cross-review — round 003

**Date:** 2026-12-04  
**Scope:** Current Solar Flux, Solar Flux Hybrid, Squallglass rough ocean, Dense Canopy, and Echo Caldera sources and rendered previews. The original review was read-only; the two documentation/layout findings below were corrected in a follow-up edit.

## Executive findings

The studies now cover complementary voxel techniques rather than five versions of the same renderer:

- **Solar Flux** is a close, radial column-view over a convex terraced photosphere with world-attached filaments.
- **Solar Flux Hybrid** layers 2D globe curvature, voxel relief, near-side protrusions and far-side silhouettes around the limb.
- **Squallglass** is the only one of these five with a registered target-side C++ scene. Its 93,184-byte arena footprint fits the existing 101,376-byte scene arena, but it still has no physical qualification.
- **Dense Canopy** has the strongest rich-forest silhouettes, but the experimental eight-band voxel representation is 16,478 bytes above the existing arena before stacks and driver overhead.
- **Echo Caldera** is the most direct next heightfield port candidate: its proposed height, material and indexed-frame arrays total exactly 101,376 bytes, but this leaves no arena headroom and its renderer has not been ported or measured.

The next step with the highest decision value is a staged physical profile of Squallglass, followed by an Echo Caldera port using the same measurement path. Further host-only optimization should be guided by those measured hot spots.

## Solar Flux — primary centered composition

The current primary preview is centered horizontally and starless. It has a large, low-framed photosphere and two bright warm arches visible at the opening angle. The full contact sheet shows the camera orbit changing which active-region loops are visible while the solar body stays centered. This matches the latest centered, filament-led composition cue.

The reviewed draft had a regularity risk: the two opening filaments nearly mirrored and crossed at the center. **Fixed in the follow-up:** active-region positions and each loop's span, lift, twist, and ripple now vary independently. The regenerated contact sheet keeps the warm-only palette and starless field while showing the loops at changing orbit angles. Continue checking surface attachment and limb occlusion in any target port.

The host renderer's stated work bounds are 35,840 terrain samples, up to 10,976 filament-occlusion samples and up to 61,440 line steps per frame; the latter makes at most five indexed-pixel write attempts per step. These are source-level bounds, not instruction or cycle measurements. The 101,376-byte world-plus-indexed-frame estimate exactly equals the existing arena before stacks, driver allocations and the optional 10,240-byte transfer strip. A target port should avoid the host shade map and filament point lists as documented.

**Documentation correction — fixed:** the hybrid README had still described the diagonal WIP as primary. It now identifies the centered, starless, warm-filament Solar Flux study as the active primary direction and the cropped globe as a parallel approach. The diagonal image remains preserved as historical continuity.

## Solar Flux Hybrid — useful second rendering path

The cropped-globe study reads more clearly as a rounded solar body than the terrain-only primary. Its far-side voxel prominences are drawn before the globe and near-side elements after it, which gives the loop a simple and inspectable limb-depth relationship. The current contact sheet is warm and starless.

Its main target risk is the full-screen host loop: every frame visits 76,800 pixels and performs floating-point coordinate transforms, material hashing and radial tests, with a square root for covered photosphere pixels. That is a good control case for an inexpensive two-dimensional globe mask, but not evidence that the same implementation is viable on the ESP32. Keep it as a distinct composition prototype. For a target study, first replace the float math with fixed-point coordinates and profile the mask, voxel relief and filament passes independently; do not merge its surface model into the primary until the motion and limb layering are compared side by side.

## Squallglass — target-side priority

The source now resolves the earlier review findings: the short sun-ray condition is outside the disk test, the header acknowledges registration, the seed changes camera offsets, the shared application palette is used, and wave-map rows can be split through ComputeExecutor. The foam cap is limited to five native rows. These are source fixes; they do not establish display quality, concurrency safety under the actual executor implementation, or physical FPS.

The current target representation allocates 16,384 bytes for wave_map_ and 76,800 bytes for the indexed image, matching the declared 93,184-byte arena figure. The scene object also holds two 3×320 cloud-bound arrays (1,920 bytes) outside that arena-only count, as already documented. Whole-firmware SRAM/stack headroom still needs to be read on-device.

The principal repeated work is now explicit in source:

1. buildWaveMapRows visits 16,384 cells per update and evaluates five sine terms per cell: up to 81,920 table interpolations.
2. projectColumns visits at most 320×176 = 56,320 ray samples, subject to horizon/depth termination.
3. Every update clears the 76,800-byte indexed frame and rebuilds cloud bounds serially.
4. Palette expansion and full-frame LCD transfer remain downstream costs.

The row-only term sd = sine(row_d) is written inside the inner x loop even though row_d is invariant across that row. An optimizing compiler may already hoist it, so inspect generated code or profile before claiming a gain. If it does not, explicitly hoisting it is an exact-output first optimization. Next, benchmark wave-map generation, projection, frame expansion/presentation and executor overhead separately in single-core and dual-core modes.

The rough-ocean notes report an approximately 34 ms O2 full-frame present path on the mission CYD. If that cost is paid inside each frame and cannot overlap scene work, a 24 FPS budget of 41.67 ms leaves at most about 7.67 ms for all remaining per-frame work; 30 FPS cannot be reached with that same fixed cost. This is a budget inference from the recorded present time, not a new measurement of Squallglass. Confirm the actual LCD path in the proposed build before treating it as a floor.

The ocean prototype's contact-sheet-review.png originally packed all six samples into one row. **Fixed:** it now lays out the six sampled native frames in a 3x2 sheet. This review artifact is only for human inspection; the firmware frame itself remains native 320x240.

## Dense Canopy — save the vegetation budget before porting

The original polygon-style host reference is visually lush and gives a clear forest corridor. The voxel-column branch is more compact in its drawing model, but its documented fixed payload is 117,854 bytes: 40,960 bytes of world maps, 76,800 bytes of indexed frame, 64-byte palette and 30-byte occlusion scratch. This exceeds the existing 101,376-byte arena by 16,478 bytes. It also reports 334,664 mean projected span-row checks and about 73,371 indexed writes per frame. Those host-source counts help compare algorithm structure, not target cycles.

Do not attempt a direct allocation in the existing arena. The most promising follow-up is a matched compression comparison that preserves the current look: compare a four-band occupancy encoding, sparse per-tree column runs, and a flash-resident generated occupancy asset. Record map bytes, visible-band tests, span-row checks, writes and visual loss for each. The already-created grass sprite atlas is a separate low-memory baseline and should remain optional until its cost is measured independently.

## Echo Caldera — next port candidate after profiling Squallglass

The preview communicates the breach, flooded approach, causeway and sanctuary with a strong cool/warm palette. Its view is calmer and more architectural than Squallglass, so it would test structured static voxel geometry rather than a continuously rebuilt wave field.

The proposed target arrays use 16,384 bytes for height, 8,192 for packed four-bit materials and 76,800 for the indexed frame: exactly 101,376 bytes before stacks, scene-object state or display scratch. The host renderer separately stores a shade map, which the README correctly says a target can derive. Its 320×118 maximum ray loop is 37,760 cell visits per frame. Water shading also computes two radial hypot terms for sampled water cells; a target version should use fixed-point squared distances or a compact periodic lookup, then compare animation fidelity against the floating reference. Since there is no embedded implementation yet, no FPS claim is supportable.

Porting this after Squallglass has a measured frame breakdown would show whether structured height/material scenes fit the same budget and reveal how much cost comes from procedural water rather than generic ray projection.

## Recommended order

1. **Qualify Squallglass on the CYD:** confirm board identity and current firmware provenance, read whole-firmware heap/stack telemetry, and time cloud build, map build, projection, RGB565 expansion/present, and total frame separately. Compare O2/O3 and one-/two-core modes with identical scene parameters.
2. **Apply exact-output hot-loop changes only after profiling:** hoist row-invariant sine terms if generated code does not, then test incremental phase stepping or fewer map rebuilds. Keep any visual simplification as an explicit preset.
3. **Port Echo Caldera against the same timer and arena accounting:** preserve native 320×240 output and compare its static-map/per-frame work with Squallglass.
4. **Prototype Dense Canopy storage alternatives:** reject any representation that still exceeds the measured allocatable block or degrades the corridor beyond visual acceptance.
5. **Refine Solar Flux loops in host previews, then port a bounded fixed-point path representation:** keep the centered starless composition and avoid adding an overlay-sized buffer.

## Evidence and limits

Reviewed current source and docs under experiments/voxel-worlds-003/ plus src/population/ocean.cpp and include/visions/population/ocean.h. Inspected the six-scene preview/contact artifacts and the solar orbit contact sheet. No build, test, hardware access, target timing or framebuffer readback was performed for this review. All host loop counts and memory tables above are analytical/source evidence; only the earlier cited 34 ms present-path value is reported as a physical board result, and it is not a Squallglass frame-time result.
## Addendum: Polar Aurora cross-review (2026-12-04)

**Scope:** inspected the current Polar Aurora README, renderer, native preview, six-frame contact sheet and generated loop. No prototype, production source, build or hardware was changed for this review.

### Visual motion and compositing

The native 320×240 preview reads as a layered aurora over a low polar ridge. The three independently phased curtain fields bend long vertical pleats; their green/cyan bodies with violet edges separate well against the dark sky. The 2×4-pixel ridge terraces provide a useful foreground silhouette. Across contact-sheet samples at frames 0, 16, 32, 48, 64 and 80, the curtains visibly fold and drift relative to one another, so the effect is animated rather than a static pattern.

The indexed blend table is a worthwhile compositing technique: it adds mixed colors without a full RGB overlay or a broad source palette. The implementation uses four source weights of 25%, 50%, 75% and 100%; weak cells below the 0.08 strength threshold are skipped entirely, but the table itself has no zero-alpha entry. Overlap therefore always tints the destination once a cell passes the skip threshold. This produces the soft, colorful layers visible in the preview, though the result is still layered 2D sheets with draw-order compositing, not volumetric depth or interleaved geometric occlusion.

The present pattern has a regular repeated-pleat character. Small deterministic per-column phase irregularity could make it feel less like repeated ribbons and more like turbulent curtains without adding another screen buffer. Keep the existing broad folds; the higher frequency detail should remain a subtle perturbation.

### Classic ESP32 feasibility

The documented 76,800-byte indexed framebuffer plus a 1,024-byte blend table and 48-byte palette is plausible by scene-arena accounting: the 101,376-byte arena would have 24,576 bytes remaining for renderer state. Put immutable tables in flash if the target linker/runtime permits it. Actual heap largest-block, task stacks, application allocations and display-driver buffers are unmeasured; this is not a claim that the scene currently fits available board SRAM. RGB565 full-screen transfer still sends 153,600 bytes regardless of indexed palette depth.

The current host work report gives a maximum of 31,200 candidate 2×2 curtain cells, a mean of 11,564 active cells, about 46,256 indexed blend-table reads per frame (four reads per active cell), 38,432 mean ridge pixel writes and 76,800 background pixel initialization touches. These are source-level counts, not ESP32 cycles. Before alpha blending, the host path also evaluates five trigonometric functions per layer-column (about 2,400 calls/frame) and, for up to 31,200 candidate cells, evaluates envelope sine/power and pleat sine/cosine expressions. A target port needs fixed-point phase and a bounded LUT/approximation for the vertical envelope; direct libm trig and fractional power calls per voxel are not a realistic classic-LX6 hot loop.

### Priority experiments

1. **Exploit the aligned 2×2 invariant for exact compositing savings.** The background bands, each curtain cell, and both ridge layers are all aligned to the same 2×2 grid, and the current drawing code writes one identical palette byte to all four pixels in a tile. Confirm this invariant with a host assertion over every 2×2 block after background, each layer and both ridges. Then compute one destination/source/alpha blend-table lookup per cell and replicate that result into the four pixels. This should reduce lookup and blend calculations from about 46,256 to 11,564 per mean frame (4× fewer), while retaining the same four framebuffer stores. Require byte-identical output against the existing renderer for the full 96-frame loop before carrying the optimization to C++.

2. **Replace per-voxel trig and fractional power with a measured fixed-point envelope path.** Compare the current formula against a 64- or 128-entry flash-resident envelope table plus phase accumulators for fold and pleat terms. Record table bytes, table reads, integer multiplies, active-cell counts and per-frame cycles; compare complete RGB565 output, overlap bands and curtain-edge smoothness. This is the main feasibility gate after the tile optimization. Keep the 1 KiB color-blend table separate so its cost can be measured independently.

3. **Audition one low-amplitude world-anchored irregularity field.** Add a 160-entry or smaller signed phase-offset table in flash, indexed by each curtain's world-space x cell and slowly scrolled with its phase. Measure the added lookup/arithmetic count and compare contact sheets for all six sample frames. Accept only if it breaks the uniform pleat cadence without making the curtain sparkle or increasing the number of active cells substantially.

### Review limit

The README's Python syntax and generation checks are evidence for the host artifact only. This review made no target build, CYD installation, physical frame-time measurement, SRAM readback or LCD capture. All feasibility statements above are estimates from the documented representation and inspected loops.
