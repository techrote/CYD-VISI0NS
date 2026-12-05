# Native-rendering renaissance: physical qualification 002

## Result

All 4,608 timed frames passed the strict 12 FPS floor (interval ≤ 83,333 µs). 0/4,608 frames met the 28 FPS stretch interval (≤ 35,714 µs). All 48 cohorts completed; no malformed UART records, invalid attempts, or telemetry-drop increases were recorded.

This qualifies firmware render/submit/transfer service intervals for this exact installed image and workload. It does not measure ILI9341 GRAM contents, panel scanout, optical tearing, color correctness, or contact-to-photon latency.

## Exact firmware and hardware

- Mission CYD: ESP32-2432S028R-ILI9341, ESP32-D0WD-V3, MAC b8:bb:11:82:b2:24, COM28.
- App image: 692,944 bytes; SHA-256 93bab76b81eeb796d82806794565c748a73e19eaf5fc71631db6f95d2b594342. Retained app-only package: installed-image-001/ota-app-only/.
- Source commit 35301f769b7a2e2fcb0d79c7258ab7f19a53b6b6; clean source-tree SHA-256 722deee8f04005fa401104affbb47f7fd0145c20b145828c637ef683821e7bae.
- Running/selected slot 0x190000; image state 2 (VALID), state_result=0, qualification_reject=false.
- First-frame OTA self-test: PASS. Install receipt: ota-install-final-002/receipt.json.
- Classic ESP32 D0WD-V3 at 240 MHz; LCD SPI 40 MHz; 320×240 RGB565; 4 MiB flash; no PSRAM.

## Method

Four scene IDs × three presets × two transports × two repeats = 48 cohorts. Each cohort warmed 30 frames and recorded 96 timed full-frame presentations. HUD off, no FPS cap, 16-row strips, dual-core rendering and compute enabled, parameters (0.5, 0.5), automatic horizon and 40 MHz LCD. Every measured frame generated and submitted all 76,800 pixels. The last scene was Renaissance preset 0 with HUD off.

| Scene / preset | Window: median FPS; P95 / max interval | Stream: median FPS; P95 / max interval | 12 FPS floor passes | 28 FPS stretch passes |
|---|---:|---:|---:|---:|
| voxelworld / 0 | 21.28; 47.023 / 47.062 ms | 21.28; 47.027 / 47.088 ms | 384/384 | 0/384 |
| voxelworld / 1 | 20.00; 50.020 / 50.064 ms | 20.00; 50.025 / 50.089 ms | 384/384 | 0/384 |
| voxelworld / 2 | 22.22; 45.092 / 45.140 ms | 22.22; 45.078 / 45.124 ms | 384/384 | 0/384 |
| tidelock / 0 | 21.71; 47.057 / 47.220 ms | 21.74; 47.017 / 47.096 ms | 384/384 | 0/384 |
| tidelock / 1 | 22.17; 46.035 / 46.062 ms | 22.22; 46.005 / 46.137 ms | 384/384 | 0/384 |
| tidelock / 2 | 21.75; 47.060 / 47.177 ms | 21.80; 47.021 / 47.128 ms | 384/384 | 0/384 |
| renaissance / 0 | 18.52; 55.005 / 55.169 ms | 18.52; 54.030 / 54.114 ms | 384/384 | 0/384 |
| renaissance / 1 | 20.83; 48.034 / 48.150 ms | 20.83; 48.083 / 48.220 ms | 384/384 | 0/384 |
| renaissance / 2 | 20.00; 51.004 / 51.128 ms | 20.00; 50.043 / 50.094 ms | 384/384 | 0/384 |
| expedition / 0 | 19.23; 52.035 / 52.089 ms | 19.23; 52.036 / 52.186 ms | 384/384 | 0/384 |
| expedition / 1 | 19.23; 52.066 / 52.180 ms | 19.23; 52.039 / 52.132 ms | 384/384 | 0/384 |
| expedition / 2 | 18.87; 54.005 / 54.132 ms | 18.87; 54.000 / 54.128 ms | 384/384 | 0/384 |

## CPU, memory and display budget

Pooled interval P50/P95/P99: 48.220/53.998/54.037 ms; median interval rate: 20.74 FPS. Slowest measured interval: 55.169 ms (18.13 FPS equivalent).
Pooled phase medians: simulation/update 12.405 ms, raster 6.003 ms, compose 0.068 ms, submit 2.788 ms, wait 24.445 ms, present 34.556 ms (present P95 35.457 ms). Instrumentation phases overlap; do not add them to calculate frame interval.
Minimum free heap: 128,152 B; minimum largest free block: 86,004 B. Scene arena: 101,376 B; two 16-row RGB565 strip buffers: 20,480 B total. Final loop/worker stack high-water marks: 4,060/3,276 B.
One RGB565 frame is 153,600 bytes. At 40 MHz SPI the ideal payload-only lower bound is 30.720 ms (32.55 FPS); full cadence also includes computation and scheduling. Median LCD present time is not panel scanout time.

## Interpretation

- Every sample met the accepted 12 FPS floor. The pooled median was 20.74 FPS; the slowest interval corresponds to 18.13 FPS, so consistent 24 FPS was not achieved.
- All 24 matched window/stream pairs used identical seeds and produced identical software frame and state hashes.
- Window and stream both send the same full RGB565 frame. Rates are specific to this device, image, scenes, presets and instrumentation.
- This run validates firmware execution and submitted transfer timing only; physical image readback and optical validation were not captured.

## Reproduction and evidence

From the repository root, run: python experiments/voxel-worlds-001/evidence/native-rendering-renaissance-001/analyze_final_campaign.py

Raw inputs: final-physical-campaign-002/results.json and uart.jsonl. This analyzer recreates analysis.json, campaign-summary.csv and this report. The capture embeds initial/final identity and OTA status; the immutable application image and manifest are under installed-image-001/ota-app-only/.
