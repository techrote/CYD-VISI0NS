# Completed fixed-work batching: independent physical review

**PASS: finished 48-cohort / 4,608-sample raw/native evidence is internally consistent.**
The strict analyzer was rerun into a fresh review folder, then every pooled
interval/FPS/step/memory result was independently recalculated from raw saved
samples. The six original capture/analysis files remain unchanged. The active
trace capture was not read.

At N=4, complete median intervals improve by **31.56% Lantern, 53.00% Amber and
38.65% interleaved Breakwater**, preserving supplied steps and final software
images/state. N=1 median changes are 0/−1/−1 µs: there is no meaningful general
single-step speedup. The mechanism removes unpresented intermediate projections.

| Scene | N | P50 off / on ms | P95 off / on ms | P99 off / on ms | Max off / on ms | P50 reduction |
|---|---:|---:|---:|---:|---:|---:|
| Lantern | 1 | 39.999 / 39.999 | 40.073 / 40.075 | 40.107 / 40.111 | 40.107 / 40.112 | 0.00% |
| Lantern | 2 | 45.956 / 40.002 | 46.209 / 40.100 | 47.135 / 40.143 | 47.135 / 40.144 | 12.96% |
| Lantern | 3 | 52.174 / 40.002 | 53.166 / 40.111 | 53.375 / 40.161 | 53.375 / 40.161 | 23.33% |
| Lantern | 4 | 58.449 / 40.001 | 59.292 / 40.163 | 59.465 / 40.202 | 59.465 / 40.202 | 31.56% |
| Amber | 1 | 55.005 / 55.004 | 56.000 / 56.017 | 56.108 / 56.082 | 56.108 / 56.082 | 0.00% |
| Amber | 2 | 75.823 / 54.992 | 76.178 / 55.138 | 77.049 / 55.172 | 77.049 / 55.172 | 27.47% |
| Amber | 3 | 96.252 / 54.993 | 97.793 / 55.241 | 98.756 / 56.046 | 98.757 / 56.046 | 42.87% |
| Amber | 4 | 116.989 / 54.985 | 118.717 / 55.238 | 119.945 / 55.916 | 119.946 / 55.918 | 53.00% |
| Breakwater interleaved | 1 | 42.964 / 42.963 | 44.772 / 44.961 | 45.078 / 45.080 | 45.078 / 45.080 | 0.00% |
| Breakwater interleaved | 2 | 51.764 / 42.918 | 54.791 / 44.082 | 55.168 / 44.770 | 55.170 / 44.780 | 17.09% |
| Breakwater interleaved | 3 | 60.647 / 42.839 | 64.447 / 44.187 | 65.627 / 45.119 | 65.627 / 45.124 | 29.36% |
| Breakwater interleaved | 4 | 69.739 / 42.786 | 75.415 / 44.270 | 76.787 / 45.174 | 76.788 / 45.174 | 38.65% |

Each mode/configuration has 192 samples from two 96-frame cohorts in raw ABBA
order. N=2/3/4 improve P95/P99/max in all three scenes. Preserve N=1 negatives:
Lantern P95/P99/max are 2/4/5 µs longer; Amber P95 is 17 µs longer; Breakwater
P95/P99/max are 189/2/2 µs longer. These small N=1 differences are not grounds
to infer an optimization gain or a stability failure.

All 48 cohort-final software hashes match fresh native oracles at 126, 252,
378 or 504 App steps. Every measured sample reports the requested N steps:
11,520 timed simulation contexts are retained across 4,608 presents. Native
final equality alone does not inspect panel memory or every intermediate frame;
the separately retained host/model sequence checks establish the exact batching
semantics. No LCD GRAM, optical cadence, tearing or motion acceptance is added.

The unbatched Amber N=3 and N=4 groups each retain all 192 misses of the
≤83,333 µs bound: 384 valid negative samples. All 2,304 batched samples meet
that bound; 1,920 of 2,304 unbatched samples do. Overall 4,224/4,608 meet it.
No sample meets the 28 FPS stretch (≤35,714 µs). Different fixed N values
advance simulation at different rates per displayed frame; these are controlled
work comparisons, not a substitute for ordinary-playback trace smoothness.

| Resource observation | Value / boundary |
|---|---|
| Timed minimum internal free heap | 127,496 B |
| Timed minimum largest free block | 86,004 B |
| Recorded lifetime heap minimum | 121,884 B; includes work outside timed windows |
| Minimum observed loop / worker stack high-water | 4,028 / 3,500 B remaining |

No raw mutation, telemetry loss, intervening command, source/slot mismatch or
native-final mismatch was accepted by the fresh strict audit. Stable sampled
heap/block values do not prove long endurance or admission of another cache.
Use the new 127,496-byte observation, rather than the older image's 127,552 B,
for current planning; repeat capability-compatible admission checks on target.

Exact target source: `6802b11316588576eb86d6a4c81a35572256b740`, tree `141fe681bd9f6e523c5728072998ceb5fb9de5349d63db30d355851fdf41145b`, clean. App SHA-256 `ee50fd49109900ae4a37311a1b57811aaf4f702e4519f55538edd73f2ed5845d`, 791,568 bytes. Manifest SHA-256 `5150bcafbe7b94a5d9937885d0e1dee26df86a036ceec97f0a962c5fe01a5549`. Package/install/native-manifest and normal selected/running VALID-slot gates passed. Binary identity is bound by the retained verified installation; UART has no live whole-app SHA query.

Reproduction/evidence: [strict analyzer replay](fixed-analysis-replay-001/analysis.json),
[its console](fixed-analyzer-console-001.log), [independent arithmetic](fixed-independent-review-001.json),
[original hashes/command](fixed-review-inputs-001.json) and
[recalculate_fixed.py](recalculate_fixed.py). All are offline; no port was opened.
Ordinary trace remains a separate required review before broad playback adoption.
