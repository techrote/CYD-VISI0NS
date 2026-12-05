# Exact batching physical comparison

The installed source 244 image passes **32 ABBA cohorts / 3,072 measured frames** across eight baseline-selected representatives. Equal N4 complete-interval P50 falls **47.87–65.30%**. All modes retain the same 504-step native final image/state endpoint. This is a same-image fixed-work comparison; the new all 72 ordinary playback is deferred.

| Pack / representative | Batch off P50 ms | Batch on P50 ms | Reduction |
| --- | ---: | ---: | ---: |
| PR28 `atlas-biomes` P0 | 109.187 | 53.000 | 51.46% |
| PR30 `strata-skyworks` P0 | 101.144 | 50.123 | 50.44% |
| PR31 `volume-relics` P1 | 231.887 | 83.044 | 64.19% |
| PR32 `kinetic-life` P2 | 148.431 | 64.398 | 56.61% |
| PR33 `aether-ecology` P0 | 97.876 | 51.020 | 47.87% |
| PR34 `hydro-rivers` P1 | 200.314 | 81.012 | 59.56% |
| PR35 `nimbus-climes` P0 | 182.830 | 71.624 | 60.83% |
| PR36 `radiance-nebula` P2 | 265.129 | 92.001 | 65.30% |

Across these32 cohorts, sampled free heap/largest-block minima are 126,176/86,004 B. Batch-on cohort average FPS spans 10.862–19.903. P95 improves in 8/8 representatives and worst interval in 8/8. Per-cohort phase distributions and sample thresholds remain in groups.csv; nested phase medians must not be added as independent critical-path components.

The initial smoke adds two cohorts /192 samples and two native final pairs. The closed total is34 cohorts /3,264 measured samples /34 final pairs. Each cohort has30 warmup presents and96 measured presents, four supplied contexts per present. Off/on/on/off gives two observations per mode for each representative. The selected representatives are the slowest fixed-N1 P50 entry per PR; this is not the distribution of all 72 presets.

The optimization retains every supplied context and dynamic update, skipping only intermediate image projection. No quality, native resolution, camera, clock or display transport changed. Software endpoint/native equivalence does not prove optical cadence or every intermediate panel frame.

[Strict fixed analysis](fixed-analysis-001/analysis.json), [all comparisons](fixed-analysis-001/comparisons.csv), [phase/resource groups](fixed-analysis-001/groups.csv), [smoke analysis](smoke-analysis-001/analysis.json), [fixed raw capture](fixed-run-001/results.json), [fixed source freeze](fixed-tools-001/receipt.json), [native endpoints](fixed-oracles-001/manifest.json).
