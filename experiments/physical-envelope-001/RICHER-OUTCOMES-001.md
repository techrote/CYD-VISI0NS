# Richer effects: measured outcomes and renderer choices

## Implemented lineup and physical coverage

The isolated comparison app contains 36 new native effects and the 72 preserved
Claude HQ effects. All 108 have source references and an initial hardware timing
screen. Candidate 002 additionally completed 600 contiguous frames for each new
scene (21,600 samples) and 36 LCD GRAM captures at tick 17. Every capture matches
its native host reference byte-for-byte and is tied to a complete raw SNAP
transaction and receipt entry. These are controller readbacks, not photographs.

Candidate 002, O3, stream16/PIPE1, classic ESP32 at 240 MHz and LCD at 40 MHz:

| Group | Target | Screen p95 and p99 passes |
| --- | ---: | ---: |
| New demonstrations | 30 fps | 35/36 |
| Claude HQ30 | 30 fps | 24/24 |
| Claude HQ16 | 16 fps | 22/24 |
| Claude HQ32 | 32 fps | 20/24 |

In the longer new-scene cohort, the same 35 scenes had zero 30 fps deadline
misses. Pearl Shell was the exception at 34.709 ms p95 / 34.716 ms p99. Free
internal heap stayed at 150,932 bytes in all 36 runs. The raw samples, exact
configurations, extrema and missed-deadline runs are in
[the candidate 002 report](evidence/richer-effects-002/PHYSICAL-RESULTS-001.md).

## What produced the gains

**Separate field preparation from pixel emission.** Small row/column caches,
palette indices, Boolean modifiers and integer phase arithmetic produce native
detail without a full-frame intermediate or per-pixel general shader loops.

**Specialize the common computational shapes.** In candidate 001, new exact
two-term PFX kernels reached about 30.77 ms p95 against about 42.97 ms for the
previous two-layer/detail-1 path and 41.35 ms for one-layer/detail-2. Frame
hashes agree between generic, incumbent-specialized and new paths. These are
display service comparisons; isolated CPU timing is a separate command and
remains part of the final candidate qualification plan.

**Move a measured hot table to internal SRAM.** Matched candidate-002 FLASH and
SRAM runs use the same image, workload and frame hashes:

| Scene | FLASH p95 | SRAM p95 |
| --- | ---: | ---: |
| Aperture Spiral | 48.052 ms | 30.770 ms |
| Chromatic Petals | 47.271 ms | 30.765 ms |
| Cobalt Eddies | 49.158 ms | 31.744 ms |
| Pearl Shell | 53.141 ms | 34.654 ms |
| Claude Sunflower Spiral | 43.524 ms | 30.772 ms |

The allocation costs 76,800 bytes plus allocator bookkeeping, persists in both
runtime modes, and fails safely to flash lookup. A fixed-BSS attempt exceeded
the static DRAM linker region by 1,640 bytes; the internal heap allocation fits.
FLASH mode is a timing control and does not release the reserved SRAM.

**Retain regressions.** Claude Mandala remains slow. Within candidate 002,
three repeated FLASH runs measured 92.957–93.016 ms p95 versus
71.618–72.468 ms in SRAM. SRAM helps, but the cross-image regression against
candidate 001 remains unexplained. The inspected pixel loops do not show extra
inner-loop spills. See [the bounded follow-up plan](research/RICHER-FOLLOWUP-001.md).

## Resource and bandwidth budgets

| Resource | Budget / observation |
| --- | ---: |
| Native RGB565 frame payload | 153,600 bytes |
| Ideal payload time at 40 MHz SPI | 30.720 ms |
| Wire payload required at 30 fps | 4,608,000 bytes/s |
| Maximum ideal SPI payload capacity | 5,000,000 bytes/s |
| Two 320×16 RGB565 DMA strips | 20,480 bytes, allocated at startup |
| Polar SRAM table | 76,800 bytes, allocated once |
| Timing buffers | 7,200 bytes, included in static RAM |
| Candidate 002 measured free heap | 150,932 bytes |
| Candidate 002 measured largest free block | 110,580 bytes |
| Candidate 003 compiled static RAM | 52,496 bytes |
| Candidate 003 compiled flash usage | 586,761 / 3,145,728 bytes |

The observed fast frame service near 30.77 ms is already close to the payload
floor. More visual work should fit inside the strip overlap budget; reducing
CPU work cannot raise full-frame SPI throughput past that floor. Per-strip
preparation and compute-only timing matter when judging added complexity.

## Reviewed changes and remaining hardware qualification

Candidate 003 is packaged, O2/O3 built and source/image verified, with two
reviewed changes. Aperture Spiral retains eleven phase bits so its half-rate
wave completes a full cycle; host adjacent-frame mean RGB difference at the
old reset drops from 72.30 to 0.65. This fixes a global wrap discontinuity;
sparse cyclic-palette crossings still occur. Pearl Shell uses 3,072 bytes of
exact per-frame angular tables. Its independent frozen-renderer oracle passes.

Candidate 003 was superseded by candidate 004, which includes both reviewed
source changes and the six derivative scenes plus touch navigation. Its own
reviewed O3 SHA-256 remains
`48ea0189438d637d74298e94431373a84eea3a9257ee1f95f198d171c4178979`.
Candidate 004 is installed; six derivatives completed three 600-frame cohorts
and native LCD readbacks. This does not qualify the changed Pearl Shell and
Aperture Spiral paths. Their wrap-window checks through tick 1024, the wider
lineup, isolated PFX kernels, touch confirmation and endurance remain open.

Use [the main guide](RICHER-EFFECTS-001.md) for commands and
[candidate 003](evidence/richer-effects-003/README.md) for exact provenance.
See [current state](../../docs/CURRENT-STATE.md) for the installed image and
[the merge ledger](../../docs/MERGEDOWN-001.md) for integration disposition.
Research integration preserves these hardware gaps and measured misses.
