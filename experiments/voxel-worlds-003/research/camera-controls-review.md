# Voxel camera controls review

**Review scope:** source review of Cloudsea Archipelago, The Amber Rift, Lumenopolis and Tidelock at repository HEAD `e6e2647bacc5712860c5c85941c56785cf6bc1af` (2026-12-04). This is not a hardware qualification. It preserves the native 320×240 output, keeps the HUD out of the world view, and assumes the approved 240 MHz CPU / 40 MHz LCD SPI operating point.

## Recommendation

Keep the default `X=0.5, Y=0.5`. Make the control names preset-aware: the current shared “Flight / Altitude” label is misleading for a river-following car and an orbital city route. Keep travel controls nonzero at their low endpoint so every world continues moving, but describe that endpoint as **slow** rather than stopped.

Cloudsea needs the most attention. Its X value changes heading curvature while its translation step stays fixed; at the ends it turns much more sharply than the midpoint. Keep X as a steering control, rename it, and reduce/soften its end sensitivity before calling it flight. The other three scenes expose understandable speed/orbit and eye-height controls. Their current endpoints look safe from the code and host evidence, but the new Tidelock and candidate-004 world endpoints still need live LCD review.

## Current mappings and endpoint review

All controls are clamped to `[0,1]`. `dt` is fixed at 1/60 per update, and the simulation advances once per presented frame. Thus the world’s real-time travel rate scales with the achieved FPS; the per-frame figures below are the dependable quantities.

| Scene | X now | Y now (eye height) | Endpoint judgement |
|---|---|---|---|
| Cloudsea (world preset 0) | Heading increment is `int((X−0.5)×420)+11` phase units/update. Translation is always up to 32 Q8 units = 1/8 map cell/update along that heading. X=0/0.5/1 gives about −1.09°/+0.06°/+1.21° per update. | Requested eye is `102 + round(56Y)`: 102–158; boot Y=.5 starts at 130. Height rises at most 2 world units/update. Descent waits if the lower eye would hit terrain, then resumes after the current cell clears. | Y=0 is the terrain-clearance edge; high terrain can hide most of the lower view. Y=1 gives a much higher island view. Both have changing host sequences, but the earlier host audit did not test a mid-run altitude transition. Collision checks protect the current cell, not a radius around the camera. X extremes produce tight arcs/near-orbits, so they are not intuitive travel-speed endpoints. |
| Amber Rift (world preset 1) | Forward speed is 16–32 Q8 units/update = 1/16–1/8 cell/update. At 30 presented FPS that is about 1.9–3.75 cells/s; at 60 FPS, 3.75–7.5 cells/s. The camera follows the river’s periodic centerline and tangent. | `64 + round(48Y)`: 64–112; boot Y=.5 is 88. River maximum height is 58, so Y=0 is six units above the water surface and intentionally skims it. | The corrected Y=0 host view begins with a broad water foreground and opens into a readable channel by frame 180; Y=.5 and 1 show the canyon from the first frame. All 180-frame host sequences changed, and the X=1 seam crossing passed at both Y ends. These are software renders, not LCD acceptance. Candidate 004 is not yet physically qualified. |
| Lumenopolis (world preset 2) | Orbit phase advances 16–32 units/update around a radius-29-cell ring; the camera and tangent-facing view advance together. One orbit is 4096 updates at X=0 and 2048 at X=1 (about 136/68 seconds at 30 FPS). | `66 + round(18Y)`: 66–84; boot Y=.5 is 75. Roads peak near 61. Collision checks protect the route from nearby solid lots. | Low Y gives a street-level view; high Y raises the view 18 world units and should show more of the plan. Both extremes completed 3500-step native renders, but that paired test used (X=0,Y=0) and (X=1,Y=1), not the full cross-product. The owner reviewed the ring-road camera and said it looked spatially coherent. New endpoint screenshots still merit review. |
| Tidelock (three canyon presets) | Travel speed is 76–164 Q8 units/update = 0.30–0.64 cell/update. At 30 FPS this is about 8.9–19.2 cells/s. The centerline and camera tangent update together; a 128-cell loop is roughly 431–200 updates. | `58 + round(8Y)`: 58–66; boot Y=.5 is 62. Channel water is 44–48 and floor is 54–56, leaving a very low 2–4-unit floor clearance at Y=0 while remaining over the center channel. | The 8-unit range should make a visible low-to-raised perspective change, while preserving the intended close-to-ground feel. X=1 completes a loop quickly; X=0 is still moving. There is no route collision check in this scene, so verify that the centerline always remains in water and that the lowest eye never reads as ground clipping. This candidate has not been physically qualified. |

**Units:** Q8 positions use 256 units per map cell. Phase is a 65,536-unit turn. Travel rates quoted per second multiply per-update movement by the actual presentation rate; they are illustrations, not claimed measurements.

## Proposed control names and behavior

Keep the serial command and normalized X/Y contract stable. Change the displayed names in a later UI/control pass rather than adding labels or test graphics over the native-resolution scene.

| Scene | X label | Y label | Recommended interpretation |
|---|---|---|---|
| Cloudsea | **Steer** | **Altitude** | Midpoint means nearly straight ahead; ends mean gentle left/right curvature. Reduce or soften the current end rates so holding an endpoint does not turn the view into a tight loop. Keep the bounded collision recovery. If speed control is wanted later, add it separately from steering. |
| Amber Rift | **Travel speed** | **Eye height** | Slow at 0, normal at .5, fast at 1. Retain the above-water minimum. |
| Lumenopolis | **Orbit speed** | **Eye height** | Slow/normal/fast around the guarded civic ring. Keep the accepted radius and route; expose one complete-loop duration in control help if the UI later has room. |
| Tidelock | **Travel speed** | **Eye height** | Slow/normal/fast along the canyon waterline. Verify speed endpoints visually because this range is much faster per frame than the Rift’s. |

For non-Cloudsea scenes, Y changes the projected eye immediately. A future external controller should ramp large Y changes over several frames so the perspective moves smoothly. Cloudsea already eases eye height internally, but a descent may wait at its current safe height. Do not claim that a requested Y has been reached until the effective eye-height telemetry confirms it.

## Physical sweep matrix

Use the mission CYD only after its identity is confirmed and the correct candidate is installed. This review itself did not operate hardware. Preserve the normal clocks (240 MHz CPU / 40 MHz LCD SPI), native 320×240 rendering, HUD off, no overlays, and a fixed seed. For timing comparisons use the same display pipeline in every case. The best measured path on the earlier candidate-002 image was 16-row strips, compute enabled, parallel span rendering and stream transport; recheck it on candidate 004 before treating it as the new baseline. Separately record any camera case that uses a different pipeline. Capture LCD GRAM readbacks at the beginning and end of each endpoint cohort.

### Short parameter grid

Run the 3×3 grid below for each world: **36 windows total**. Hold each X/Y pair constant during one timing window; change parameters between windows. Use 30 warm-up updates and 96 measured updates, cap=0, and preserve the same seed and palette per world. Capture the accepted X/Y values from the firmware receipt for every window.

| Case | X | Y | Purpose |
|---|---:|---:|---|
| low / low | 0 | 0 | Slowest route / lowest view; inspect water or terrain clearance. |
| low / middle | 0 | .5 | Slow travel at the normal eye height. |
| low / high | 0 | 1 | Slow travel at the high view. |
| middle / low | .5 | 0 | Default motion at the lowest eye setting. |
| default | .5 | .5 | Reference workload and visual baseline. |
| middle / high | .5 | 1 | Default motion at the highest eye setting. |
| high / low | 1 | 0 | Fastest/tightest motion at minimum eye height. |
| high / middle | 1 | .5 | Fast motion at the usual view. |
| high / high | 1 | 1 | Fastest/tightest motion at maximum eye height. |

Record scene/preset, X, Y, source hash, seed, palette, CPU/SPI clocks, pipeline, FPS and p50/p95 frame interval, heap/largest block, telemetry drops, and screenshot/readback hashes. Judge the images as native 320×240 LCD readbacks. Do not use the state hash alone to infer camera motion: frame counters and animated water/clouds can change it while a camera is stationary.

### Transition and route checks

| Scene | Physical sequence after the short grid | Pass condition |
|---|---|---|
| Cloudsea | At X=.5, hold Y=0 for 180 updates, raise to Y=1, then lower to Y=0 for at least 180 updates. Repeat the transitions at X=0 and X=1 if the centerline route remains clear. | No sudden camera relocation or geometry penetration; ascent approaches target at no more than 2 units/update. A descent that is safety-held must eventually resume after the route finds clear air. Confirm the lower endpoint remains visually navigable. |
| Amber Rift | At X=1, run at least 960 updates at Y=0 and again at Y=1 to cross the map seam. At X=0, run about 1904 updates to cross from the initial x≈9 position. Ramp Y=0→1→0 between long runs and inspect the first few frames after each change. | River stays centered through the seam; the low endpoint remains above water; no repeated stationary frame or frozen route. |
| Lumenopolis | Run one orbit at each speed end: 4096 updates at X=0 and 2048 at X=1. Use Y=0 for the lower sweep and Y=1 for the upper sweep; add the missing cross-pairs if either endpoint shows a collision or visual stall. | Route completes without collision stalls, camera/building overlap, or an implausibly abrupt height change. Retain the owner-accepted ring framing at default settings. |
| Tidelock | Run at least one full 128-cell loop at X=0 and X=1 for each preset, first at Y=0 then at Y=1. Ramp Y between loops. | Centerline remains on the channel; low eye stays above the channel floor; high eye remains a low-camera canyon view rather than a distant overview. No pan/position jumps at the map seam. |

For a camera-motion gate beyond human review, add test-only receipts for camera position, eye height, heading, blocked/recovery count and route phase. Keep those values in serial evidence, never as on-screen overlays. The current `tools/evaluate.py` benchmark validator requires `X=Y=0.5`; it will reject other parameter values even though firmware accepts the live `params X Y` command. Parameter sweeps therefore need a sweep-aware capture driver/validator before these cases can be recorded through the existing `capture` plan.

## Evidence limits and source references

- [Camera audit 004](../../voxel-worlds-001/research/camera-audit-004.md) has the corrected Rift eye mapping, 180-frame native outputs and both endpoint seam runs. It explicitly says candidate 004 has not been installed or physically qualified.
- [Camera audit 003](../../voxel-worlds-001/research/camera-audit-003.md) records the earlier Cloudsea/Rift host motion checks, city long renders and the lack of automated Cloudsea transition testing.
- [Camera audit 002](../../voxel-worlds-001/research/camera-audit-002.md) retains the historical collision risks, including Cloudsea’s lack of a clearance radius and the need for camera-position telemetry.
- Mappings reviewed in [`worlds.cpp`](../../../src/population/worlds.cpp), [`tidelock.cpp`](../../../src/population/tidelock.cpp) and scene labels in [`population.cpp`](../../../src/population/population.cpp). Current output remains native resolution with no on-screen diagnostic overlay.
