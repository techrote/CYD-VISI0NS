# Retained host B1-C1-C2-B2 kernel comparison

This is a fresh Linux x86 native benchmark acquired after executor recovery.
It contains **4,608 raw sampled frames**: four ordered cohorts, four scenes,
four repetitions per scene, 72 samples per repetition, with 12 warmups before
each repetition. These records replace the missing integrated-host comparison
for evidence purposes. The pre-outage CSVs remain lost and were not recreated.

The candidate's 16 compiled source/header/profiler inputs were checked
byte-for-byte by SHA-256 against recovered revision
`88478ac234ea2960c75e3eddf5e48aa1267daeb6`. Baseline sources are from
`32c947c5e2af850839770aad5ac444c78c8ebe0a`. The compiler is g++ 14.2.0 at O3;
complete arguments, source digests, binary digests and runtime identity are
in [provenance.json](provenance.json). The generated LUT header also passed
the restored Python generator's `--check`.

## Results and limits

**Median host raster CPU time fell for all three selected scenes in both
adjacent B-C comparisons. This does not establish an ESP32 speedup or the
physical 24 Hz completion gate.**

All values in the table are milliseconds of process CPU time spent in raster
calls. Each cell is a median over 288 samples, retaining its four repetition
boundaries in the JSON. The execution order was B1, C1, C2, B2.

| Scene | Baseline B1 | Candidate C1 | Candidate C2 | Baseline B2 | Adjacent-pair change |
| --- | ---: | ---: | ---: | ---: | ---: |
| Ice | 1.482880 | 0.586471 | 0.621853 | 1.462025 | -60.45%, -57.47% |
| Mercury | 1.913760 | 1.490587 | 1.482275 | 1.947891 | -22.11%, -23.90% |
| Lava | 2.431253 | 1.307656 | 1.312066 | 2.481091 | -46.21%, -47.12% |
| LED control | 1.039989 | 1.037976 | 1.064610 | 1.048596 | -0.19%, +1.53% |

The percentages pair C1 with B1 and C2 with B2. The control's sign changes,
and Ice's candidate medians differ by about 6% between runs, so a single warm
run or a single percentage would conceal host variability. No CPU affinity
or frequency-governor control was recorded. CPU time excludes descheduling
but remains sensitive to execution conditions; the cause of individual
outliers was not investigated.

Lava's worst sampled candidate raster CPU duration regressed in C2 to
15.538646 ms, versus 11.237264 ms in B2. This negative result is retained.
The candidate therefore does **not** improve every sampled tail statistic.
Full host wall-clock maxima for Lava were 16.661824 ms in C2 and 16.687001 ms
in B2; neither is a display completion measurement.

The analyzer made 3,456 keyed hash comparisons against B1, with zero
mismatches. These are FNV RGB565 frame hashes; they complement the separate
576-frame direct-byte qualification and do not replace it. The retained
integrated comparison does not separately attribute each of the five kernel
transformations; the earlier per-change measurements are documented as lost
raw evidence in [KERNEL-NOTES.md](../KERNEL-NOTES.md).

## Timing definitions

- `prepare_cpu_ns`: process CPU time in material preparation, with a fresh
  deterministic tick for each sample.
- `raster_cpu_ns`: process CPU time in the complete 320x240 frame's sixteen-row
  raster calls. There is no DMA submission or panel interaction.
- `total_cpu_ns`: process CPU span across preparation and raster, including
  the intervening clock read; the recorded phases sum to this value.
- `total_wall_ns`: independent monotonic wall time across the same host work,
  including scheduling effects and clock-read overhead.
- Hashing and CSV output happen after the measured frame span.

[summary.json](summary.json) contains median, nearest-rank p95, p99, worst
and minimum for every phase and every scene/cohort, plus per-repetition
medians. Median uses the mean of the two middle observations. No pooling
across the four acquisitions hides run boundaries.
[paired-comparison.json](paired-comparison.json) records the adjacent-pair
deltas and selected negative/control results. The display phase is
NOT_MEASURED and the physical p95 completion-interval gate is NOT_RUN.

## Reproduction

The four unmodified inputs are [B1.csv](B1.csv), [C1.csv](C1.csv),
[C2.csv](C2.csv) and [B2.csv](B2.csv). From the experiment directory:

```bash
python3 tools/analyze_material_kernel_benchmarks.py \
  evidence/material-performance-001/host-recovered/B1.csv \
  evidence/material-performance-001/host-recovered/C1.csv \
  evidence/material-performance-001/host-recovered/C2.csv \
  evidence/material-performance-001/host-recovered/B2.csv \
  --output /tmp/cyd24-host-summary.json
```

The output must match the retained summary byte-for-byte. Compile and capture
commands are in the source-bound provenance and the parent kernel notes.
Physical conclusions require Luna's matched control/candidate captures at
fixed clocks, with repeated 4/8/16-row cohorts, exact image verification,
and separate evidence for visible cadence.
