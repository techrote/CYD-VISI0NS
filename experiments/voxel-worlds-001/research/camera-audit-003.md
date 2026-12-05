# Three-world camera recovery 003

## Scope and changes

This candidate implements the Rift and Cloudsea camera fixes from
[`camera-audit-002.md`](camera-audit-002.md) in
`src/population/worlds.cpp`.

- **The Amber Rift** now uses one periodic centerline function both when it
  builds the river and when it advances the camera. The sine phase is exactly
  periodic over 128 map cells; the camera tracks the interpolated centerline
  in Q8 and eases its heading toward a finite-difference tangent. X now sets
  forward speed, from 16 to 32 Q8 units per update. The route remains in the
  three-cell River band, which is passable to the camera at both Y extremes.
- **Cloudsea** moves its effective eye toward the requested Y altitude by at
  most two world units per update. During descent, it stops lowering if that
  would put the camera into blocking terrain, continues its bounded free-flight
  and slide logic, then resumes descent after reaching a clear cell. If both
  old axis probes block, it tries eight heading-ordered substeps of at most 32
  Q8 units. The recovery changes position only by a normal movement-sized
  step; it does not relocate the camera. Initialization raises the eye only
  when required to clear its initial cell.
- **Lumenopolis** remains on candidate-002's existing radius-29 ring route.
  Its route generation, city collider and preset-2 eye formula were not
  changed.

No Arena allocation was added. The existing allocations remain 16,384 bytes
for height, 8,192 for packed material and 76,800 for the indexed image, for a
total of 101,376 bytes. Cloudsea's effective-eye value is an ordinary scene
object field, outside the Arena.

## Native build and provenance

The native Release x64 target built successfully from the dirty worktree based
on source identity `e1a66ed71c97`. MSBuild reported one existing unrelated
warning at `src/display/damage.cpp(8,6)` (`C4127`, constant conditional); there
were no errors.

```powershell
& 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\MSBuild\Current\Bin\MSBuild.exe' `
  build-voxel-worlds\visions.vcxproj /p:Configuration=Release /p:Platform=x64 /m /v:q
```

Native command receipts reported `evidence=native-host`, `source=e1a66ed71c97`
and `source_dirty=true`. They are host renders, not CYD results.

## Reproducible fixed-altitude cohorts

Each command renders 180 native 320×240 PPM frames after zero warm-up steps.
PowerShell file hashes below were computed over the resulting PPM files.

```powershell
build-voxel-worlds\Release\visions.exe sequence --scene voxelworld --preset 1 --seed 1464816204 --x 0.5 --y 0 --warmup 0 --frames 180 --stride 1 --out out/camera-audit-003-rift-y0
build-voxel-worlds\Release\visions.exe sequence --scene voxelworld --preset 1 --seed 1464816204 --x 0.5 --y 1 --warmup 0 --frames 180 --stride 1 --out out/camera-audit-003-rift-y1
build-voxel-worlds\Release\visions.exe sequence --scene voxelworld --preset 0 --seed 1464816204 --x 0.5 --y 0 --warmup 0 --frames 180 --stride 1 --out out/camera-audit-003-cloudsea-y0
build-voxel-worlds\Release\visions.exe sequence --scene voxelworld --preset 0 --seed 1464816204 --x 0.5 --y 1 --warmup 0 --frames 180 --stride 1 --out out/camera-audit-003-cloudsea-y1
```

| World / Y | Frames | Distinct PPMs | First frame SHA-256 prefix | Last frame SHA-256 prefix |
|---|---:|---:|---|---|
| Rift / 0 | 180 | 144 | `CDFBB442745A` | `273202179124` |
| Rift / 1 | 180 | 151 | `4281E2CBC895` | `1328297831C3` |
| Cloudsea / 0 | 180 | 180 | `4EB36585C009` | `0EE224D7A404` |
| Cloudsea / 1 | 180 | 180 | `1A3536D35E51` | `C1CEF59D8478` |

The distinct-frame counts confirm that each native run produces changing
images. Raster hashes do not isolate camera position from animated scene
content, so they are not a camera-motion telemetry substitute.

## Rift seam-crossing and retained city route

At X=1, the Rift advances 32 Q8 units per step. Starting at x=9, 960 updates
cross the map's x=128 seam and finish at x=1 after wrapping. Both altitude
endpoints completed without allocation failure:

```powershell
build-voxel-worlds\Release\visions.exe render --scene voxelworld --preset 1 --seed 1464816204 --x 1 --y 0 --frames 960 --out out/camera-audit-003-rift-seam-y0.ppm
build-voxel-worlds\Release\visions.exe render --scene voxelworld --preset 1 --seed 1464816204 --x 1 --y 1 --frames 960 --out out/camera-audit-003-rift-seam-y1.ppm
```

| Rift endpoint | Steps | Arena bytes | Frame hash | State hash |
|---|---:|---:|---|---|
| Y=0 | 960 | 101,376 | `faf979f9b5694c40` | `9945bcccf14fbe03` |
| Y=1 | 960 | 101,376 | `c102d1a57f9f2d5c` | `f6996b1edfa8985b` |

The city route was rendered to 3,500 steps at both steering and altitude
extremes. `arena_bytes` remained 101,376 in both receipts:

```powershell
build-voxel-worlds\Release\visions.exe render --scene voxelworld --preset 2 --seed 1464816204 --x 0 --y 0 --frames 3500 --out out/camera-audit-003-city-x0-y0.ppm
build-voxel-worlds\Release\visions.exe render --scene voxelworld --preset 2 --seed 1464816204 --x 1 --y 1 --frames 3500 --out out/camera-audit-003-city-x1-y1.ppm
```

| City endpoint | Steps | Arena bytes | Frame hash | State hash |
|---|---:|---:|---|---|
| X=0, Y=0 | 3,500 | 101,376 | `6d0140535ae21eca` | `96074538aafd7e91` |
| X=1, Y=1 | 3,500 | 101,376 | `ca400fb799c0e66e` | `4c9f379e1097c46b` |

These host receipts show the route remains renderable at both extremes; they
do not supersede the accepted candidate-002 CYD review.

## Remaining qualification

The native CLI accepts one constant Y value per run, so the Cloudsea altitude
transition and its “hold height while blocked, then descend” recovery were not
exercised as an automated mid-run parameter sweep. The CLI also has no
per-frame camera-position telemetry. Rift seam crossing was exercised by a
960-step host render, but low/high altitude camera motion and Cloudsea
recovery still need CYD visual review. No hardware was accessed during this
change.
