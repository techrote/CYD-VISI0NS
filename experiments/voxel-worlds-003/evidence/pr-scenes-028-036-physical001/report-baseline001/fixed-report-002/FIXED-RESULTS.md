# Fixed-work baseline (interim section)

This section uses only the closed fixed-72 campaign: 72 presets, one fixed simulation step per present, cap disabled, batch updates off, 30 warmup frames and 96 measured samples per preset. Every case ends at App step 126 and has a complete native endpoint pair. It is a separate result from ordinary accumulator playback.

Firmware: `7d9446cfb691287efe4ccadb7727d6bf0a9dd15c` / image `0e0c5e7d3d7263d8d329994496f3971fbfe13d6c3ccb7a8b5b1c5d111390fde4`. The measured interval distribution and memory minima are summarized by PR below. The fixed references are software images, not LCD GRAM or optical observations.

![Pooled fixed-work cadence by PR](fixed-pr-cadence.png)

| PR / pack | Samples | Pooled FPS | P95 / P99 | Worst interval / min FPS | Min free heap | Min largest block | Max used / reserved arena |
|---|---:|---:|---:|---:|---:|---:|---:|
| PR28 Atlas | 864 | 20.83 | 53.00 / 53.02 ms | 53.08 ms / 18.84 | 123.7 KiB | 84.0 KiB | 99.0/99.0 KiB |
| PR30 Strata | 864 | 20.81 | 52.00 / 52.03 ms | 52.08 ms / 19.20 | 123.7 KiB | 84.0 KiB | 99.0/99.0 KiB |
| PR31 Volume | 864 | 14.42 | 83.98 / 84.04 ms | 84.09 ms / 11.89 | 123.6 KiB | 84.0 KiB | 99.0/99.0 KiB |
| PR32 Kinetic | 864 | 16.37 | 68.03 / 69.00 ms | 69.22 ms / 14.45 | 123.6 KiB | 84.0 KiB | 99.0/99.0 KiB |
| PR33 Aether | 864 | 20.71 | 51.00 / 51.09 ms | 51.13 ms / 19.56 | 123.2 KiB | 84.0 KiB | 96.2/99.0 KiB |
| PR34 Hydrosphere | 864 | 15.28 | 74.02 / 74.06 ms | 74.18 ms / 13.48 | 123.5 KiB | 84.0 KiB | 91.0/99.0 KiB |
| PR35 Nimbus | 864 | 14.94 | 69.01 / 69.04 ms | 69.08 ms / 14.48 | 123.2 KiB | 84.0 KiB | 98.5/99.0 KiB |
| PR36 Radiance | 864 | 11.26 | 92.89 / 93.08 ms | 93.12 ms / 10.74 | 123.6 KiB | 84.0 KiB | 97.0/99.0 KiB |

Phase percentiles (ms): simulation is separate from presentation; `present_us` includes raster/SPI overlap. These are nested/overlapping durations and must not be summed into an estimated frame duration.

| PR / pack | Sim P50/P95 | Raster P50/P95 | Prepare P50/P95 | Wait P50/P95 | Present P50/P95 |
|---|---:|---:|---:|---:|---:|
| PR28 Atlas | 13.537/19.517 | 7.985/8.594 | 2.779/2.889 | 20.169/21.040 | 32.281/32.522 |
| PR30 Strata | 13.425/18.167 | 8.539/10.524 | 2.731/2.764 | 19.561/20.969 | 32.215/32.419 |
| PR31 Volume | 33.778/50.489 | 7.029/8.706 | 2.734/2.784 | 21.150/22.717 | 31.978/32.158 |
| PR32 Kinetic | 25.525/34.268 | 8.031/9.939 | 2.732/2.783 | 20.199/21.049 | 32.527/32.821 |
| PR33 Aether | 14.101/16.979 | 8.640/10.232 | 2.762/2.812 | 19.710/21.364 | 32.362/32.507 |
| PR34 Hydrosphere | 28.388/40.411 | 6.413/11.907 | 2.704/2.750 | 21.827/22.964 | 32.268/32.380 |
| PR35 Nimbus | 32.580/35.088 | 10.397/13.011 | 2.733/2.813 | 18.763/20.007 | 33.024/33.495 |
| PR36 Radiance | 54.530/58.629 | 7.959/9.816 | 2.775/2.819 | 20.286/22.303 | 32.476/32.650 |

## Source-attribution and review notes

The exact earlier `capture.py` and `pr_rig.py` were recovered, independently replayed, and match the smoke run hashes. The fixed run's recorded start at 11:35:12.650Z precedes their 11:35:34.411Z/11:35:34.413Z republish, and these modules load before `started_utc` is recorded. This makes attribution to the recovered pre-edit modules a strong process-start timestamp inference, not a prelaunch snapshot. The runner's `finally` hashes identify completion-time file bytes and do not alone prove loaded bytes. Raw UART, results, and those recorded final-time hashes remain untouched; see the [source-binding addendum](../../../../research/pr-scenes-028-036/rig-peer-review-001/REVIEW.md) and [independent replay](../../../../research/pr-scenes-028-036/rig-peer-review-001/fixed-replay-001.json).

The peer replay independently passed all 72 cases. It also found that the shared analyzer accepts certain float/bool values that compare equal to integer timing/counter values; an independent supplemental guard rejects all ten synthetic mutations across all 72 fixed cohorts. MCU-emitted counters are integers, and this validator-hardening finding does not change saved timings. See the [peer review](../../../../research/pr-scenes-028-036/rig-peer-review-001/REVIEW.md).

See the [exact runtime-tool recovery archive](../../../../research/pr-scenes-028-036/agent-c/smoke-runtime-recovery-001/README.md), [native qualification and roster correction](../../native-qualification-001.json), and [physical packet notes](../../README.md). Native sheet links: [PR28](../atlas-fixed-n126/pr-28-atlas.png), [PR30](../atlas-fixed-n126/pr-30-strata.png), [PR31](../atlas-fixed-n126/pr-31-volume.png), [PR32](../atlas-fixed-n126/pr-32-kinetic.png), [PR33](../atlas-fixed-n126/pr-33-aether.png), [PR34](../atlas-fixed-n126/pr-34-hydrosphere.png), [PR35](../atlas-fixed-n126/pr-35-nimbus.png), [PR36](../atlas-fixed-n126/pr-36-radiance.png), [full 72-cell sheet](../atlas-fixed-n126/all-72-native.png).

The separate ordinary trace remains required before combined recommendations. This fixed-only section must not be read as the final cross-mode report.
