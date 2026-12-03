# Full-quality kernel work and review

## Disposition and evidence boundary

Draft/HOLD. The full-quality defaults remain the 320x240 RGB565 material scenes.
No physical board or COM port was accessed by this workstream. No 24 Hz result
is claimed. Physical qualification requires repeated full-frame completion
intervals with p95 at or below 41,667 microseconds at 240 MHz CPU and 40 MHz LCD
writes, followed by separate evidence for visible panel cadence.

The inspected source baseline was PR #14, open Draft, commit
32c947c5e2af850839770aad5ac444c78c8ebe0a. The requested physical report, raw
material-frames-o3-001 directory and OPTIMIZATION-ROADMAP-001.md were absent
from that pushed tree. The performance numbers in the owner prompt remain
owner-provided observations until the actual raw evidence is pushed.

The cloud executor became unavailable during final integration. Production
sources were recovered from the exact recorded changes and compared against
SHA-256 digests captured independently before the outage. All four matched
byte-for-byte:

| File | Recovered/tested SHA-256 |
| --- | --- |
| src/material_fluids.cpp | 28c09191a65f88862601c10b23f59abdb12677926ca683cafa62bf2d51fce3ae |
| src/material_nature.cpp | 396108e57f25051e551d1e296f9d0846af1009b63fdeb95ae21437af457ced11 |
| src/material_thermal.cpp | 6a16ad0c8fdbcbd209f1c8ef6a3cefdc411655cfae6e7ef599f39cf8442e3fa2 |
| src/material_exact_luts.h | faac1ac4ea4fcc7f1a3aaf3c79ed2caed7145277293687c9fe6ff2d7f0199343 |

The generator, independent oracle and host benchmark were restored from their
recorded successful file-creation calls. Their original file digests were not
printed before the outage. CI must rerun them and retain its own logs, raw
cohorts and artifacts. The native benchmark CSV files from the lost executor
are **NOT_RETAINED**; they have not been reconstructed or fabricated.

## Exact transformations

| Scene | Change | Additional immutable data |
| --- | --- | ---: |
| Ice | Palette lookup preserves intermediate RGB565 blend/add rounding for plane, fracture, centre and all 103 blend amounts. Row and cell geometry is hoisted across bounded spans, preserving arbitrary crops. | 824 RGB565 entries, 1,648 bytes |
| Lava | Four small tables replace palette, seam and crust arithmetic. A weighted interpolation expression preserves the original signed rounding, including negative half ties. Fire keeps its original interpolation path. | 1,536 bytes |
| Mercury | An immutable row-indexed list retains the exact 47 eligible sparkle positions and phase residues, replacing a hash at every pixel. Acid and Water pixel functions remain unchanged. | 670 bytes |
| Total | All data are const; no new retained heap workspace or PSRAM dependency. Confirm linker placement and RAM totals in the target build receipts. | 3,854 bytes |

No 128 KiB joint Lava palette was introduced. No IRAM placement, LTO, SIMD,
overclock, partial redraw, frame decimation, field simplification or second
core is required by these exact transformations.

The Ice table stores the result after each original quantisation step. It
does not combine blends algebraically across those steps. Glints still replace
the fractured/base colour, followed by the original centre highlight. Each
span ends at a 32-pixel cell boundary; row and cell state is automatic bounded
storage. The 81x61 scalar grids have all four neighbours for every admitted
x=0..319 and y=0..239 coordinate, including the last image pixel.

For Lava, let p=(b-a)*t. The original interpolation adds round-away-from-zero
of p/256 to a. The replacement evaluates:

    (a*256 + p + 128 - (p < 0 ? 1 : 0)) >> 8

The numerator is nonnegative because its weighted component is
a*(256-t)+b*t. The one-unit correction preserves the negative half-tie rule.
The result remains between a and b, so the original clamps are redundant.
The independent oracle exhausts every byte-valued a, b and t combination.

Mercury's original triangle phase masks to 16 bits. Saving
(seed >> 13) & 65535 therefore preserves the result for every uint32 tick,
including wraparound. The sparse list retains membership under the original
32-bit hash arithmetic, including negative y-21 coordinates. Crop rendering
seeks the first eligible x inside the admitted region and never advances past
the row's end offset.

## Retained comparison after executor recovery

A fresh B1-C1-C2-B2 benchmark of the exact recovered source is now retained in
[host-recovered/README.md](host-recovered/README.md), with all four raw CSVs,
phase percentiles, per-repetition medians, source/binary/compiler provenance
and an explicit negative tail result. It contains 4,608 sampled host frames
and 3,456 hash comparisons against B1, with zero mismatches. This newly acquired
evidence does not recover or recreate the earlier per-change CSVs.

## Native validation before the executor outage

The following completed locally before the outage:

- O2 and O3 ASan/UBSan independent LUT/interpolation oracle: 824 Ice colours,
  1,024 Lava table entries, 16,777,216 interpolation combinations, and every
  one of 76,800 Mercury positions. The sparse list has 47 entries.
- Existing Nature, Thermal and Fluid frozen-frame, crop, tile, invalid-input
  and tick-wrap checks after the corresponding changes.
- Each sequential optimization stage produced 1,152 selected reference hashes
  covering Ice, Mercury, Lava and LED; all matched the original renderer.
- The principal separately reproduced the complete original 576-frame gallery.

LeakSanitizer could not operate under the executor's ptrace environment.
Local sanitizer runs used ASAN_OPTIONS=detect_leaks=0, retaining AddressSanitizer
and UndefinedBehaviorSanitizer checks. This is not a completed leak test.
Fresh CI records supersede these interrupted local receipts; the principal's
full-gallery qualification compares complete RGB565 bytes at both O2 and O3.

## Host attribution observations requiring fresh retained raw data

The host was Linux x86 with g++ 14.2.0, O3. Each stage used 12 warmups before
72 sampled frames, repeated four times per scene: 288 samples per scene and
1,152 samples per stage. Preparation and rasterisation used process CPU
clocks; total host wall time used CLOCK_MONOTONIC. Hashing, CSV writes and
other reporting were outside the measured frame span.

The values below were printed from real raw CSVs before the outage. The CSVs
are no longer available. These observations explain selection of the candidate,
but are **not retained performance qualification** and cannot estimate ESP32,
DMA, completion cadence or panel FPS. Re-run the recipe below to obtain a
source-bound retained result.

| Sequential step | Changed scene | Host raster median before | Host raster median after |
| --- | --- | ---: | ---: |
| Exact Ice palette | Ice | 1.4751 ms | 1.0959 ms |
| Small Lava tables | Lava | 2.4302 ms | 1.6153 ms |
| Exact Lava interpolation | Lava | 1.6153 ms | 1.3029 ms |
| Sparse Mercury sparkle list | Mercury | 2.0089 ms | 1.4290 ms |
| Ice row/cell specialization | Ice | 1.0938 ms | 0.5763 ms |

The final staged cohort had Ice/Mercury/Lava raster medians of
0.5763/1.3793/1.2291 ms, versus 1.4751/1.9618/2.4608 ms initially.
The LED control moved from 1.0445 to 1.0231 ms. Unchanged-scene movement is
noise/confounding, not an attributed gain. Do not extrapolate these host
ratios to the classic ESP32. A final B1-C1-C2-B2 run completed but its CSV
contents were never read before the executor failed; no statistics from that
run are reported.

## Reproduce and retain host evidence

Run from experiments/physical-envelope-001 in a Linux checkout whose Git
objects include the pinned baseline. The paths below are temporary output
paths, not additional repository branches. The shell is Bash.

    PERF_ROOT=$(mktemp -d)
    git archive 32c947c5e2af850839770aad5ac444c78c8ebe0a experiments/physical-envelope-001/src | tar -x -C "$PERF_ROOT"
    PERF_BASE="$PERF_ROOT/experiments/physical-envelope-001"
    g++ -std=c++11 -O3 -Wall -Wextra -Werror "$PERF_BASE"/src/material_dispatch.cpp "$PERF_BASE"/src/material_{thermal,vapour,fluids,wires,signal,nature}.cpp tools/material_kernel_benchmark.cpp -o "$PERF_ROOT/baseline"
    g++ -std=c++11 -O3 -Wall -Wextra -Werror src/material_dispatch.cpp src/material_{thermal,vapour,fluids,wires,signal,nature}.cpp tools/material_kernel_benchmark.cpp -o "$PERF_ROOT/candidate"
    "$PERF_ROOT/baseline" baseline_B1 12 72 4 > "$PERF_ROOT/B1.csv"
    "$PERF_ROOT/candidate" candidate_C1 12 72 4 > "$PERF_ROOT/C1.csv"
    "$PERF_ROOT/candidate" candidate_C2 12 72 4 > "$PERF_ROOT/C2.csv"
    "$PERF_ROOT/baseline" baseline_B2 12 72 4 > "$PERF_ROOT/B2.csv"
    python3 tools/analyze_material_kernel_benchmarks.py "$PERF_ROOT/B1.csv" "$PERF_ROOT/C1.csv" "$PERF_ROOT/C2.csv" "$PERF_ROOT/B2.csv" --output "$PERF_ROOT/summary.json"
    sha256sum "$PERF_ROOT"/{baseline,candidate,B1.csv,C1.csv,C2.csv,B2.csv,summary.json}

Archive the four unmodified CSVs, summary, compiler version, compile commands,
binary digests, source revision, source-file digests and runtime identity.
The analyzer rejects duplicate samples, different workloads and reference
hash mismatches. It reports median, nearest-rank p95/p99, worst value and
per-repetition medians for process CPU preparation/raster/total and host wall
total. There is deliberately no measured display phase and the physical
24 Hz gate remains NOT_RUN.

Regenerate and check the immutable tables:

    python3 tools/generate_material_exact_luts.py --check

Build the independent exact checker as a standalone translation unit: it
includes material_thermal.cpp internally, so do not link that file twice.

    g++ -std=c++11 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer tools/material_exact_luts_check.cpp -o "$PERF_ROOT/exact-o2"
    g++ -std=c++11 -O3 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer tools/material_exact_luts_check.cpp -o "$PERF_ROOT/exact-o3"

Run both binaries with UBSAN_OPTIONS=halt_on_error=1. Disable leak detection
only in an environment where the documented ptrace limitation applies.

## Peer review of measurement workstream

The kernel reviewer inspected main.cpp, material_frame_selection.h,
capture.py, material_report.py and the selected-command tests before the
executor outage. No correctness blocker was found in the reviewed DMA,
timer, parser or quality-isolation changes:

- Full-frame total remains an independent preparation-start through final
  DMA drain and endWrite wall-clock interval.
- The retained submit_wait aggregate is split into push API calls, waits
  before submission, waits before reuse, and final drain. The source does not
  reinterpret any of these as SPI wire time.
- Alternating fixed 16-row buffers remain safe under the retained schedule:
  the previous transfer is drained before the next submission. The reuse
  guard has zero calls in that schedule; pre-submit waits are separate.
- Raw output and frame hashing occur after the timed samples. Completion
  intervals include the explicit yield. Three warmups precede each repetition.
- The empty selection still means all 24 scenes. Invalid, duplicate and
  overlong effect names fail before execution. Only supported 4/8/16 row
  transfers are admitted, without changing the allocation.
- Reduced BLOCK2 rendering is explicit in commands, context and snapshot
  tags. Canonical full-quality commands remain separate.

Two reporting refinements were requested: describe preparation/raster
esp_timer spans as elapsed wall time around CPU work rather than literal
process CPU time; and flag changed scene selection in baseline comparisons
because scene order and thermal history can differ between all-scene and
selected cohorts. The principal resolves these before delivery. This review
does not certify unobserved board timing, stack headroom or visible cadence.

## Priority for Luna's physical qualification

First establish matched full-quality cohorts between the separately packaged
instrumented control and candidate. Verify runtime image identity, fixed
clocks, internal heap and full-quality frame hashes before measuring. Sweep
4/8/16 rows for Ice, Mercury, Lava and LED using at least three independent
captures per row setting and effect selection. Retain the command's three
40-frame repetitions inside each capture and preserve every run boundary.
Evaluate median/p95/p99/worst completion intervals, independent total and
all split phases; investigate any changed control timing or resource result.

Only then evaluate the explicitly named BLOCK2 alternative, with its separate
preview/hash set and quality assessment. A BLOCK2 pass cannot qualify the
full-quality default. The exact path remains the recommendation until target
evidence shows the cost and benefit of each candidate.
