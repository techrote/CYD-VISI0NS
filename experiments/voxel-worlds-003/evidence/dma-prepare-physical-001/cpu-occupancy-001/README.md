# Tick-sampled non-idle observations

Derived from the completed DMA ABBA capture after a fresh raw/native audit.
Each row pools two cohorts by summing tick deltas, rather than averaging percentages.

| Scene | Transport | Prepare | Core 0 non-idle | Core 1 non-idle |
|---|---|---:|---:|---:|
| stormglass-v2l | stream | 0 | 28.48% | 95.05% |
| stormglass-v2l | stream | 1 | 26.25% | 95.98% |
| stormglass-v2l | window | 0 | 26.83% | 95.87% |
| stormglass-v2l | window | 1 | 30.49% | 95.02% |
| stormglass-v2m | stream | 0 | 10.08% | 97.08% |
| stormglass-v2m | stream | 1 | 11.65% | 96.71% |
| stormglass-v2m | window | 0 | 10.04% | 97.14% |
| stormglass-v2m | window | 1 | 11.06% | 96.88% |
| stormglass-v2n-interleaved | stream | 0 | 29.94% | 96.21% |
| stormglass-v2n-interleaved | stream | 1 | 32.82% | 95.92% |
| stormglass-v2n-interleaved | window | 0 | 30.70% | 96.05% |
| stormglass-v2n-interleaved | window | 1 | 31.86% | 96.42% |

The sampler compares the current task with each core's idle task in the
FreeRTOS tick hook. Busy polling, driver waits and unrelated non-idle tasks
can count as non-idle; tick aliasing and interrupt/task timing limit inference.
These fractions are not useful instruction occupancy, CPU cycles, power or a
measurement of how much additional work can safely overlap DMA. Core 0 hosts
the persistent worker; the application/display loop runs on core 1.

Reproduce from the repository root with `python experiments/voxel-worlds-003/evidence/dma-prepare-physical-001/cpu-occupancy-001/analyze.py`.
No port is opened. [Machine-readable groups](groups.csv) and [binding receipt](receipt.json)
retain tick counts, exact image and raw/sampler/tool hashes.
