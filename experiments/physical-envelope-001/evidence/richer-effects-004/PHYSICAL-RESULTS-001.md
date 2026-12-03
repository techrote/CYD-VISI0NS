# Richer-effects physical results

Measurements are native 320×240 RGB565 **frame-service intervals**, or isolated CPU kernel times where labelled. They do not measure optical LCD cadence.

Verified 1 completed captures, 18 measurements, and 10,800 raw timing samples. Incomplete and invalid captures are excluded from performance tables.

## Capture status and evidence hashes

| Capture | Status | Measurements | Raw samples | Serial SHA-256 |
| --- | --- | ---: | ---: | --- |
| [physical-derivatives-600-001](physical-derivatives-600-001/receipt.json) | VERIFIED | 18 | 10800 | `d6638f8d95f8c981caf200bec90b737ee5b525df36d1d2dd20001c1036c34071` |

## Configuration 0dafdefefecc — service

Firmware SHA-256: `5925309058dff7abb1dda5fc644e9803363117658bcb81f647667b0acb3e5294`. Profile `O3`. Transport `{"pipe": 1, "rows": 16, "transfer": "stream"}`. Kernel `2`. Each run has 600 measured frames following eight warmups, first requested tick 17; declared target 32 fps.

Parameters: `{"amount": 128, "hue": 0, "phase": 0, "quality": 0, "scale_q8": 256, "speed": 2}`. Runtime renderer controls: `{"amount": "128", "hue": "0", "phase": "0", "polar_bytes": "76800", "polar_sram": "1", "quality": "0", "scale_q8": "256", "speed": "2", "touch": "three-zone"}`.

| Group | Scenes | Runs / samples | Per-run p99 range ms | Worst ms | >target samples | Target p95 / p99 passes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Claude HQ32 derivative | 2 | 6 / 3,600 | 42.752–86.889 | 87.350 | 3600 | 0/6 / 0/6 |

| ID | Scene | Group | Runs / samples | p50 ms | p95 ms | p99 ms | Worst ms | >target / >30 / >24 | Max consecutive >30 | Target p95 / p99 passes |
| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 112 | lensing-crown | Claude HQ32 derivative | 3 / 1,800 | 75.048–83.733 | 76.470–86.284 | 76.895–86.889 | 87.350 | 1800 / 1800 / 1800 | 600 | 0/3 / 0/3 |
| 113 | silkstorm-vortex | Claude HQ32 derivative | 3 / 1,800 | 42.744 | 42.751 | 42.752–42.754 | 42.758 | 1800 / 1800 / 1800 | 600 | 0/3 / 0/3 |

## Configuration 78d7e47803b0 — service

Firmware SHA-256: `5925309058dff7abb1dda5fc644e9803363117658bcb81f647667b0acb3e5294`. Profile `O3`. Transport `{"pipe": 1, "rows": 16, "transfer": "stream"}`. Kernel `2`. Each run has 600 measured frames following eight warmups, first requested tick 17; declared target 16 fps.

Parameters: `{"amount": 128, "hue": 0, "phase": 0, "quality": 0, "scale_q8": 256, "speed": 2}`. Runtime renderer controls: `{"amount": "128", "hue": "0", "phase": "0", "polar_bytes": "76800", "polar_sram": "1", "quality": "0", "scale_q8": "256", "speed": "2", "touch": "three-zone"}`.

| Group | Scenes | Runs / samples | Per-run p99 range ms | Worst ms | >target samples | Target p95 / p99 passes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Claude HQ16 derivative | 2 | 6 / 3,600 | 62.297–85.159 | 85.185 | 1800 | 3/6 / 3/6 |

| ID | Scene | Group | Runs / samples | p50 ms | p95 ms | p99 ms | Worst ms | >target / >30 / >24 | Max consecutive >30 | Target p95 / p99 passes |
| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 110 | ringed-world | Claude HQ16 derivative | 3 / 1,800 | 62.167–62.175 | 62.272–62.278 | 62.297–62.304 | 62.330 | 0 / 1800 / 1800 | 600 | 3/3 / 3/3 |
| 111 | supercell-strike | Claude HQ16 derivative | 3 / 1,800 | 84.267–84.272 | 85.044–85.046 | 85.154–85.159 | 85.185 | 1800 / 1800 / 1800 | 600 | 0/3 / 0/3 |

## Configuration fb2cdcf958b3 — service

Firmware SHA-256: `5925309058dff7abb1dda5fc644e9803363117658bcb81f647667b0acb3e5294`. Profile `O3`. Transport `{"pipe": 1, "rows": 16, "transfer": "stream"}`. Kernel `2`. Each run has 600 measured frames following eight warmups, first requested tick 17; declared target 30 fps.

Parameters: `{"amount": 128, "hue": 0, "phase": 0, "quality": 0, "scale_q8": 256, "speed": 2}`. Runtime renderer controls: `{"amount": "128", "hue": "0", "phase": "0", "polar_bytes": "76800", "polar_sram": "1", "quality": "0", "scale_q8": "256", "speed": "2", "touch": "three-zone"}`.

| Group | Scenes | Runs / samples | Per-run p99 range ms | Worst ms | >target samples | Target p95 / p99 passes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Claude HQ30 derivative | 2 | 6 / 3,600 | 46.222–75.326 | 75.330 | 3600 | 0/6 / 0/6 |

| ID | Scene | Group | Runs / samples | p50 ms | p95 ms | p99 ms | Worst ms | >target / >30 / >24 | Max consecutive >30 | Target p95 / p99 passes |
| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 108 | aurora-throne | Claude HQ30 derivative | 3 / 1,800 | 46.168 | 46.216 | 46.222–46.223 | 46.230 | 1800 / 1800 / 1800 | 600 | 0/3 / 0/3 |
| 109 | ecliptic-crown | Claude HQ30 derivative | 3 / 1,800 | 75.317 | 75.324–75.325 | 75.326 | 75.330 | 1800 / 1800 / 1800 | 600 | 0/3 / 0/3 |

## Interpretation and reproduction

Percentiles shown as ranges are the minimum and maximum per-run values; samples from different runs are not concatenated to manufacture a new percentile. Worst time is the maximum observed sample. Deadline counts are summed within the exact configuration, while consecutive misses are the longest observed within any one measured sequence. Different firmware, timing kinds, tuples, kernels, transport settings, run lengths, first ticks, and targets receive separate tables.

The reporter verifies retained firmware and serial SHA-256, matches timestamped event RX content to raw serial, reconstructs every timed transaction, recomputes nearest-rank statistics and deadline counters from raw samples, checks result/receipt/sample CSV agreement, and checks native GRAM/PNG hashes. Runtime image MD5 and mission MAC are checked against the receipt. A valid capture can contain a target miss; that remains valid negative evidence.

Hashes establish retained evidence consistency and reproducibility; software image hashes alone do not establish panel appearance or optical presentation rate. Readback images are LCD controller GRAM captures, not photographs. Owner visual acceptance is separate.

Regenerate offline:

```powershell
python experiments/physical-envelope-001/tools/richer_report.py
```

Machine-readable configurations, aggregates, hashes, and status are retained in `physical-results-summary.json`.
