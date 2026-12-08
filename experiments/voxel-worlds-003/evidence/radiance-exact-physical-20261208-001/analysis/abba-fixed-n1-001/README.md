# Offline fixed-N1 ABBA analysis

This folder contains a reusable verifier and aggregator for already closed
Radiance captures. It never opens COM or changes a capture result, raw UART log,
package, native oracle, or source input. The current manifest includes the
closed A1 baseline, B1/B2 combined, and A2 baseline sets. Add a run only after
the owner closes it as `CAPTURED_AND_AUDITED` with `PASS_UNCHANGED` host freeze.

Run from this folder:

```powershell
python -B .\aggregate.py --manifest .\runs.json --output .\aggregate-current.json
```

`runs.json` is ordered by physical phase: A1 baseline, B1 combined, B2 combined,
A2 baseline. Add subsequent closed run directories under their phase, preserving
that order. The aggregator rejects an out-of-order phase or a mismatched
profile/image identity. It marks ABBA complete only when every phase has both
the three-repeat Stellar run and the nine-case matrix. It replays each saved initial/global status quartet,
configured case, 96-sample fixed-N1 cohort, native frame/state endpoint, raw UART
transaction/status sequence, and persistent no-TX window. It also compares the
recorded prelaunch hashes and mtimes against the exact set saved in each run.

Each cohort report includes the lower-median p50, nearest-rank p95/p99, maximum,
miss counts against both the 12-FPS target period (83,333 microseconds) and the
10-FPS hard lower-bound period (100,000 microseconds), separate phase p50/p95/max,
and observed heap-free/largest-block minima. Misses and maxima describe the
captured sample windows only; they are not an all-times guarantee. Timing phases
may overlap and are reported independently. Derived interval FPS is firmware
interval math; there is no LCD measurement or optical cadence claim.

The aggregate JSON's `phase_timing_comparisons` groups by family/preset and
combines run modes. The final report and chart calculate matrix-only comparisons
from `mode=matrix`; the CSV retains each mode and cohort separately.

Endpoint comparison uses the firmware's full-window RGB565 FNV64 hash and state
hash, both checked against the native oracle. The oracle also retains SHA256 for
the complete RGB565LE image. When baseline and combined windows share a case,
their frame and state hashes must match. Later captures can be added to the
manifest and replayed with the same command.

Render the paired report, cohort CSV, and matrix p50 chart from a passing
aggregate with:

```powershell
python -B .\render_report.py
```

Create a timestamped final snapshot, including hashes for closed run inputs,
capture-time freeze maps, source/build packages, native oracle artifacts, and
analysis outputs, with:

```powershell
python -B .\snapshot_aggregate.py --label abba-a1-b1-b2-a2-final-10-12fps
```
