# Renaissance / Expedition physical qualification 001

## Result

**PASS at the accepted 12 FPS floor:** 13,824/13,824 timed frames were at or below 83,333 µs. **28 FPS stretch:** 0/13,824 met 35,714 µs. No invalid cohort, malformed UART record, or telemetry-drop increase was recorded.

This is a physical full-frame timing qualification for the exact O2 app below. It measures firmware render/submit/transfer service intervals and does not measure panel scanout, optical tearing, or contact-to-photon latency. No owner visual acceptance is implied.

## Firmware and hardware provenance

- Mission CYD: `ESP32-2432S028R-ILI9341`, `ESP32-D0WD-V3`, MAC `b8:bb:11:82:b2:24`; COM28.
- O2 image SHA-256: `69965b8fc90eb9c8638e44d75f369e40a7f4a404dc10dc9d30d90473924b28c2`; 675,696 bytes, installed app-only at `0x10000`.
- Source commit: `6e8281fc56e2`; full source-tree digest `d626c7918a3ff1854b9e65615be2586eb0736cd445e5c3abdff04910dd7c4424`.
- CPU 240 MHz; LCD SPI 40 MHz; 320×240 RGB565; no PSRAM.
- Running and selected OTA slot `0x10000`, VALID state `2`.
- Build command: `python -m platformio run -e cyd-serial-ota-experimental`; O2, no clock changes.
- Target build: static RAM 42,244 B; PlatformIO reports 675,325 B in its 1,572,864-byte application slot. Packaged ESP image 675,696 B.

## Method

Four scene IDs × three presets × two transports × six repeats. Each repeat warmed 30 frames and recorded 96 timed full-frame presentations: 144 cohorts, 13,824 timed frames. Native 320×240 output, HUD off, `params=(0.5,0.5)`, automatic horizon, one fixed simulation step per present, no FPS cap, 16-row strips, parallel rendering and compute enabled. All 76,800 pixels were generated and transmitted per frame. Window and stream results use identical seeds and produced identical frame/state hashes in every paired scene/preset/repeat.

## Matched transport results

P50/P95/max intervals are pooled from 576 frames per cell. Median FPS is 1,000,000 divided by the P50 interval; it is not a peak-frame rate.

| Scene / preset | Window P50 / P95 / max (ms) | Window median FPS | Stream P50 / P95 / max (ms) | Stream median FPS | ≤12 FPS samples | ≤28 FPS samples |
|---|---:|---:|---:|---:|---:|---:|
| voxelworld / 0 | 49.001 / 49.028 / 49.075 | 20.41 | 48.000 / 48.033 / 49.008 | 20.83 | 1152/1,152 | 0/1,152 |
| voxelworld / 1 | 50.998 / 51.045 / 52.110 | 19.61 | 50.996 / 51.050 / 51.097 | 19.61 | 1152/1,152 | 0/1,152 |
| voxelworld / 2 | 45.997 / 46.102 / 46.179 | 21.74 | 45.038 / 46.045 / 46.099 | 22.20 | 1152/1,152 | 0/1,152 |
| tidelock / 0 | 45.987 / 47.008 / 47.057 | 21.75 | 45.966 / 46.071 / 46.266 | 21.76 | 1152/1,152 | 0/1,152 |
| tidelock / 1 | 45.009 / 46.004 / 46.087 | 22.22 | 44.996 / 45.065 / 45.247 | 22.22 | 1152/1,152 | 0/1,152 |
| tidelock / 2 | 45.064 / 46.185 / 47.047 | 22.19 | 45.004 / 46.066 / 46.217 | 22.22 | 1152/1,152 | 0/1,152 |
| renaissance / 0 | 48.996 / 49.044 / 49.080 | 20.41 | 49.004 / 49.092 / 49.134 | 20.41 | 1152/1,152 | 0/1,152 |
| renaissance / 1 | 48.997 / 49.039 / 49.066 | 20.41 | 49.000 / 49.065 / 49.098 | 20.41 | 1152/1,152 | 0/1,152 |
| renaissance / 2 | 48.008 / 49.026 / 49.104 | 20.83 | 48.001 / 48.949 / 49.073 | 20.83 | 1152/1,152 | 0/1,152 |
| expedition / 0 | 52.994 / 53.031 / 53.106 | 18.87 | 51.996 / 52.053 / 52.092 | 19.23 | 1152/1,152 | 0/1,152 |
| expedition / 1 | 45.997 / 46.094 / 46.120 | 21.74 | 46.000 / 46.028 / 46.041 | 21.74 | 1152/1,152 | 0/1,152 |
| expedition / 2 | 47.000 / 48.024 / 48.220 | 21.28 | 46.978 / 48.005 / 48.056 | 21.29 | 1152/1,152 | 0/1,152 |

## CPU, SRAM and display budgets

Pooled phase medians were update 11.787 ms, raster 4.983 ms, and present 34.385 ms (present P95 35.189 ms). These instrumentation phases overlap in parts; do not add them to derive interval. Whole-frame interval P50/P95/P99 were 47.945/52.013/53.011 ms.
Across measured frames, minimum free heap was 128,156 B, minimum largest free block 86,004 B, and each new-family scene reserved 101,376 B for its Arena. The two 16-row RGB565 strip buffers occupy 20,480 B. Final reported loop/worker stack high-water marks were 4,060/3,484 B.
A full RGB565 frame is 153,600 bytes. At 40 MHz SPI the ideal payload-only lower bound is 30.720 ms (32.55 FPS). This campaign's pooled present-time P50 is shown above; full-frame cadence also includes simulation/raster and scheduling. The 12 FPS interval budget is 83.333 ms; the 28 FPS stretch budget is 35.714 ms.

## Interpretation and limits

- The accepted 12 FPS floor passed in every cohort. None of the 13,824 frames met the strict over-28-FPS target.
- Stream mostly reduces present/submit overhead, but cannot remove the fixed 153,600-byte RGB565 payload. The exact per-preset change is in the CSV and JSON.
- Repeatability and frame/state hash parity establish deterministic software rendering and transfer-mode equality. They do not establish actual LCD panel memory pixels or visual appeal.
- The optimization deliberately keeps all current visual math and color depth. No low-detail mode, resolution reduction, overclock or S3-only instruction was used.
- This image includes the first two PR #27 commits (`d8c5276` ancestry), before the later three owner-only grouped-column/measurement commits were integrated. Results are bound to the image/source digest above. The later commits require a new exact-fingerprint target image and their own matched checks.

## Reproduction and raw evidence

From the repository root, rebuild/package into a new output folder and run the same command with a new capture output directory:

```powershell
python -m platformio run -e cyd-serial-ota-experimental
python experiments/voxel-worlds-003/serial-ota-prototype/package_candidate.py --output out/renaissance-expedition-rebuild-001
python experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/capture_scene_matrix.py `
  --package out/renaissance-expedition-rebuild-001/ota-app-only `
  --scene voxelworld --scene tidelock --scene renaissance --scene expedition `
  --preset 0 --preset 1 --preset 2 --repeats 6 --leave-scene renaissance `
  --output experiments/voxel-worlds-001/evidence/native-rendering-renaissance-001/physical-reproduction-001
```

Raw evidence: `physical-campaign-001/results.json`, `uart.jsonl`, and `summary.json`; installation/self-test record: `../ota-install-001/receipt.json`; loader smoke: `../ota-loader-smoke-001/receipt.json`. The analyzer is `../analyze_campaign.py`; generated table is `campaign-summary.csv`.
