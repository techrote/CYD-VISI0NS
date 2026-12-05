# Saltglass Dunes cross-review 001

**Scope:** read-only review of `experiments/voxel-worlds-003/prototype-saltglass-dunes-001/` (scene source, README, three-preset atlas, native harness and evidence). No source or candidate files were edited. No hardware or serial port was used.

## Findings

### P1 — the 128-row world does not close at its route seam

`SaltglassDunes::saltRibbon()` (`saltglass_dunes_voxel.cpp:216`) samples `sine(z * 256 + seed)` while the map wraps every 128 rows. The sine table turns every 65,536 phase units, so these 128 samples cover only half a cycle. For the default seed `0x53414c54`, the route center is **x=82 at z=0 and x=46 at z=127**, a 36-cell wrap jump. This value was independently calculated from the repository sine table using the same signed truncation semantics.

The surrounding terrain has the same tiling risk: `broad` uses `z * 347`, `ripple` uses `z * 768`, the cross-ridge phase includes `z / 16`, and `noise()` groups raw z by 3 without wrapping. None of those terms guarantees matching geometry across z=127→0. `camera_z_q8_` wraps on this 128-row map, so the defect can appear repeatedly during a normal flight: about 6.5 seconds at maximum speed, 8.1 seconds at the recorded X=.65 setting, and 14.4 seconds at minimum speed at 30 FPS.

The 180-frame native cohort at X=.65 travels about 95 cells, so it does not reach the seam. It cannot catch this discontinuity. Make all z-dependent fields tile over exactly 128 rows (or blend a seam deliberately), then add a long-route regression that exercises at least one full wrap and compares neighboring frames around it. Keep any seam fix in the world-build path so it does not increase per-frame projection work.

### P1 — >29 FPS remains a weak target on full-frame transfer

The measured work cap is correct: 320 columns × 36 depths = **11,520 samples/update**. The target implementation also clears a 76,800-byte indexed image and sends a full 320×240 RGB565 frame. There is no partial-update path.

This repository's prior physical campaign records 33.398–33.944 ms of full-frame transfer ownership on the approved 40 MHz LCD path (`experiments/voxel-worlds-003/research/projection-optimizer-review.md`). A 29 FPS deadline is 34.483 ms, leaving only 0.54–1.08 ms on those measurements before counting this scene's projection and RGB565 expansion. DMA/render overlap may change the end-to-end interval, but current evidence does not make a strict >29 FPS worst-case plausible by default. Treat it as an ambitious physical gate, not a near-certain result; if it misses, record the limit and test transport/partial-update options separately from any quality reduction.

### P2 — good native structure; make timing artifacts more diagnostic

The source has a strong compute-oriented shape: the 101,376-byte arena is exact; the 1,369-byte projection table avoids per-sample division; ray offsets and route centers are precomputed; update/raster paths allocate no heap memory; parallel work writes disjoint columns. The harness's 12-frame serial/four-thread comparisons per preset pass, as do horizon change/restore and arena checks.

I independently configured and ran the Release harness. It reproduced all three final state hashes and the 11,520 maximum visit count. My x64 run measured means of 0.106/0.106/0.104 ms and maxima of 0.187/0.169/0.158 ms for presets 0/1/2, unlike the documented 0.185/0.148/0.118 ms means. This spread reinforces the report's boundary: these are host-only figures, not target timings.

The native CSV header calls the last field `frame_hash`, but the harness writes the restored `stateHash()` there; rename it to `state_hash` or add an actual composed RGB565 hash. The harness retains only aggregate host mean/max, not per-frame timing or p50/p95, and tests only X=.65 / Y=.52 plus horizon 32/auto. For the “at all times” target, a future target campaign should save raw per-frame `interval_us`, simulation/raster/transfer times and hashes across X/Y and horizon endpoints, all three presets, and at least one complete map loop.

### P2 — composition is attractive but reads as a narrow canyon

The atlas shows three coherent material themes and clear low-camera depth. The warm, blue and green treatments separate well. Spatially, however, the repeated opposing walls and dominant central spire make the view read as a salt trench or canyon rather than open rolling dunes, matching the README's own visual note.

**Highest-value refinement for a more open composition:** broaden and flatten the low route in `buildWorld()` without adding depth samples. The current narrow bands are salt pan at `ribbon_distance <= 2` and low sand at `<= 4`; the cross-profile uses `20 + (32 - distance) * 3 / 4` and the camera is only 27–39 units high. Widen the pale salt lane to roughly ±4 cells and its low-sand shoulders to roughly ±8, then reduce the crest relief coefficient (for example from `3/4` to about `1/3`). Keep the sparse spires outside the widened ribbon. This should open more sky and sightline while retaining terraced silhouettes and the same 36-depth work cap; audition the result before adjusting draw distance.

### P2 — clarify palette-control behavior at integration

`renderSpan()` ignores the supplied `RenderContext` and expands a scene-local fixed RGB565 theme. That is consistent with the three named material presets, but global palette changes will not affect this scene. Confirm that behavior is intentional before registration, and document it in the scene controls if fixed themes are preferred.

## Evidence checks

- The 18 entries in `SHA256SUMS.txt` all verified against their files at review time.
- Independent MSVC Release rerun passed; hashes matched the checked-in native report.
- Xtensa GCC 8.4 syntax-only pass is recorded; it is not a linked target build.
- No Saltglass firmware, LCD readback, CYD FPS, or sustained stability evidence exists yet.
