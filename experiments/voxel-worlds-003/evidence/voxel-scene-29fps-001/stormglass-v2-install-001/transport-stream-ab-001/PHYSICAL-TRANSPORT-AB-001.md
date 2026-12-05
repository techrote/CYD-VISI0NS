# Stormglass v2 display transport A/B

**PASS_MATCHED_12FPS** — same O2 image, all presets, 18 cohorts per transport (nine per scene), 1,728 native full-frame samples per path.

## Method

Matched COM28 runs at 240 MHz CPU / 40 MHz LCD, maximum scene parameters `(1,1)`, horizon row 32, HUD off, 16-row strips, parallel raster and compute, uncapped, with three 96-frame cohorts per preset. Only the transport changed: continuous `window` versus `stream`. All samples generated/transmitted 76,800 pixels, used one fixed simulation step, and had zero telemetry drops. Every preset's seed and final software frame/state hashes matched between transports.

Average FPS is the arithmetic mean of each sample's `1,000,000 / interval_us`; peak FPS is the fastest single recorded sample. `analysis.json` also reports the reciprocal of the average interval, which is slightly different from the mean per-frame FPS. The active pass criterion is every interval `<=83,333 µs`.

## All-preset results

| Scene | Transport | Median | p95 | Max | Peak FPS | Mean FPS | Median sim / raster / present | 12 FPS |
|---|---|---:|---:|---:|---:|---:|---:|---|
| `stormglass-v2a` | window | 46,082 µs | 48,173 µs | 49,034 µs | 22.556 | 21.562 | 9,604 / 5,855 / 35,123 µs | PASS |
| `stormglass-v2a` | stream | 45,179 µs | 47,232 µs | 48,250 µs | 22.729 | 21.890 | 9,587 / 5,424 / 34,458 µs | PASS |
| `stormglass-v2b` | window | 48,988 µs | 50,038 µs | 50,220 µs | 21.179 | 20.443 | 12,897 / 4,022 / 34,504 µs | PASS |
| `stormglass-v2b` | stream | 48,036 µs | 49,075 µs | 49,306 µs | 20.922 | 20.682 | 12,903 / 3,722 / 33,925 µs | PASS |

| Scene / preset | Window median / max | Stream median / max | Mean FPS window → stream |
|---|---:|---:|---:|
| `stormglass-v2a/p0` | 46,080 / 49,034 µs | 45,142 / 48,249 µs | 21.558 → 21.904 FPS |
| `stormglass-v2a/p1` | 46,068 / 48,338 µs | 45,114 / 48,250 µs | 21.603 → 21.932 FPS |
| `stormglass-v2a/p2` | 46,094 / 49,023 µs | 45,904 / 48,217 µs | 21.525 → 21.832 FPS |
| `stormglass-v2b/p0` | 48,044 / 49,142 µs | 48,003 / 49,103 µs | 20.663 → 20.826 FPS |
| `stormglass-v2b/p1` | 49,002 / 50,220 µs | 48,045 / 49,306 µs | 20.392 → 20.665 FPS |
| `stormglass-v2b/p2` | 49,040 / 50,200 µs | 48,960 / 49,210 µs | 20.276 → 20.555 FPS |

## Findings

Stream is a small but consistent median/average gain in the pooled v2 scene runs: v2a mean FPS changed by +0.328; v2b changed by +0.239. Pooled scene medians improved by about 0.9 ms. The fastest individual sample is not universally higher: v2b's peak rate is lower on stream even though its p95/max tail improves. Median presentation times were 34–35 ms for both paths. So stream is a modest path optimization, not a frame-rate multiplier.

Every mode passed the 12 FPS floor in all 1,728 samples. Stream preserves identical seed, final software frame hash and final state hash for every preset; all pixels were still sent. The current audition therefore uses stream with no observed content difference at the hash checkpoints; retain window as an available alternative because the speed difference is small and scene-sensitive.

The maximum observed stream interval was 49.306 ms (20.28 FPS); the maximum window interval was 50.220 ms (19.91 FPS). LCD GRAM readback, optical tearing and long-duration endurance are not tested by this transport A/B.

## Reproduction and raw evidence

Run from the repository root:

```powershell
python experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/stormglass-v2-install-001/transport-stream-ab-001/analyze_transport_ab.py
```

Window: `../physical-qualification-001/results.json`, `summary.json` and `uart.jsonl`. Stream: `results.json`, `summary.json` and `uart.jsonl` in this directory. `analysis.json` contains all computed averages, peaks, percentiles, hashes and checks.
