# Three-world camera audit 002

**Scope:** static camera/collision review of `src/population/worlds.cpp`, with
the current physical evidence for `CITY-CAMERA-RING-002` treated as the
baseline. This report does not change firmware. The risks below are derived
from current code paths; except for the installed city gallery route, they
have not yet been reproduced on the CYD.

## Current evidence

Candidate 002 is physically installed and booted on the mission CYD. Two
repeated campaigns each passed six 96-frame windows at the default seed and
`X=Y=0.5`. Serial and compute output matched for all three worlds, with zero
telemetry loss. The owner reviewed Lumenopolis on the board and reported that
the ring-road movement now looks spatially coherent. This is good evidence for
the city route at its gallery settings.

The route's longer native audit used one seed and default altitude. The
physical campaigns also used the default altitude. Neither proves camera
clearance at the `Y=0` and `Y=1` extremes, across seeds, or through a full city
orbit at both `X` extremes. These are the next camera-specific qualification
gaps.

## Findings

| Priority | Finding | Evidence and consequence | Recommended change |
|---|---|---|---|
| P1 | Cloudsea and Rift have no guaranteed escape when both axis probes are blocked. | In `Worlds::update` (around line 389), the camera tries a diagonal step, then an X-only or Y-only slide. If both axis cells block, position is unchanged. Angle still advances, so the scene can turn in place; at `X=0.5` that natural turn is only 11 phase units per step. The state hash is not a motion oracle: `stateHash()` also includes `frame_`, so it changes while camera position is stationary. | Add a bounded fallback when both probes block: test a small ordered set of sidestep/backstep candidates, then retain last-safe position and choose an explicit recovery heading. Count blocked and recovered steps in test-only telemetry. Do not add a screen overlay. |
| P1 | Rift follows a turning river with a camera path that does not track its centerline. | `buildRift()` bends the river by up to several cells as X changes, while initialization places the camera at `(9,64)` and the non-city update moves by a slowly turning vector. At `Y=0`, `cameraEye=56` and the collision threshold is 48. River and WetBank are passable, but Sand is at least 62 and blocks. For seed `1464816204`, the source formula gives river center `y=67` at `x=12`; a camera still near `y=64` then meets Sand. The slide code can steer laterally, but there is no guarantee it follows the bend smoothly. | For the Rift, derive a low-cost camera target from the same river center function used to build the map. Move toward the centerline and point along its tangent; retain the current collider as a safety net. Test both low and high eye heights. |
| P2 | Changing altitude can make the current cell invalid without triggering a recovery check. | `setParameters()` accepts a new Y value immediately. `blocksCamera()` is called only for proposed positions during the next update; it does not first validate or evacuate the camera's existing cell against the new `cameraEye()`. This affects all free-flight presets most and is a useful corner case even if touch altitude changes are gradual. | When altitude crosses the obstruction threshold, validate the current cell and relocate to the nearest cell that meets the scene's clearance rule, or clamp altitude to a safe range for the current position. Make the adjustment deterministic. |
| P2 | The Rift river bend is almost, but not exactly, periodic at the 128-cell X seam. | `worldNoise()` wraps by 128 cells, but the bend phase adds `x*533`. A 128-cell advance adds 68,224 phase units, or a residual 2,688 units after one sine turn. Reproducing the current formula for seed `1464816204` gives bend 2 at X=127 and bend 1 at X=0: a one-cell centerline step at the wrapped seam. It is small, but can make the river kink when a camera follows it. | Use a phase increment that divides the 65,536-unit sine period over 128 cells, or blend the two edge samples before applying the bend. Add a seam-continuity assertion for centerline and height. |
| P3 | City route progress currently depends on every proposed point passing the guard. | The radius-29 orbit stays on a ten-cell boulevard, about five cells from nearby lots. The city collider checks a 5×5 neighborhood from Avenue/Sand cells and rejects tall Building/Spire/Stone/Verdant. The installed route passed its long host audit and owner review; no city stall has been observed. If a future road-width, altitude or collision change rejects the next point, however, `route_phase_` is not advanced and that same point is retried each frame. The city image also has no independent time-varying element to mask a freeze. | Keep the route and collision guard. Assert that every supported city phase and altitude accepts a next point; if a guard rejection becomes possible, advance to a bounded safe phase and record the recovery. Test more than the 96-frame gallery segment. |
| P3 | Cloudsea's free-flight collider has no clearance radius. | For this preset the eye ranges from 102 to 158 and the blocker threshold is eye minus 8. At low Y, tall island cells can block the camera; at high Y the threshold can exceed all island tops, removing horizontal collision entirely. The current start is in a gap, but future steering can graze a mesa at low altitude. | Use a one-cell look-ahead/side clearance around the centerline, with a recovery route toward the next clear-air gap. Preserve enough freedom for the islands to feel explorable. |

## Reproducible native checks

The native evaluator accepts `seed`, `X` and `Y`. These runs produce native
320×240 sequences with no scaling or text overlay:

```powershell
build-voxel-worlds/Release/visions.exe sequence --scene voxelworld --preset 1 --seed 1464816204 --x 0.5 --y 0 --frames 180 --stride 1 --out out/rift-low-y0
build-voxel-worlds/Release/visions.exe sequence --scene voxelworld --preset 1 --seed 1464816204 --x 0.5 --y 1 --frames 180 --stride 1 --out out/rift-high-y1
build-voxel-worlds/Release/visions.exe sequence --scene voxelworld --preset 0 --seed 1464816204 --x 0.5 --y 0 --frames 180 --stride 1 --out out/cloudsea-low-y0
build-voxel-worlds/Release/visions.exe sequence --scene voxelworld --preset 2 --seed 1464816204 --x 0 --y 0 --frames 3500 --stride 1 --out out/city-x0-y0
build-voxel-worlds/Release/visions.exe sequence --scene voxelworld --preset 2 --seed 1464816204 --x 1 --y 1 --frames 3500 --stride 1 --out out/city-x1-y1
```

For a meaningful motion gate, add a test-only camera receipt containing
`camera_x`, `camera_y`, `angle`, blocked-step count and recovery count per
frame. Check that the position changes when movement is expected; hashes that
include `frame_` alone cannot detect a stationary camera. Assert no sample is
inside a solid cell, the city route remains outside its two-cell clearance
zone, and all camera positions wrap inside `[0, 32768)`.

## Physical follow-up matrix

Extend the matched capture plan so each world can be benchmarked at `Y=0`,
`Y=0.5`, and `Y=1`, with `X=0`, `0.5`, and `1` for 96 frames after the same
warm-up. Prioritize Rift at low Y, Cloudsea at low Y, and City at both X
extremes. Retain one 4,000-step city movement cohort and repeat it at a second
seed. Record camera displacement in addition to FPS, P95 interval, heap and
exact output hashes. These parameter sweeps should remain visually checked by
the owner because an escape path can be collision-free while still scraping
or facing a wall.
