# Native renderer comparison

Build source: `1bb46b1ed432`. The raw and cohort-summary CSVs are accompanied by `analysis.json`, regenerated and checked by `../analyze_native_benchmark.py`.

The benchmark covers Voxel Worlds, Tidelock, Renaissance and Expedition; all three presets and two independent repeats; 96 timed frames per cohort after 30 warm-up frames. It records scene update and RGB565 raster time separately. The first two families also compare archived reference implementations. Each cohort checks exact RGB565 output and equivalent state among current serial/interleaved/grouped renderers; the independent references are pixel oracles only. The analyzer validates 9,216 raw samples, 96 summaries, each percentile and all matched software frame/state hashes.

| Mode | Cohorts | Median of cohort update p50 | Median of cohort raster p50 |
|---|---:|---:|---:|
| Reference serial | 12 | 243.8 µs | 94.45 µs |
| Reference parallel | 12 | 188.25 µs | 89.10 µs |
| Candidate serial | 24 | 206.55 µs | 92.90 µs |
| Candidate interleaved | 24 | 181.40 µs | 88.20 µs |
| Candidate grouped-four-column | 24 | 176.40 µs | 88.40 µs |

Across 24 paired cohorts, current interleaving reduced the median per-cohort update p50 by 14.62% and raster p50 by 4.52% versus candidate serial. The experimental four-column grouping changed update p50 by a median 2.00% versus interleaving, while raster p50 changed by -0.11%; results vary by route. The grouped mapping remains a host-only investigation and is not selected for the ESP32 target.

These are host timing numbers and must not be compared as ESP32 timing. No LCD transfer, SPI/DMA cost, target clock, SRAM contention or panel behavior was measured. Physical results are in [physical campaign 001](../physical-campaign-001/PHYSICAL-QUALIFICATION.md) and refer to their exact installed app, which predates this integration commit.
