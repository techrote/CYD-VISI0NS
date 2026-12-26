# Independent physical campaign review

The second reviewer independently decoded all eight retained capture UART streams, checked each raw-file SHA-256 against its `results.json`, and recomputed every cohort's p50, nearest-rank p95/p99, and maximum from 96 individual intervals. It found all 2,304 sample records across the 24 cohorts and matched the stored interval summaries. The review was read-only and did not access a serial port.

In the table, p50 lists each install's cohort median as B1/B2 → C1/C2. p95 and p99 are means of the two per-install quantiles. The maximum is the worst interval across the two installs of that arm. Values are milliseconds; delta is mean C p50 minus mean B p50, so a negative delta is faster.

| Workload | Scene | p50 B1/B2 → C1/C2; delta | p95 B → C | p99 B → C | Max B → C |
|---|---|---:|---:|---:|---:|
| Fixed4 | Spectral Dunes | 51.000 / 51.002 → 50.004 / 50.004; **−0.997** | 51.044 → 50.967 | 51.106 → 51.050 | 51.108 → 51.050 |
| Fixed4 | Crystal Floodlands | 50.000 / 50.004 → 50.000 / 50.000; **−0.002** | 51.019 → 50.049 | 51.074 → 50.313 | 51.075 → 50.313 |
| Fixed4 | Lumenopolis | 40.193 / 40.193 → 40.767 / 40.767; **+0.575** | 41.929 → 42.001 | 42.188 → 42.182 | 42.190 → 42.182 |
| Trace | Spectral Dunes | 50.999 / 50.999 → 50.001 / 50.002; **−0.998** | 51.028 → 50.033 | 51.038 → 50.203 | 51.038 → 50.215 |
| Trace | Crystal Floodlands | 50.006 / 50.005 → 49.999 / 49.999; **−0.007** | 51.034 → 50.094 | 51.077 → 51.071 | 51.077 → 51.072 |
| Trace | Lumenopolis | 40.907 / 40.906 → 40.942 / 40.940; **+0.035** | 42.067 → 42.073 | 42.135 → 42.152 | 42.135 → 42.152 |

Component p50 values are means of the two per-install medians:

| Workload | Scene | Simulation B → C | Raster B → C |
|---|---|---:|---:|
| Fixed4 | Spectral Dunes | 16.287 → 16.013 (**−0.275**, −1.7%) | 13.105 → 13.116 (+0.011) |
| Fixed4 | Crystal Floodlands | 15.869 → 15.719 (**−0.150**, −0.9%) | 12.125 → 12.161 (+0.036) |
| Fixed4 | Lumenopolis | 7.147 → 7.375 (**+0.228**, +3.2%) | 5.640 → 5.627 (−0.013) |
| Trace | Spectral Dunes | 16.283 → 15.977 (**−0.306**, −1.9%) | 13.105 → 13.121 (+0.017) |
| Trace | Crystal Floodlands | 16.018 → 15.869 (**−0.150**, −0.9%) | 12.198 → 12.206 (+0.008) |
| Trace | Lumenopolis | 7.633 → 7.872 (**+0.238**, +3.1%) | 5.666 → 5.640 (−0.027) |

Recorded resources remained stable: per-sample free heap was 127,284–127,288 B, the largest free block was 86,004 B, lifetime minimum free heap was 121,544 B, and the arena used 101,376 B. Reported worker stack HWM was 3,452 B in every cohort; loop stack HWM was 4,028 B on B and 4,028–4,060 B on C. Static RAM is unchanged and the phase application is 160 B larger.

All intervals were below 100 ms; the overall maximum was 51.108 ms. All 24 cohort medians were below 83.333 ms. The targeted Dunes result is a repeatable roughly 1 ms complete-frame p50 reduction and lower simulation time. Crystal's simulation improves about 0.15 ms, but its complete-frame p50 is essentially flat; fixed4 and trace tails improve to different degrees. Lumenopolis' simulation rises about 0.23 ms in both workloads and its fixed4 p50 rises 0.575 ms. This is consistent with code-layout sensitivity, but the comparison does not establish the cause.

**Recommendation:** retain phase C as a qualified alternative, but do not make it the unconditional default before a full nine-scene ordinary-playback comparison checks whether code-layout effects appear elsewhere. Compact B already meets the accepted 10/12 FPS limits, and only three scenes were measured here. The source and frame output are exact; the question is whether the small Dunes gain justifies its layout side effect across the full catalog.
