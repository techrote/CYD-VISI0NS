# OCEAN-PROJECTION-HOST-RECHECK-001

## Result

This is a **host-only** recheck of Squallglass ray projection. It uses the native `display_scene_benchmark` with its in-memory sink. It does not measure the ESP32 LX6, LCD/SPI transfer, DMA, or panel presentation, and it makes no claim about CYD FPS.

Across the six randomized blocks, the exact split-Q15 implementation stayed byte-identical to the 64-bit reference for every measured frame. Its host raster timings did not show a stable gain: the representative median changes ranged from a small regression to a larger regression depending on preset and row strategy. The Q12 approximation also did not show a consistent host gain. These results support keeping split32 as an exact portable candidate and Q12 as optional; physical A/B remains decisive.

## Setup and method

- Windows 11 x64, Python 3.13.16; CMake Release benchmark executables already built in the repository's `out/ocean-*` directories.
- Current worktree `HEAD=1671aa12eabf3c48362a38bd02579a01575ad5e7`, dirty. The ocean source hashes matched before and after all runs.
- Six blocks, each with the three binaries in seeded randomized order (`20261204`). Each run: 12 warmup and 40 measured frames for each of Squallglass presets 0, 1 and 2.
- Each measured frame interleaves all seven native pipeline paths: scanline; 4/8/16-row serial strips; and 4/8/16-row strips using two host threads. `raster_us` and `present_us` are host memory-sink measurements.
- 18 runs total, 840 CSV records per run, 15,120 raw measurement rows. Exact raw stdout is retained per run.
- Variants: `reference64` uses `VISIONS_OCEAN_Q12_RAY=0` and `VISIONS_OCEAN_SPLIT_Q15_RAY=0`; `split32_exact` uses Q12=0, split=1; `q12_approx` uses Q12=1.
- Exact-reference and split32 frame hashes match across all blocks. Q12 is approximate; its prior quality comparison is in [OCEAN-RAY-Q12-001](../ocean-ray-q12-001.md).

## Representative host raster medians

Values are medians over all 240 samples per preset and path (six blocks × 40 frames). Delta is relative to the 64-bit reference; negative is faster. These small microsecond values are sensitive to host scheduling and cache state.

| Preset | Path | Reference64 | Split32 exact | Split32 Δ | Q12 approximate | Q12 Δ |
|---:|---|---:|---:|---:|---:|---:|
| 0 | 1-row serial | 162.0 µs | 166.0 µs | +2.5% | 168.0 µs | +3.7% |
| 0 | 8-row serial | 155.5 µs | 154.0 µs | −1.0% | 158.0 µs | +1.6% |
| 0 | 8-row / 2 host threads | 172.5 µs | 179.5 µs | +4.1% | 187.0 µs | +8.4% |
| 1 | 1-row serial | 153.0 µs | 158.0 µs | +3.3% | 154.0 µs | +0.7% |
| 1 | 8-row serial | 142.0 µs | 143.0 µs | +0.7% | 142.0 µs | 0.0% |
| 1 | 8-row / 2 host threads | 161.0 µs | 165.5 µs | +2.8% | 170.0 µs | +5.6% |
| 2 | 1-row serial | 155.0 µs | 167.0 µs | +7.7% | 170.0 µs | +9.7% |
| 2 | 8-row serial | 149.0 µs | 154.0 µs | +3.4% | 153.0 µs | +2.7% |
| 2 | 8-row / 2 host threads | 154.0 µs | 173.5 µs | +12.7% | 176.5 µs | +14.6% |

All pipeline paths and block ranges are preserved in [summary.json](summary.json). The within-block percentage ranges vary widely for several threaded paths; these are not stable enough to promote as optimization results.

## Interpretation

The exact 32-bit decomposition preserved pixels but did not reduce this host renderer's measured work. For this workload, its split/reconstruction arithmetic can cost at least as much as the reference multiply/divide after compiler optimization. Q12's small projection change likewise does not show a repeatable host raster improvement here. The prior target disassembly showed only a small instruction-mix difference, not a smaller routine or a cycle-count result.

Do not select either candidate on the basis of this campaign. The 40 MHz CYD A/B requested in the durable handover is still necessary, using matching firmware source, scene/preset/seed, output mode, strip size and core mode. Compare simulation, raster and end-to-end present timings separately, and retain quality checks for Q12.

## Reproduction and evidence

The runner is [run_campaign.py](run_campaign.py). It uses the three existing Release executables and records their SHA-256 hashes, flags, source hashes, run order, exact commands, run durations and per-CSV SHA-256 values in [metadata.json](metadata.json). To rerun without overwriting this evidence, copy the runner into a fresh sibling evidence directory and run it there:

```powershell
Copy-Item experiments/voxel-worlds-003/research/ocean-projection-host-recheck-001/run_campaign.py experiments/voxel-worlds-003/research/ocean-projection-host-recheck-002/run_campaign.py
python experiments/voxel-worlds-003/research/ocean-projection-host-recheck-002/run_campaign.py
```

The raw CSVs, [summary](summary.json), metadata, and this report are retained in this directory. The source snapshot and target-build evidence remain in [OCEAN-RAY-SPLIT32-001](../ocean-ray-split32-001.md) and [OCEAN-RAY-Q12-001](../ocean-ray-q12-001.md). No serial port was opened and no hardware was touched for this study.
