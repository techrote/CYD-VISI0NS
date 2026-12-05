# Voxel scene >28 FPS physical campaign

`capture_scene_matrix.py` measures complete native 320×240 displayed-frame
intervals for one or more registered scenes on the mission CYD. It is an
OTA-aware, status-identity-gated companion to the existing legacy capture
tools. It does not flash firmware or claim panel-pixel readback.

The campaign is deliberately fixed to COM28 and the expected mission MAC
`b8:bb:11:82:b2:24`. It opens UART with DTR and RTS low, then verifies the
board, CPU/LCD clocks, flash/PSRAM profile, ready state, running and selected
valid OTA slot, and full source-tree fingerprint against the supplied nested
`ota-app-only` manifest before issuing any state-changing command. COM16 and
COM27 cannot be selected by this tool. On a failed identity check it sends no
configuration/restore commands.

Each cohort uses 96 timed frames and records every interval, update, raster,
present, heap, largest-block, frame-hash and state-hash field in raw UART and
machine-readable results. The default runs all three presets, both `window`
and `stream` transport, six consecutive cohorts per configuration, with
parallel and compute enabled, 16-row strips, palette 0, the default scene
model, automatic horizon, HUD off, no FPS cap, and one fixed simulation step
per present. Supply repeated `--params X Y` pairs to check parameter extremes;
the default is `(0.5,0.5)`. The strict
stretch gate is **every interval ≤35,714 µs** (strictly faster than 28 FPS);
report median, p95 and maximum as well as the count over that gate. The later
framing campaign uses a separate analyzer for the owner's relaxed 12 FPS floor
(≤83,333 µs per sample). Host timing and operation counts never qualify this
physical target.

Telemetry's dropped-line field is a lifetime counter, so the adapter records
the configured status baseline and rejects a cohort only if the counter
increases before `bench_end` or an external command occurs. Malformed UART
records are retained as hex, and the adapter drains through `bench_end` before
retrying an incomplete cohort; it never sends a restore command into a running
benchmark.

Current Saltglass example, from the repository root, after the exact
firmware package has been installed and its source tree is unchanged:

```powershell
python experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/capture_scene_matrix.py `
  --package out/voxel-saltglass-depth72-001/ota-app-only `
  --scene saltglass `
  --params 0.0 0.0 --params 0.0 1.0 --params 1.0 0.0 --params 1.0 1.0 `
  --params 0.5 0.5 `
  --output experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/physical-001
```

The current depth72 image registers the tested IDs `voxelworld`, `tidelock`,
`riftvoxel`, `canopy`, `saltglass` and `solarflux` as well as the other
Foundation scenes. `skyreef` and `abyssal` remain unregistered prototypes and
must not be requested until they are integrated into a new target package.
The output directory must be new. Raw UART RX/TX is saved to `uart.jsonl`;
`results.json` retains the verified initial status and each complete cohort,
and `summary.json` contains the compact comparison table. A capture that
fails a check is retained as `FAILED_CAPTURE`; it is not a performance pass.
After the measurements the tool checks identity again and restores the normal
30 FPS application settings, automatic horizon, and the first tested scene (or
the explicit `--leave-scene`). If identity cannot be revalidated, it sends no
restore command and records a restore error.

The board has no LCD GRAM readback interface. Visual acceptance remains a
separate physical observation; the frame hashes in UART are software hashes.

## Current framing and depth evidence

The [physical framing campaign README](physical-framing-ab-001/README.md)
records the depth48/56/72 app installs, matched 576-sample comparisons for
each Saltglass depth, the 90-cohort terrain camera matrix, and a separate
nine-cohort Solar Flux horizon run. The combined analysis contains 99 cohorts
and 9,504 samples across six voxel families. Every sample was ≤56,059 µs, so
all passed the requested 12 FPS interval limit. This was one cohort per
camera configuration, not repeated endurance qualification.

The [reproducible framing analyzer](analyze_scene_camera_matrix.py) verifies
all six scene families' horizon rows through software-frame hashes. The
[draw-depth analyzer](analyze_physical_depth_sweep.py) shows that depth56/48
reduce maximum projection visits but do not materially improve Saltglass's
~37 ms full-frame cadence. Full-quality max-depth72 remains the installed
default. Results include software hashes rather than physical LCD readback.
