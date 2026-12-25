# Stormglass l/m/n physical results

Mission COM28, MAC `b8:bb:11:82:b2:24`; first-frame self-test PASS; running/selected slot `0x10000` VALID. CPU/LCD 240/40 MHz, application O3, dependencies O2, native 320×240 RGB565, 16-row strips, no PSRAM or overclock.

Source `9d3ce64d9933048e745a4977de1d61693929fc56` (clean); tree `5411fd31f6cf15d69abb43a873d3582860169853402e55e70c5b992665f32c45`; app `86e07ef403fbd50ff064aaab3f3f4f505afc3040d5f81cd68b05303d9576dc72`, 777,472 B.

[Exact package](installed-image-001/ota-app-only/manifest.json), [retained-session installation](install-candidate-001/receipt.json).

## Primary-scene matrix

Three scenes × three presets × window/stream × two repeats. Each cohort has 30 warmups then 96 measured frames: one fixed simulation step per present, parameters 0.5/0.5, automatic horizon, HUD/cap/damage off, raster and compute workers on. Every frame generates and submits all 76,800 pixels. Normal interactive catch-up is outside this matrix.

| Scene | Frames | Median FPS | Average FPS | Peak FPS | Worst ms | Update ms | Present ms |
|---|---:|---:|---:|---:|---:|---:|---:|
| Lantern Gorge | 1152 | 23.71 | 23.59 | 24.34 | 43.190 | 5.805 | 34.941 |
| Amber Shear | 1152 | 17.53 | 17.47 | 18.08 | 58.163 | 20.964 | 34.700 |
| Breakwater Switchback (serial) | 1152 | 18.11 | 17.93 | 18.81 | 59.119 | 18.974 | 34.849 |

FPS pools presets/transports. Median FPS is the reciprocal nearest-rank median interval; average FPS is total frames/total intervals; peak is the shortest interval. Update/present columns are medians and not additive CPU occupancy. Reproduce the table with `python write_report.py`.

All **3,456/3,456** intervals pass 83,333 µs; **0** meet the 35,714 µs stretch. Pooled P95/P99/worst: 58.050/58.842/59.119 ms. Minimum free heap/largest block: 128,128/86,004 B. No invalid attempts or telemetry loss. All 36 final frame/state pairs match the 126-step native oracles; all nine preset groups match across transports and repeats.

[Per-configuration CSV](qualification-001/groups.csv), [raw UART audit](qualification-001/analysis.json), [native audit](qualification-001/host-oracle-audit.json).

## Same-image kernel and schedule comparison

Preset 0, window transport, raster worker enabled; update worker off/on, two
96-frame repeats. The 24 cohorts / 2,304 frames passed raw UART and native
oracle audits. All six kernel selections have identical final output to their
primary scene. Every interval passes 12 FPS; none reaches 28 FPS.

| Kernel / schedule | Compute worker | Median update | Median interval | Worst interval |
|---|---:|---:|---:|---:|
| Lantern direct | 0 | 15.557 ms | 52.014 ms | 53.049 ms |
| Lantern visibility only | 0 | 15.838 ms | 52.999 ms | 53.117 ms |
| Lantern bounded | 0 | 11.262 ms | 48.000 ms | 49.037 ms |
| Lantern direct | 1 | 8.069 ms | 44.998 ms | 46.071 ms |
| Lantern visibility only | 1 | 8.206 ms | 44.999 ms | 46.068 ms |
| Lantern bounded | 1 | 5.802 ms | 42.829 ms | 43.167 ms |
| Breakwater serial | 0 or 1 | 18.737 ms | 55.115 ms | 59.043 ms |
| Breakwater interleaved | 0 | 18.741 ms | 55.119 ms | 59.039 ms |
| Breakwater interleaved | 1 | 9.088 ms | 45.786 ms | 47.186 ms |
| Breakwater grouped four | 0 | 18.741 ms | 55.119 ms | 59.039 ms |
| Breakwater grouped four | 1 | 9.099 ms | 45.791 ms | 47.172 ms |

- Bounded Lantern traversal cuts update time by 27.6% on one core and 28.1%
  with the update worker relative to direct traversal. Complete-frame medians
  improve by 7.7% and 4.8%, respectively.
- Visibility-only work reduction does not produce a speed gain here. Its
  one-core update is 1.8% slower than direct division. Preserve this negative
  evidence; a source operation count does not specify target cycle cost.
- Breakwater interleaving with the worker cuts update time about 51.5% and
  complete-frame interval about 16.9%. Grouped-four is effectively tied in
  these repeats; there is no supported reason to prefer its extra mapping.
- Serial Breakwater ignores the update-worker setting, confirmed by its
  matching timings. The selected runtime is interleaved, Tidal palette, HUD
  off, cap30, with advancing steps and VALID identity verified afterward.

[Kernel CSV](kernels-001/groups.csv), [raw UART audit](kernels-001/analysis.json),
[native audit](kernels-001/host-oracle-audit.json), [selected runtime](selected-runtime-001/status.json).

## Open work

Across both matrices, 60 cohorts / 5,760 timed frames passed the interval floor
and every final software frame/state pair matched its native oracle. Separate
DMA-preparation, Amber-kernel and exact update-batching candidates remain outside
this image and have no physical speedup result yet. Longer endurance, full
interactive timing and owner panel review remain open. Software hashes do not
read LCD GRAM or measure optical cadence, tearing or physical touch latency.

![Exact native software oracles](host-oracles-001/primary-contact-sheet.png)

These are native host frames, not LCD captures. Labels are outside the scene pixels. The [host reference guide](host-oracles-001/README.md) records raw RGB565 bytes, hashes and benchmark step semantics.
