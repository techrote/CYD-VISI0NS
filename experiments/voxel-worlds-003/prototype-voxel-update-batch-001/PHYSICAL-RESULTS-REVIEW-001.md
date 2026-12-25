# Independent completed DMA preparation results review

**PASS.** The independent [analyzer rerun](evidence/dma-analysis-independent-001.log)
accepts the completed same-image ABBA capture: **24 cohorts, 2,304 timed
samples and 24 exact final native frame/state matches**. The separate
[arithmetic reviewer](tools/review_dma_results.py) recalculates all 12 groups'
nearest-rank interval quantiles, phase medians and memory minima, six pooled
comparisons and all repeat directions. Its
[receipt](evidence/physical-results-review-001.json) hashes the raw/results,
analysis/CSVs, native manifest, package manifest, install receipt and rig code.

| Scene | Transport | Off → on interval P50 (µs) | Time reduction | Repeat 0 / 1 on-minus-off P50 (µs) |
|---|---|---:|---:|---:|
| Lantern | Window | 42,757 → 39,988 | 6.48% | −2,769 / −2,769 |
| Lantern | Stream | 42,070 → 39,012 | 7.27% | −3,055 / −3,064 |
| Amber | Window | 57,031 → 54,978 | 3.60% | −2,053 / −2,059 |
| Amber | Stream | 56,977 → 54,861 | 3.71% | −2,116 / −2,116 |
| Interleaved Breakwater | Window | 45,106 → 42,979 | 4.72% | −2,127 / −2,127 |
| Interleaved Breakwater | Stream | 45,046 → 42,923 | 4.71% | −2,124 / −2,119 |

Every pair improves both repetitions. Enabled preparation costs 2,617–2,715µs
median while submit falls by 2,580–2,680µs and wait falls by 2,366–2,543µs.
Simulation changes only +3…+28µs and raster −41…+33µs. This is consistent with
moving byte preparation before the prior DMA wait and hiding it behind
transfer work. Those overlapping phase changes must **not** be added together.
Stream transfer-ownership medians with preparation are 30,814–30,830µs,
compared with the calculated 30,720µs RGB565 payload time at configured 40MHz;
this is a UART ownership observation, not a physical SPI-clock measurement.

All groups retain at least **127,552 bytes free internal heap** and an
**86,004-byte largest block**; off/on memory minima are identical within each
scene/transport pair. Configured loop-stack high-water observations are 4,028
bytes; worker observations are 3,516 then 3,500 bytes. Final status reports
4,028/3,500 bytes. These are cumulative minimum unused-stack observations,
not isolated per-mode stack allocations. Service-gap maxima fall from
2,233–2,293µs off to 2,078–2,113µs on across the six comparisons.

The package is clean commit `49c83777af2ee73328212418652139e9bf46d509`, image
SHA256 `a367498ae8ff9e16342eb119681a10369a0ab78a28bfe078b70d154e6fb08bde`.
Final source/slot status matches the package and selected/running VALID slot
`0x190000`. Image binding uses the retained installation receipt, since the
live protocol has no binary-SHA query. Both modes meet the 12FPS sample bound;
none of the 2,304 samples reaches 28FPS. This review establishes the recorded
fixed-step timing gain and final software-output parity. It does not qualify
all intermediate panel pixels, optical cadence, touch behavior, long endurance
or the separate uninstalled update-batching candidate.
