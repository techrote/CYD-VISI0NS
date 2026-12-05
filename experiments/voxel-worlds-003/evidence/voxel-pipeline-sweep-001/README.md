# Voxelworld physical pipeline sweep â€” 2026-12-04

This is a 30-case CYD benchmark of `voxelworld` under different strip heights, render-worker settings and LCD transports, using the currently selected candidate 006 split32 O2 app. Each case has 30 warmups and 96 timed presents. The mission board stayed at 240 MHz CPU / 40 MHz LCD, native 320Ã—240, HUD off, 8/16/4-row native strips, FPS cap disabled during timing, and the same seed/palette/parameters per preset. No firmware was flashed for this sweep.

## 20 FPS gate

The user relaxed the target to **20 FPS**. This report uses a strict per-sample limit of **50,000 Âµs**. A mode passes only if all 96 measured inter-present intervals are at or below that value. The raw sample stream is re-parsed by [`analyze_pipeline.py`](analyze_pipeline.py); it checks sequence completeness, computes the sample maximum, and verifies it against the result JSON.

| Preset | Best observed configuration | Median | P95 | Maximum | 96/96 â‰¤50,000 Âµs? |
|---:|---|---:|---:|---:|:---:|
| 0 | 16-row, parallel render + compute, stream | 46.003 ms (21.74 FPS) | 47.012 ms | 47.030 ms | Yes |
| 1 | 16-row, parallel render + compute, window | 54.000 ms (18.52 FPS) | 54.077 ms | 54.090 ms | No |
| 2 | 16-row, parallel render + compute, stream | 46.023 ms (21.73 FPS) | 46.984 ms | 47.115 ms | Yes |

Across all 30 cases, 10 modes passed the 96-sample gate. Preset 0 passes only with row parallelism enabled; preset 2 passes with the compute worker across strip sizes and with row parallelism; **preset 1 did not pass in any tested mode**. Thus the existing Voxelworld scene does not meet 20 FPS across every preset.

## What the slices show

- Strip height alone changes raster submission, but rows 4/8/16 have little effect on total interval for most matched settings.
- Parallel rows reduce measured raster time substantially. For preset 1, `rows16_compute1` drops median raster time from about 8.9 to 4.8 ms, while the full interval remains about 54 ms.
- On that preset, compute + parallel mode has median `sim_us=18.254 ms`, `raster_us=4.815 ms`, `wait_us=25.777 ms`, and `present_us=34.205 ms`. The remaining 20 FPS gap is outside the raster slice; render-worker and transport choices do not close it.
- Stream transport improves median interval by about 1.0 ms over window transport on presets 0 and 2; it does not help preset 1, where window transport has the lower observed maximum.
- Compute-worker mode gives the largest consistent improvement over serial mode; combining it with row-parallel rendering improves presets 0 and 2 further. All modes retain equal software state and frame hashes per preset.
- After worker allocation the device reported 128,184 bytes free internal heap and an 86,004-byte largest block in the final live status.

The userâ€™s new terrestrial-scene directionâ€”shorter far draw distance and a slightly more downward, isometric viewâ€”should reduce work while keeping more geometry near the viewer. Rift Causeway and Canopy candidates are being revised for that composition. Solar Flux keeps its centered forward-orbit framing.

## Evidence and reproduction

- `capture_pipeline_sweep.py`: status-gated live UART capture, 30 matched cases.
- `uart.jsonl`: timestamped exact TX/RX byte chunks.
- `results.json`: per-case configuration, interval/raster/presentation summaries and hashes.
- `summary.json` / `summary.csv`: per-case maximum and threshold decision.
- `preflight.json` / `final-status.json`: board identity and final live status.
- The application identity during the sweep was MAC `b8:bb:11:82:b2:24`, source commit `1671aa12eabf3c48362a38bd02579a01575ad5e7`, source tree `9ad0b629c1133a9b873903848a2f507fd5c47ea024f2ee27f90391f9e86e7a37`, running offset `0x190000`, VALID.

The software `frame_hash` is not an LCD readback or optical screenshot. Timing is live telemetry from the ESP32 and panel-presentation path. The sweep does not establish human visual quality or long-duration endurance.
