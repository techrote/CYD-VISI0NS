# Three-scene voxel stress qualification

**Run:** `scene-trio-stress-qualification-001`  
**Mission CYD:** COM28, MAC `b8:bb:11:82:b2:24`  
**App SHA-256:** `3565b8399daba5e556c2ebe7e08b2086373638b916c89b2ff9e6bb593f8d7500`  
**Source-tree SHA-256:** `d05863a6c4cf0d1ad2851fdb442c5c7baed326c9c8a51dcd6d0a228b83c6cad7`

## Stress configuration

All scenes were measured at native 320×240 RGB565, O2, 240 MHz CPU, 40 MHz LCD SPI, 16-row window transfers, dual-core raster enabled, compute worker enabled, normalized route pace and eye height `1.0`, and horizon row 32. Each of the three scene presets received three separate 96-frame cohorts.

## Results

| Scene | Cohorts | Frames | Median | p95 | Maximum | Slowest observed | Free heap min | Largest block min | 12 FPS every sample |
|---|---:|---:|---:|---:|---:|---:|---:|---:|:---:|
| `stormglass` | 9 | 864 | 50,997 µs | 51,105 µs | 51,208 µs | 19.53 FPS | 126,944 B | 86,004 B | PASS |
| `verdantsink` | 9 | 864 | 69,308 µs | 71,930 µs | 72,309 µs | 13.83 FPS | 127,020 B | 86,004 B | PASS |
| `citadelpass` | 9 | 864 | 50,984 µs | 51,182 µs | 51,407 µs | 19.45 FPS | 127,672 B | 86,004 B | PASS |

The campaign contains **27 cohorts / 2,592 complete frame samples**. Pooled median/p95/maximum intervals are 51,039/71,478/72,309 µs. The slowest observed cadence is 13.83 FPS; the all-samples 12 FPS deadline is 83,333 µs. Overall: **PASS**.

## Interpretation and limits

Every sample was a complete, unscaled 320×240 frame with one fixed simulation step. UART telemetry had no per-cohort loss. The frame hashes identify firmware-rendered pixel sequences; this CYD has no LCD GRAM readback, so the capture does not prove panel-pixel identity or optical presentation quality. The 27-cohort run is a repeated stress qualification at the tested route/camera settings, not a multi-day thermal or power-cycle endurance test.

The three scenes meet the measured 12 FPS floor at this operating point. Verdant Sink has the smallest margin and remains pending a visual correction for spatial coherence; its current measurements are a pre-fix performance baseline and must not be carried over to a revised image.

## Raw evidence and reproduction

- `../results.json` — parsed request/cohort/sample records and exact initial/final status bundles.
- `../summary.json` — per-cohort summary.
- `../uart.jsonl` — timestamped raw TX/RX bytes.
- `../manifest.json` — copied package manifest for the run.
- `analysis.json` — this analyzer's validated machine output.
- Firmware package: `out/voxel-scene-trio-physical-001/ota-app-only/`.

Re-run with:

```powershell
python experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/analyze_scene_trio.py
```
