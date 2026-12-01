# Compiler, BLOCK2, and independent source review

## Recommendation

Keep the exact full-quality kernels and the original compiler settings as the
default candidate. BLOCK2 is a separate, visibly lower-quality experiment for
ice, mercury, and lava. No physical speed result or 24 Hz acceptance is claimed.

The executor became unavailable after local builds/tests and before publication
of all local evidence. Original local benchmark CSVs, generated previews, and
compiler logs are **NOT_RETAINED** unless independently recovered by the
principal. They must not be reconstructed from percentile summaries. The
reproducible programs in this change allow CI to regenerate durable evidence.

The recorded frame-17 hashes are preserved in
[block2-reference-frame17.json](block2-reference-frame17.json). Their exact values
were printed before the failure; regenerated images must match them.

## Actual compiler and target audit

The baseline verbose build completed both classic ESP32 O2 and O3 environments.
The observations below came from its emitted commands, not only platformio.ini.

| Scope | O2 environment | O3 environment |
| --- | --- | --- |
| Project C++ | -O2 | -O2 followed by -O3; effective -O3 |
| LovyanGFX / Arduino compilation | -O2 | -O2 |
| Link | Explicit -fno-lto | Explicit -fno-lto |
| CPU definition | F_CPU=240000000L | F_CPU=240000000L |
| Common relevant options | -mlongcalls, -fno-jump-tables, -fno-tree-switch-conversion | Same |

Toolchain: Xtensa ESP32 GCC 8.4.0, crosstool-NG esp-2021r2-patch5.
Platform: Espressif32 7.1.3; Arduino ESP32 2.0.17 / IDF 4.4.7;
LovyanGFX 1.2.32. LTO was not active in the observed baseline.

The installed ESP32 SDK identifies target esp32 and Arduino loop core 1. Its
generic default CPU-frequency setting is 160 MHz, but Arduino initArduino calls
setCpuFrequencyMhz(F_CPU/1000000); the actual build commands define 240 MHz.
The runtime ID receipt remains the final clock check. A generic SDK
SPIRAM_SUPPORT definition does not mean this board has initialized PSRAM.
The candidate retains the existing no-PSRAM path and 40 MHz LCD-write constant.

The compiler core configuration exposes classic Xtensa integer multiply/high
multiply and division support. No S3 SIMD, new assembly, IRAM promotion,
overclocking, dual-core material scheduling, or memory-capability assumption
was introduced.

One isolated LTO compatibility experiment was attempted after establishing the
baseline flags. The first post-script attempt failed before linking and emitted
no -flto compile flags, so it did not test LTO. The corrected configuration used
explicit -flto and removal of -fno-lto, but stopped during dependency scanning
without a compiler diagnostic shortly before executor loss. **LTO compatibility
and size comparison are INCONCLUSIVE; no LTO firmware or speed result exists.**
Do not classify this as a compiler incompatibility. Production flags remain
unchanged.

The audit can be regenerated from a fresh retained verbose log:

~~~bash
python tools/audit_material_compiler.py build-verbose.log \
  --output compiler-audit.json
~~~

## Independent review of the exact kernels

Reviewer: compiler_alternatives_review, independent of quality_kernels.

| File | Reviewed source SHA-256 |
| --- | --- |
| src/material_fluids.cpp | 28c09191a65f88862601c10b23f59abdb12677926ca683cafa62bf2d51fce3ae |
| src/material_nature.cpp | 396108e57f25051e551d1e296f9d0846af1009b63fdeb95ae21437af457ced11 |
| src/material_thermal.cpp | 6a16ad0c8fdbcbd209f1c8ef6a3cefdc411655cfae6e7ef599f39cf8442e3fa2 |
| src/material_exact_luts.h | faac1ac4ea4fcc7f1a3aaf3c79ed2caed7145277293687c9fe6ff2d7f0199343 |

No source-correctness blocker was found in these diffs:

- Ice's 824-entry palette preserves intermediate RGB565 quantization. The
  glint override still precedes the centre brightening, matching the original
  operation order.
- Ice row and cell constants are invariant over their spans. The span length
  is positive and bounded by both the remaining crop width and the next
  32-pixel boundary, including offset cells on alternate rows.
- Validated coordinates keep all four bilinear grid neighbors in bounds. The
  specialized sampling retains the original numerator and +8/16 rounding.
- Lava's revised interpolation has a nonnegative bounded numerator and
  preserves signed half-tie rounding. The added independent oracle exhausts
  all 256 cubed byte triples.
- Mercury's sparse sparkle coordinates retain exactly the 47 eligible pixels.
  Truncating the stored phase to 16 bits is equivalent because the triangular
  function masks to 16 bits. Row offsets and crop seeking preserve boundaries.
- The small constant tables total 3,854 payload bytes. The linker map must
  confirm their placement and actual flash/RAM effects; source constness alone
  is not a target performance measurement.
- Acid, rocket, and portrait work is outside these changes. Full-quality
  frame equality, not visual similarity, remains the acceptance criterion.

Final host timings must be reviewed against their retained source-bound raw
cohorts. Physical cache behavior and target cycle savings remain unmeasured.

## Independent review of measurement and default behavior

The reviewed rescued main.cpp Git blob is
d0db243d227de3c0e3944249ed3aec6ffeffbd03, SHA-256
11107379197fdef093241dc661d4a2ea3544dfdfe15dc0919e77616afbb2c278.
The SHA-256 matches the value printed before executor loss.

The DMA sequence preserves buffer lifetime: raster into the alternate tile,
wait before submitting another transfer, then final drain. Reuse waits are
separate and should remain zero under this sequence; pre-submit waits and the
final drain have distinct counts and durations. The full-frame total remains
an independent clock interval from preparation start through endWrite after
the drain. Completion intervals include the explicit one-millisecond yield.

These measurements are elapsed host-side intervals on the ESP32, not optical
scanout. pushImageDMA call duration can include driver work and waiting. It is
not pure SPI wire duration or proof of a particular overlap fraction.

The source retains the two-tile admission check and full-quality defaults:
MATERIALCHECK and canonical SNAP invoke the full renderer; every new command
clears live BLOCK2 state. The explicit BLOCK2 benchmark and demo reject
unsupported scenes. SNAPBLOCK2 has separate begin/result/end tags and quality
metadata. A malformed SNAPBLOCK2 frame or failed readback probe still uses
the generic ERROR,SNAP label; this is a minor diagnostic-label limitation,
not a change to accepted frame contents.

## BLOCK2 specification, qualification, and reproduction

BLOCK2 computes the existing full-quality pixel at each even x/y coordinate
and repeats it into the corresponding 2x2 output block. The full-quality
fields, simulation tick, RGB565 format, and 153,600-byte transfer stay the
same. There is no new framebuffer or heap allocation in the module.

The module supports only ice, mercury, and lava. Its crop validation, including
odd starts and dimensions, leaves invalid destinations untouched. The default
renderMaterialFx API is unchanged.

Before executor loss, the O2 and O3 ASan/UBSan checks completed successfully:
72 deterministic frames, tiles of 4/8/16 rows, odd crops, edge crops, and invalid
inputs. The oracle first renders a complete full-quality frame and then indexes
that independent output buffer. A second Python/NumPy oracle verifies the raw
variant frames. LeakSanitizer could not run under the executor's ptrace
environment; the successful local runs used ASAN_OPTIONS=detect_leaks=0 while
AddressSanitizer and UndefinedBehaviorSanitizer stayed enabled. CI should run
its normal sanitizer configuration.

The inspected side-by-side previews showed visible quality loss: fine ice
facets and fractures become coarse, narrow mercury contours lose continuity,
and lava edges become stepped. BLOCK2 is not an interchangeable replacement
for the accepted full-quality images.

One completed frozen-baseline host benchmark used four repetitions, three
warmups, 40 samples per repetition, and 4/8/16-row cohorts. The printed
16-row raster medians were 1478.449 -> 541.027 microseconds for ice,
1921.652 -> 642.487 for mercury, and 2382.211 -> 801.691 for lava.
These are historical x86 host wall-time observations only. The local CSV is
NOT_RETAINED after executor loss, so these summaries are not an acceptance
receipt. They must not be used to forecast ESP32 completion intervals.
A later optimized-kernel benchmark completed but its CSV was not inspected
before the executor failed; no optimized BLOCK2 timing result is claimed here.

From experiments/physical-envelope-001, with a native C++ compiler, numpy, and
Pillow installed:

~~~bash
mkdir -p /tmp/cyd-full /tmp/cyd-block2 /tmp/cyd-block2-evidence
g++ -std=c++11 -O3 -Wall -Wextra -Werror \
  src/material_*.cpp tools/material_gallery.cpp -o /tmp/cyd-gallery
/tmp/cyd-gallery /tmp/cyd-full

g++ -std=c++11 -O3 -Wall -Wextra -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer \
  src/material_*.cpp tools/material_block2_check.cpp -o /tmp/cyd-block2-check
/tmp/cyd-block2-check /tmp/cyd-block2

g++ -std=c++11 -O3 -Wall -Wextra -Werror \
  src/material_*.cpp tools/material_block2_bench.cpp -o /tmp/cyd-block2-bench
/tmp/cyd-block2-bench > /tmp/cyd-block2-benchmark.csv

python tools/material_block2_evidence.py \
  --full /tmp/cyd-full --block2 /tmp/cyd-block2 \
  --timing candidate-o3=/tmp/cyd-block2-benchmark.csv \
  --output /tmp/cyd-block2-evidence
~~~

Repeat correctness at O2. Retain the raw CSV, build flags, source identity,
all 72 frame hashes, frame-17 raw files, contact sheet, and per-scene GIFs as
CI artifacts. GIF playback duration is illustrative, not a measured cadence.
Compare regenerated frame-17 SHA-256 values with the retained reference JSON.

Luna's later physical commands are explicit:

~~~text
MATERIALFRAMES ice mercury lava led
MATERIALFRAMES BLOCK2 ice mercury lava
DEMO BLOCK2 ice
SNAPBLOCK2 ice 17
SNAP ice 17
~~~

Repeat the selected cohorts at ROWS 4, 8, and 16 with matched source/image
identities and full-quality control first. Benchmark results, image equality,
memory stability, and visible quality are separate acceptance decisions.
The required p95 completion-interval gate remains 41,667 microseconds.
No physical board or COM-port operation was performed in this workstream.
