# Stormglass v2 physical qualification

## Result

**PASS_12FPS** — 1,728 timed frames across 18 cohorts; all samples must be at or below 83,333 µs to meet the 12 FPS floor.

The capture runner retains a legacy `pass28` field. It is not the acceptance criterion for this campaign; this report computes the requested 12 FPS floor directly from every raw `interval_us` sample.

## Image and hardware

- Mission CYD: COM28, MAC `b8:bb:11:82:b2:24`, classic ESP32-D0WD-V3, two cores, no PSRAM.
- Native output: 320×240 RGB565; CPU 240 MHz; LCD SPI 40 MHz.
- App-only image: `669,504` bytes, SHA-256 `0d65a6a28662344d7052d944742bc15d22e73be358cf75c6ae69a24bf91ea132`.
- Source commit `1671aa12eabf3c48362a38bd02579a01575ad5e7` plus dirty changes; source-tree SHA-256 `0ce3c10c0b5e04fa670dfd4504b71fa00b45d4f6a7b8e73fd951768e31bd7a51`.
- Running/selected OTA slot: `0x190000`, VALID; build O2, 240 MHz CPU, 40 MHz LCD.

## Matched workload

Both derivatives were run on the same image: three presets × three repeated 96-frame cohorts per scene. Camera/density stress parameters were `1.0, 1.0`, horizon row 32, HUD off, native full-frame output, one fixed simulation step per present, 16-row window pipeline, parallel raster and compute worker, uncapped. All 76,800 native pixels were generated and transmitted per sample; no telemetry drops were recorded. The display was left animating Stormglass v2a.

## Results

| Scene | Cohorts | Frames | Median | p95 | Max | Worst cadence | Median sim / raster / present | Min free heap / largest block | 12 FPS |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| `stormglass-v2a` | 9 | 864 | 46,082 µs | 48,173 µs | 49,034 µs | 20.39 FPS | 9,604 / 5,855 / 35,123 µs | 126,956 / 86,004 B | PASS |
| `stormglass-v2b` | 9 | 864 | 48,988 µs | 50,038 µs | 50,220 µs | 19.91 FPS | 12,897 / 4,022 / 34,504 µs | 126,964 / 86,004 B | PASS |
| **Pooled** | 18 | 1728 | 47,976 µs | 50,000 µs | 50,220 µs | 19.91 FPS | 12,196 / 4,766 / 34,808 µs | 126,956 / 86,004 B | PASS |

| Scene / preset | Median | p95 | Max | Worst cadence | 12 FPS |
|---|---:|---:|---:|---:|---|
| `stormglass-v2a/p0` | 46,080 µs | 48,193 µs | 49,034 µs | 20.39 FPS | PASS |
| `stormglass-v2a/p1` | 46,068 µs | 47,991 µs | 48,338 µs | 20.69 FPS | PASS |
| `stormglass-v2a/p2` | 46,094 µs | 48,230 µs | 49,023 µs | 20.40 FPS | PASS |
| `stormglass-v2b/p0` | 48,044 µs | 49,070 µs | 49,142 µs | 20.35 FPS | PASS |
| `stormglass-v2b/p1` | 49,002 µs | 50,053 µs | 50,220 µs | 19.91 FPS | PASS |
| `stormglass-v2b/p2` | 49,040 µs | 50,066 µs | 50,200 µs | 19.92 FPS | PASS |

## Interpretation and limits

V2a is the faster derivative in this matched workload; v2b trades about 3 ms of median frame time for its broader crossed-swell composition. Both clear the relaxed 12 FPS floor by a wide margin, with all observed frames at or above roughly 19.9 FPS. Repeated preset runs were stable, and runtime heap stayed above the reported minima. This supports additional visual detail experiments while retaining a measured timing margin.

The current capture is UART timing with software frame/state hashes; this setup does not expose LCD GRAM readback, so it does not independently verify panel pixels or tearing. It is a repeated stress matrix, not a long-duration thermal or power-cycle endurance run. Startup `ota_self_test` telemetry was not captured during the uploader session; the board subsequently reported ready and its selected running image VALID, but that separate startup event remains an evidence gap.

## Reproduction and evidence

Run from the repository root:

```powershell
python experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/stormglass-v2-install-001/physical-qualification-001/analyze_stormglass_v2.py
```

Raw evidence: `results.json`, `summary.json`, and line-delimited `uart.jsonl` in this directory. The original capture tool records its legacy 28 FPS fields as well; `analysis.json` is the independently recomputed 12 FPS result.
