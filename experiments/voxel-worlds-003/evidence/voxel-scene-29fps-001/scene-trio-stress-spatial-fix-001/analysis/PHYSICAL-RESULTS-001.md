# Three-scene voxel stress qualification

**Run:** `scene-trio-stress-spatial-fix-001`  
**Mission CYD:** COM28, MAC `b8:bb:11:82:b2:24`  
**App SHA-256:** `cf365ff510855d192faa80e6621fcf589336c07c26123d485b7e1551ff33b16c`  
**Source-tree SHA-256:** `375f40b016d68a6b8d29dc678a981af4c82e43d144b4c187c0e6abff053d92b1`

## Stress configuration

All scenes were measured at native 320×240 RGB565, O2, 240 MHz CPU, 40 MHz LCD SPI, 16-row window transfers, dual-core raster enabled, compute worker enabled, normalized route pace and eye height `1.0`, and horizon row 32. Each of the three scene presets received three separate 96-frame cohorts.

## Results

| Scene | Cohorts | Frames | Median | p95 | Maximum | Slowest observed | Free heap min | Largest block min | 12 FPS every sample |
|---|---:|---:|---:|---:|---:|---:|---:|---:|:---:|
| `stormglass` | 9 | 864 | 51,001 µs | 51,148 µs | 52,091 µs | 19.20 FPS | 126,944 B | 86,004 B | PASS |
| `verdantsink` | 9 | 864 | 71,676 µs | 72,796 µs | 73,323 µs | 13.64 FPS | 127,020 B | 86,004 B | PASS |
| `citadelpass` | 9 | 864 | 50,984 µs | 51,222 µs | 51,398 µs | 19.46 FPS | 127,672 B | 86,004 B | PASS |

The campaign contains **27 cohorts / 2,592 complete frame samples**. Pooled median/p95/maximum intervals are 51,038/72,093/73,323 µs. The slowest observed cadence is 13.64 FPS; the all-samples 12 FPS deadline is 83,333 µs. Overall: **PASS**.

## Interpretation and limits

Every sample was a complete, unscaled 320×240 frame with one fixed simulation step. UART telemetry had no per-cohort loss. The frame hashes identify firmware-rendered pixel sequences; this CYD has no LCD GRAM readback, so the capture does not prove panel-pixel identity or optical presentation quality. The 27-cohort run is a repeated stress qualification at the tested route/camera settings, not a multi-day thermal or power-cycle endurance test.

The three scenes meet the measured 12 FPS floor at this operating point. The corrected Verdant Sink camera-space, fixed-point depth and terrain projection in this exact image has now been physically measured. Timing passes the tested 12 FPS floor; visual acceptance remains a separate judgement. The one-shot startup `ota_self_test` event is not present in the retained campaign log; the identity-matched ready response and VALID slot do not replace that missing event.

## Raw evidence and reproduction

- `../results.json` — parsed request/cohort/sample records and exact initial/final status bundles.
- `../summary.json` — per-cohort summary.
- `../uart.jsonl` — timestamped raw TX/RX bytes.
- [`../image-provenance-001/IMAGE-PROVENANCE.md`](../image-provenance-001/IMAGE-PROVENANCE.md) — retained image provenance and post-reset status notes.
- [`../image-provenance-001/ota-app-only/manifest.json`](../image-provenance-001/ota-app-only/manifest.json) and [`firmware.bin`](../image-provenance-001/ota-app-only/firmware/firmware.bin) — exact retained package manifest and installed application image.
- `../after-owner-reset-uart.json` and `.raw` — identity-matched read-only status after the owner's ordinary reset; raw UART also records an unsupported exploratory command after the status bundle.
- `analysis.json` — this analyzer's validated machine output.
- Original build package: `out\voxel-verdant-spatial-fix-001\ota-app-only/`; a byte-verified durable copy is in `../image-provenance-001/ota-app-only/`.

Re-run with:

```powershell
python experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/analyze_scene_trio.py
```
