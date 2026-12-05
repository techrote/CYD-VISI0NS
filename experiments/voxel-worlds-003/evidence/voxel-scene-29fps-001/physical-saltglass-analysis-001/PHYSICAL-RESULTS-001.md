# Saltglass Dunes — physical performance campaign 001

## Scope and disposition

Mission CYD MAC `b8:bb:11:82:b2:24`, classic ESP32-D0WD-V3 rev 3.1, 240 MHz CPU, 40 MHz ILI9341 SPI, native 320×240 RGB565, no PSRAM. The installed O2 app SHA-256 is `ffb3af56f7e594b4643d53b69488b45b03b1e3b43104cd4d36dca3abca7e9110`; full source-tree SHA-256 is `463d618337ee76dae45b0cf6e92d451705076c8563bbebf2bc2d3e7d6e73eb1d`.

The completed matrix contains **180 cohorts / 17,280 samples** across 30 configurations, with six 96-frame cohorts per configuration. Each configuration is one of three presets × five parameter points × two LCD transports. The strict >28 FPS gate is **≤35,714 µs for every sample**; the separate 20 FPS floor is ≤50,000 µs.

**Result: 17,280/17,280 samples miss >28 FPS.** Overall median/p95/maximum is 37,014/38,081/38,192 µs. No sample exceeds the 20 FPS floor: 0 samples over 50,000 µs. The target remains unqualified for >28 FPS.

## Transport comparison

| Transport | Samples | Median (µs) | p95 (µs) | Maximum (µs) | >28 misses |
|---|---:|---:|---:|---:|---:|
| window | 8,640 | 38,022 | 38,088 | 38,192 | 8,640 |
| stream | 8,640 | 37,000 | 37,028 | 37,108 | 8,640 |

## Preset, parameter and transport results

Each row pools 576 measured frames from six repeated cohorts.

| Preset | X | Y | Transport | Median (µs) | p95 (µs) | Max (µs) | >28 misses | Min heap (B) |
|---:|---:|---:|---|---:|---:|---:|---:|---:|
| 0 | 0.00 | 0.00 | stream | 37,000 | 37,028 | 37,057 | 576 | 126,036 |
| 0 | 0.00 | 0.00 | window | 38,028 | 38,080 | 38,133 | 576 | 126,036 |
| 0 | 0.00 | 1.00 | stream | 37,000 | 37,020 | 37,052 | 576 | 126,036 |
| 0 | 0.00 | 1.00 | window | 38,029 | 38,089 | 38,133 | 576 | 126,036 |
| 0 | 0.50 | 0.50 | stream | 37,000 | 37,025 | 37,062 | 576 | 126,036 |
| 0 | 0.50 | 0.50 | window | 38,028 | 38,096 | 38,138 | 576 | 126,036 |
| 0 | 1.00 | 0.00 | stream | 37,000 | 37,050 | 37,074 | 576 | 126,036 |
| 0 | 1.00 | 0.00 | window | 37,018 | 38,079 | 38,140 | 576 | 126,036 |
| 0 | 1.00 | 1.00 | stream | 37,000 | 37,020 | 37,098 | 576 | 126,036 |
| 0 | 1.00 | 1.00 | window | 38,026 | 38,098 | 38,177 | 576 | 126,036 |
| 1 | 0.00 | 0.00 | stream | 37,000 | 37,026 | 37,079 | 576 | 126,036 |
| 1 | 0.00 | 0.00 | window | 38,012 | 38,079 | 38,099 | 576 | 126,036 |
| 1 | 0.00 | 1.00 | stream | 37,000 | 37,018 | 37,068 | 576 | 126,036 |
| 1 | 0.00 | 1.00 | window | 38,036 | 38,087 | 38,114 | 576 | 126,036 |
| 1 | 0.50 | 0.50 | stream | 37,000 | 37,017 | 37,065 | 576 | 126,036 |
| 1 | 0.50 | 0.50 | window | 38,020 | 38,091 | 38,181 | 576 | 126,036 |
| 1 | 1.00 | 0.00 | stream | 37,000 | 37,030 | 37,073 | 576 | 126,036 |
| 1 | 1.00 | 0.00 | window | 37,037 | 38,079 | 38,147 | 576 | 126,036 |
| 1 | 1.00 | 1.00 | stream | 37,000 | 37,028 | 37,057 | 576 | 126,036 |
| 1 | 1.00 | 1.00 | window | 38,032 | 38,088 | 38,113 | 576 | 126,036 |
| 2 | 0.00 | 0.00 | stream | 37,000 | 37,027 | 37,080 | 576 | 126,036 |
| 2 | 0.00 | 0.00 | window | 38,012 | 38,079 | 38,095 | 576 | 126,036 |
| 2 | 0.00 | 1.00 | stream | 37,000 | 37,021 | 37,050 | 576 | 126,036 |
| 2 | 0.00 | 1.00 | window | 38,042 | 38,095 | 38,161 | 576 | 126,036 |
| 2 | 0.50 | 0.50 | stream | 37,000 | 37,032 | 37,098 | 576 | 126,036 |
| 2 | 0.50 | 0.50 | window | 38,024 | 38,092 | 38,192 | 576 | 126,036 |
| 2 | 1.00 | 0.00 | stream | 37,000 | 37,055 | 37,108 | 576 | 126,036 |
| 2 | 1.00 | 0.00 | window | 37,860 | 38,089 | 38,156 | 576 | 126,036 |
| 2 | 1.00 | 1.00 | stream | 36,997 | 37,029 | 37,059 | 576 | 126,036 |
| 2 | 1.00 | 1.00 | window | 38,032 | 38,087 | 38,156 | 576 | 126,036 |

## Camera-height parameter

Saltglass maps parameter Y to eye-height units 27–39; Y=1 was the highest camera setting included in this matrix. The table pools all three presets, both transports and X values at each Y:

| Parameter Y | Eye height | Samples | Median (µs) | p95 (µs) | Max (µs) | >28 misses |
|---:|---:|---:|---:|---:|---:|---:|
| 0.00 | 27 | 6,912 | 37,008 | 38,075 | 38,156 | 6,912 |
| 0.50 | 33 | 3,456 | 37,014 | 38,085 | 38,192 | 3,456 |
| 1.00 | 39 | 6,912 | 37,066 | 38,084 | 38,177 | 6,912 |

## Interpretation

The matrix is a miss against >28 FPS for every tested preset/parameter/transport group. Window transport spends about one millisecond more per frame than stream in these captures, but stream alone remains over the 35,714 µs limit. All runs generate and transfer the full 76,800 RGB565 pixels in 15 submissions; there are no skipped tiles. These are UART timing and software-render hash records, not LCD GRAM pixel readback. No visual acceptance is claimed from the timing matrix.

All samples remain under the separate 50,000 µs (20 FPS) floor. Current heap samples and largest blocks are reported in `analysis.json`; do not confuse sampled heap minima with the allocator's lifetime low-water field in status records.

## Capture recovery and integrity

Three request IDs in physical-saltglass-resume-tail-001 were initially rejected because the capture tool compared a lifetime telemetry-drop total of 4 to zero. Their pre-run status baseline and bench_end total are both 4; raw RX has 96 ordered samples per ID, zero malformed lines and external_commands=0. They are recovered with per-cohort delta 0. The earlier request 1557 in physical-saltglass-full-001 remains an invalid interrupted attempt and is not counted.

The first 180-cohort run completed 164 valid cohorts, then the host parser stopped on malformed UART JSON during request 1557. Its final status/restore response was also corrupted because the cleanup reused the active benchmark request ID. That interrupted cohort and the failed restore remain preserved in the original directory and are not counted. The revised capture tool discards malformed records, waits for `bench_end`, checks per-cohort telemetry-drop deltas, and only then retries.

## Raw evidence and reproduction

- `experiments\voxel-worlds-003\evidence\voxel-scene-29fps-001\physical-saltglass-full-001` (results, UART log and summary; failed attempts retained)
- `experiments\voxel-worlds-003\evidence\voxel-scene-29fps-001\physical-saltglass-resume-tail-001` (results, UART log and summary; failed attempts retained)
- `experiments\voxel-worlds-003\evidence\voxel-scene-29fps-001\physical-saltglass-resume-tail-002` (results, UART log and summary; failed attempts retained)
- `experiments\voxel-worlds-003\evidence\voxel-scene-29fps-001\physical-saltglass-resume-center-001` (results, UART log and summary; failed attempts retained)

Re-run the deterministic analyzer from the repository root:

```powershell
python experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/analyze_saltglass_matrix.py
```

The analysis checks exact app/source identity across runs, complete ordered samples, one-step simulation, full-frame pixel counts, external-command isolation, telemetry-drop deltas and six cohorts per each of 30 configurations.
