# Oil numerical compute renaissance

This candidate adds three different ways to spend the classic CYD's computation: **EXACT** preserves the physical predecessor's RGB565 image, **FAST** trades field resolution for speed and memory, and **RICH** spends part of the recovered raster budget on denser thin-film contours and relief. The original three scalar auditions remain available as **REFERENCE**. No S3 instruction, network service, PSRAM, or full RGB framebuffer is required.

Disposition remains **Draft/HOLD**. Changed-source CYD cadence, LCD output and visual acceptance require a new physical run. Historical predecessor measurements cannot qualify this source.

## Models and intended use

| Model | Grid per scalar field | Both grids | Appearance contract |
|---|---:|---:|---|
| REFERENCE | 81 × 61, spacing 4 px | 19,764 bytes | Original scalar noise, interpolation and colour equations |
| EXACT | 81 × 61, spacing 4 px | 19,764 bytes | Same intended RGB565 output; cached invariants and incremental reconstruction |
| FAST | 41 × 31, spacing 8 px | 5,084 bytes | Explicit spatial approximation, with the original colour response |
| RICH | 81 × 61, spacing 4 px | 19,764 bytes | New film-thickness, contour, lighting and colour treatment |

All four models support marbled-film, broad-slick and fine-eddies. FAST releases **14,680 grid bytes** after a successful transition, a **74.3% reduction** in resident grid payload. This changes allocation, not merely the active portion of a permanently reserved maximum array.

FAST is not a transparent replacement for EXACT. Broad-slick is the strongest first audition: larger features survive the coarser lattice better. Fine-eddies visibly loses small contours and merges structures in the native comparison. Keep that approximation for explicit audition and creative use; do not silently substitute it for the fine reference.

RICH retains the 4 px fields and uses their correlated values for a second contour family, more saturated phase response, and bounded derivative lighting. It adds no third noise grid. This is procedural appearance, not a fluid or thin-film physical simulation. Higher colour variety or motion amplitude does not by itself establish better art or temporal coherence.

## Transfer from numerical/DSP practice

All selected oil changes are **PORTABLE**:

- **Hoist invariant work.** The two domain-warp noises in each field share their vertical coordinate across a row. Four caller-owned row caches retain its decomposition/fade and reuse lattice corners along the row. The three higher-frequency FBM noises retain scalar evaluation.
- **Preserve fixed-point semantics.** Q12 coordinates, integer hash, cubic fade, signed interpolation truncation and octave expression order remain unchanged in EXACT.
- **Advance reconstruction.** Bilinear numerators are constructed once per grid-cell segment and advanced by an integer delta. No intermediate rounding is introduced. Compile-time 4 px and 8 px raster loops avoid per-pixel runtime division.
- **Tabulate repeated quantisation.** Two 256-entry byte LUTs map bounded colour channels to the same rounded RGB565 values, costing 512 shared bytes.
- **Separate production from presentation.** Preparation partitions by rows; completed raster reads partition into strips without mutating fields.

A general-purpose ten-stream cell cache is not assumed to win just because it computes fewer hashes. Branch and miss costs are evaluated in the numerical lane. No S3 SIMD, ESP-DSP assembly, native-host vectorisation or audio timing is represented as a classic-ESP32 speedup.

There is no temporal frame reuse: each requested new tick prepares fields with the original time mapping. Oil still changes across the full image, so these models do not reduce LCD wire bytes.

## Ownership, memory and failure behaviour

The owner calls **beginOilFlow** only after previous workers/readers drain. Workers prepare disjoint half-open row ranges. The owner joins them and calls **finishOilFlow**. Raster workers then read completed fields into disjoint buffers. A new owner transition waits for those readers.

Row-completion flags reject partial preparation. Rendering unfinished state is a no-op. Invalid rectangles and requests leave output untouched.

A size change allocates its replacement transactionally. Failure preserves the old complete model; callers must check **oilFlowMatches** for the requested identity and inspect **oilFlowLastError**. Readiness alone is insufficient because the retained old model remains usable. A successful 4 px ↔ 8 px transition temporarily needs both payloads: **24,848 bytes**, plus allocator overhead. Ordinary frames and same-sized model changes allocate nothing.

Four row caches occupy **80 stack bytes per preparation worker**. Grid payload, LUTs, pointer metadata, stacks and display buffers are separate costs. The tracked **oilFlowStateBytes** total varies with pointer/size_t width; do not equate native 64-bit totals with ESP32 totals or allocator overhead.

## Independent correctness and native study

[The frozen predecessor oracle](tools/reference/oil_flow_predecessor.cpp) comes from PR #12 source **20dc3aafe921455482ca889df9d8e634eac41312**, blob **432b52cfeeafc9818f10312b3370a3040edcf2af**. Only its include path and namespace change. It is built into native tools, never firmware.

[The checker](tools/vcr_oil_check.cpp) compares complete Reference and Exact RGB565 frames against that implementation at thirteen ticks for three presets: **78 full-frame comparisons**. The corpus includes ordinary motion, 20-bit tick wrap and UINT32_MAX. It also checks unaligned crops, 4/8/16-row strips, replay, actual threaded preparation/raster, invalid input, partial preparation and deterministic allocation failure. Retained frame-17 FNV32 values are **3db6142e**, **e8d39a2e**, and **6418ae66**.

Successful execution prints 48 VCR_NATIVE_HASH records for four models, three presets and ticks 17, 56, 99 and 142, then PASS,all-vcr-oil-checks. Hashes supplement complete pixel comparisons.

[The study](tools/vcr_oil_study.cpp) keeps the frozen predecessor as a fifth timing participant. For each preset it runs 41 paired repetitions, rotates model order, uses matched ticks, and renders two untimed warm frames after each model switch. Allocation is excluded from steady-frame timing. All 615 raw generation/raster/whole-frame observations are emitted, alongside summaries and compiler/flag/machine metadata.

These times are **native host computation only**: no SPI, DMA, touchscreen, FreeRTOS wakeup or panel cadence. Firmware preparation, raster, scheduling, submission, completion and frame measurements determine physical benefit. Do not multiply historical CYD FPS by a host speedup ratio.

Early executor restarts discarded local development runs. Those missing logs were not reconstructed from remembered medians. The fresh retained run below was regenerated from the pinned remote source, with complete raw observations and file bindings.

## Retained native result and visual review

**Host computation only; changed-source physical evaluation remains NOT-RUN.** These retained runs use source **92201346f578607934c5347b536fc43f7e2f2728**, GCC **14.2.0**, **-std=c++17 -O2 -Wall -Wextra -Werror**, on an **AMD EPYC 9V74 80-Core Processor**, x86-64 Linux 6.18.57. [Source/binary bindings and paired ratios](evidence/visual-compute-renaissance-001/oil-source-binding.json) identify the exact files and executable.

The table gives median whole computation time and **median paired speedup against the frozen predecessor**, using the 41 rotated repetitions. A paired-ratio median need not equal the ratio of the two time medians.

| Preset | Frozen predecessor | EXACT | FAST | RICH |
|---|---:|---:|---:|---:|
| Marbled film | 2.215 ms | 1.352 ms / 1.626× | 0.790 ms / 2.751× | 1.772 ms / 1.240× |
| Broad slick | 1.905 ms | 1.159 ms / 1.607× | 0.717 ms / 2.659× | 1.502 ms / 1.282× |
| Fine eddies | 2.314 ms | 1.477 ms / 1.569× | 0.919 ms / 2.576× | 1.899 ms / 1.196× |

[All 615 raw observations](evidence/visual-compute-renaissance-001/oil-host-benchmark-paired.jsonl) are retained. Shared-host scheduling noise is visible: the RICH paired 10th-percentile ratios are 0.915× for broad-slick and 0.953× for fine-eddies, despite positive median gains. These are neither per-frame guarantees nor ESP32 estimates. The new Reference control is also measured separately, avoiding an assumption that its timing is identical to the frozen source.

The restored O2 checker again passed **1,505 gates**, including **78 independent full-frame comparisons**; its [complete native oracle log](evidence/visual-compute-renaissance-001/oil-native-o2.log) is retained. These checks qualify the numerical/raster subset, not the complete physical firmware.

[The native comparison sheet](evidence/visual-compute-renaissance-001/oil-native-comparison.png) and [decoded temporal snapshots](evidence/visual-compute-renaissance-001/oil-rich-motion-grid.png) were visually reviewed. RICH produces denser, more saturated contour networks with evolving broad structures. Across the 48-frame auditions it uses 3,401–3,614 distinct RGB565 values versus 589–618 for Reference; this describes the treatment, not an aesthetic score.

| FAST preset | Spatial RGB RMSE | Temporal-delta RMSE | Pixels differing from Reference |
|---|---:|---:|---:|
| Marbled film | 13.236 | 4.441 | 63.7% |
| Broad slick | 8.616 | 3.368 | 51.5% |
| Fine eddies | 14.838 | 4.337 | 70.6% |

Error units are expanded 8-bit RGB channels, without gamma weighting. [The complete quality receipt](evidence/visual-compute-renaissance-001/oil-native-quality.json) preserves source/input hashes, peaks, percentile errors, colour statistics and successful lossless animation roundtrips. The 16-frame preview clips intentionally sample every third native frame, so they must not be used to infer target cadence.

**Promotion/rejection decisions:** retain EXACT as the faithful optimisation candidate; retain FAST as an explicitly approximate speed/memory option, with broad-slick the best first audition; reject FAST fine-eddies as a silent quality-preserving substitution because small contours merge and disappear. Retain RICH as the new art candidate, with its greater contrast and frame-to-frame colour activity subject to physical visual judgement. Reject a universal “fewer hashes means faster” rule, a guaranteed RICH speedup on every frame, and any conversion of these host ratios into promised CYD FPS.

## Reproduce images and inspect approximation

From the experiment directory:

~~~sh
g++ -std=c++17 -O2 -pthread -DVL_OIL_TEST_ALLOCATOR \
  src/oil_flow.cpp src/visual_noise.cpp \
  tools/reference/oil_flow_predecessor.cpp tools/vcr_oil_check.cpp \
  -o vcr_oil_check
./vcr_oil_check

g++ -std=c++17 -O2 \
  '-DVCR_BENCH_FLAGS="-std=c++17 -O2"' \
  src/oil_flow.cpp src/visual_noise.cpp \
  tools/reference/oil_flow_predecessor.cpp tools/vcr_oil_study.cpp \
  -o vcr_oil_study
./vcr_oil_study --benchmark > oil-host-timings.jsonl
mkdir -p oil-raw oil-preview
./vcr_oil_study --preview oil-raw/oil > oil-preview-hashes.log
python tools/vcr_oil_report.py --input-dir oil-raw --output-dir oil-preview --animate
~~~

The report uses 48 native frames per preset/model at ticks **17 + 3 × sample**. Spatial error compares FAST to Reference in expanded 8-bit RGB channels from actual RGB565 words. Temporal error compares successive-frame differences. Bounded histograms retain mean absolute, RMS, peak and 99th-percentile error.

The contact sheet shows Reference/Exact, FAST and RICH at one tick. Optional lossless WebP triptychs retain every third sample: sixteen frames at 300 ms each on the nominal 30 Hz simulation clock. The exporter decodes every animation frame and verifies native-image pixel preservation. This is preview-file verification, not physical display qualification.

Raw input and source SHA-256 values are recorded. Colour count and chroma describe the new treatment, not aesthetic acceptance. Inspect contour loss, coarse lattice shapes, relief edges and the more active RICH colour response at native screen scale. Use exact-output GRAM comparison for Reference/Exact and direct owner judgement for FAST/RICH.
