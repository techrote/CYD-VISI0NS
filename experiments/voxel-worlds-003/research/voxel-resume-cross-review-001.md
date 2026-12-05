# Voxel resume cross-review 001

**Date:** 2026-12-04  
**Scope:** Read-only review of current voxel scene code, camera notes, host prototype documentation, deterministic work-count reports, and native preview images. This review did not build firmware, run tests, connect to COM28, or make a physical performance or visual claim.

## Findings and recommendations

### 1. Keep the Solar Flux renderers separate until a matched orbit comparison

The two previews solve different composition problems and should remain parallel experiments:

- `prototype-solar-flux` uses a radial heightfield and a camera that follows the surface at close range while aiming inward. Its native preview keeps the photosphere centered and gives the foreground terracing strong definition. The sampled first frame shows only a few fine loops against the upper limb, so the orbit/contact sheet is the right acceptance artifact for checking that filaments remain the focus throughout the turn.
- `prototype-solar-flux-hybrid` uses a cropped globe and explicit far-side / near-side layers. It communicates convexity and limb occlusion more directly, but the supplied preview reads as a smoother, more uniformly orange cap with several detached-looking voxel prominences. It is not yet a demonstrated improvement over the more textured radial surface.

**Next comparison:** render both methods at the same six orbit phases, native 320×240, with identical black surroundings, warm palette, filament anchors, and no overlay. Add a small machine-readable camera/anchor trace to the host evidence (camera phase, world position, body center/radius, visible filament segment count). Judge the surface motion and limb attachment separately from the current single-frame preview. Keep the starless field and warm filament priority. For a target port, replace host floating point, per-pixel globe tests and square roots with fixed-point/column traversal before making any feasibility claim.

### 2. Clarify the canopy arena limit before rejecting or admitting the eight-band map

The eight-band jungle estimate is 117,854 bytes, including its 76,800-byte indexed frame, terrain height/material arrays, vegetation map, palette and occlusion scratch. Current voxel scene metadata declares 101,376 bytes, so this proposal exceeds that per-scene `state_bytes` contract by 16,478 bytes. The application hard arena cap is 144 KiB (147,456 bytes), so the proposed payload is below the absolute arena cap by 29,602 bytes. The accurate status is therefore **over the current voxel scene budget, but not over the application arena ceiling**. A target admission would require increasing the scene's declared budget and measuring the resulting internal heap/largest block; no current evidence proves that change safe or unsafe.

The handover wording that says the eight-band field “exceeds the current scene arena” should be read as referring to the existing 101,376-byte voxel scene budget, not the 144 KiB hard cap. Update that wording at the next handover edit to avoid treating the current budget as a hard hardware limit.

Before a port, compare these storage paths with exact byte accounting:

1. Current eight occupancy bits per cell: vegetation 16,384 bytes; total documented payload 117,854 bytes.
2. Four occupancy bands packed at four bits per cell: vegetation 8,192 bytes; this saves 8,192 bytes but still leaves the documented design above the current scene budget.
3. Keep static occupancy in flash or generate tree occupancy deterministically while building the map; measure startup time and read cost.
4. If renderer plumbing allows it, render into a bounded RGB565 strip rather than a full indexed frame. A 16-row strip is 10,240 bytes, which would recover much more SRAM than vegetation compression, but must be measured with the actual pipeline and concurrency rules.

Do not count flash-resident palette/atlas bytes as arena SRAM, but do include all mutable maps, frame/strip buffers, scratch and scene object storage in their correct memory domains. Confirm post-init free heap and largest block on the CYD after each candidate.

### 3. The grass atlas is compact storage, but its per-frame work is not yet shown to be cheaper

The 2bpp atlas itself is only 184 bytes before descriptors. In the matched 36-frame host path, the current report gives a mean of 564.67 clumps considered, 493.33 stamps intersecting the screen, 25,126.42 source-texel visits and 15,617.69 nontransparent indexed writes per frame. That replaces the baseline's fern drawing path while retaining the same ground and tree rendering. These counters suggest a practical bounded implementation, but they do not establish fewer ESP32 cycles: each packed texel still needs address/unpack/mask work, and the stamps overlap.

The useful test is a three-way pass breakdown using the same route and 36 matching camera positions:

| Variant | Required timing slices |
|---|---|
| Ground + trees, no understory | baseline shared cost |
| Ground + trees + polygon ferns | current understory cost |
| Ground + trees + packed atlas | candidate understory cost |

For the first target version, store the small atlas in flash, clip each stamp before entering its inner loop, and measure 2bpp against a 1bpp mask. Preserve at least the current near/mid/far size tiers and left/right variants; avoid runtime scaling or mirroring. Consider a sparse run/row representation only if measurement shows unpacking is a hot cost. Keep the atlas optional until matched physical evidence shows that it improves frame-time tails without harming the forest's lush appearance.

### 4. Add route invariants for Tidelock and the civic ring before interpreting smoothness

The Tidelock route follows its generated channel centerline, and the current profile gives a 2–4-unit floor clearance at the lowest eye setting. Its camera position is derived each update without a collision/recovery probe. The map construction keeps the centerline within each preset's water corridor, which is a sound low-camera design, but the low clearance leaves little room for a one-cell centering or map-generation regression. A host/native route test should sweep a full 128-cell loop for all three presets and both eye endpoints, asserting that the camera sample remains in water and the rendered sequence changes without a repeated-frame stall. Keep this as software evidence until the same cases are auditioned on the LCD.

Lumenopolis now uses a broad inner boulevard and a 5×5 neighborhood clearance check, matching the accepted ring-road framing. Its update holds position if the next route sample is blocked; there is no local detour branch in that preset. Add a full 4096-step deterministic route regression at the default and both eye endpoints that records phase advancement and collision count. This will show whether the protected ring completes rather than silently pausing on a blocked sample. The prior owner report that the camera now looks coherent is valuable visual feedback, but does not prove all route endpoints or a full orbit.

### 5. Use measurements to order visual work, not host timing anecdotes

The current evidence supports these next decisions:

1. Capture the physical baseline for `voxelworld`, `tidelock`, and `squallglass`, with source/image provenance and stable strip/transport settings.
2. Run the planned physical exact split-Q15 versus 64-bit reference A/B for Squallglass before adopting the exact kernel for speed; its host cohorts were noisy and its source-level instruction mix does not predict LX6 cycles.
3. Add the Tidelock and Lumenopolis full-route assertions while the benchmark baseline runs. Keep assertions/telemetry off-screen.
4. Continue the solar matched orbit contact sheets and assess a fixed-point column port only after the composition is accepted.
5. Run the forest pass breakdown. Use the sprite atlas if it reduces measured understory cost; otherwise retain the polygon baseline and test compressed voxel occupancy independently.

## Evidence boundary

The solar and jungle images are Pillow host renders at native dimensions. The grass and voxel-jungle work counts are source-level host counters. The reported Tidelock clearance and route behavior are source/profile analysis. None of the review work here is a CYD build, a target cycle measurement, an LCD readback, or a new physical acceptance result. The previously recorded 34 ms LCD present result is unrelated to these renderer comparisons and must not be used as their measured frame time.
