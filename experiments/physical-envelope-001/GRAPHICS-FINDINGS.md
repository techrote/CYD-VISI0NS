# Current graphics results — physical closeout

The installed classic ESP32 O3 image is source freeze 6fcfcf1470aae4e7e2391f145627c8aab01de56e,
source digest d136faace0b60c40c7de20b3c447ae7ef69446bde3f3b8c358dac4abe252ed0d,
SHA256 defa46cb7a1e567a10c057b9b23b79f0ee683f451e1adf880e699b713300bcdd.
[Handover](HANDOVER.md) binds hardware, source, tools, packages and resume steps.

## Complete compositing frames

Both sides use this exact image, ROWS8, optimized RGB565 wire generation and
asynchronous two-tile pipeline. MODE2 uses core1; MODE3 splits each tile across
core1/core0 and joins before submission/reuse. Control:one fresh boot, 120 samples
per case. Dual:two fresh boots, 240/case, with exact cross-cohort output hashes.
Native variants remain single-core. FPS is 1e6/mean completed-frame interval,
including scheduler/yield, not optical refresh.

| Procedural scene | Single FPS | Dual FPS | Dual compute median | Dual frame-call median |
| --- | ---: | ---: | ---: | ---: |
| Two full RGB565 fields, half blend | 22.544 | 30.303 | 21.74 ms | 31.66 ms |
| Feathered radial per-pixel mask | 23.809 | 30.303 | 20.56 ms | 31.65 ms |
| Base + ribbon + disk + grid | 13.063 | 23.985 | 39.16 ms | 40.46 ms |
| Binary ARGB1555 | 21.277 | 30.303 | 23.11 ms | 31.70 ms |
| RGB222 skip/half/opaque/black | 22.765 | 30.303 | 21.33 ms | 31.64 ms |
| RGBA2222 skip/one-third/two-thirds/opaque | 21.741 | 30.303 | 22.47 ms | 31.68 ms |
| RGB222 skip/half/opaque/invert | 22.225 | 30.303 | 21.97 ms | 31.66 ms |

Exact medians/p95/p99 and scalar/native/wait-each competitors:
[dual report](evidence/core-dual-composite-report/report.md),
[control](evidence/core-control-composite-report/report.md).
Formats differ in color/coverage semantics and are not quality-equivalent.
The four-layer scene remains compute-limited. Tile splitting is useful for these
heavier generators, unlike earlier cheap fields already close to the SPI limit.

## Ordered bitplane modifier shaders

Each full 320x240 LSB-first plane uses 9600 B. Ordered set bits select invert,
channel-floor halfshade, half tint and green-XOR, repeating for more planes.
A fresh full plane stack is generated every frame. The base is procedural
plasma, not a stored RGB framebuffer. Operator order changes the image.

| Planes | Payload | Single FPS | Dual FPS | Dual compute median | Fill, included in compute |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 9600 B | 30.303 | 30.303 | 10.91 ms | 94 us |
| 2 | 19200 B | 30.303 | 30.303 | 13.64 ms | 185 us |
| 4 | 38400 B | 24.390 | 30.303 | 20.49 ms | 362 us |
| 8 | 76800 B | 15.625 | 28.572 | 32.42 ms | 762 us |

Eight-plane dual frame call:34.263 ms; mean interval35.000 ms. Four-plane call:
32.085 ms; interval33.000 ms. Eight-pixel windows and all-zero skipping speed up
isolated application1.29x/1.37x/1.40x/1.44x at 1/2/4/8 planes for precomputed320x16
tiles, excluding base generation/fill/display.
[Dual](evidence/core-dual-mask-report/report.md),
[control](evidence/core-control-mask-report/report.md), [contracts](MASKS.md).

## Cause of the upper FPS bound

320x240 RGB565 is 153600 bytes. At40 MHz SPI, ideal payload time30.72 ms gives32.552 FPS
before commands/gaps. The older four-scene pipeline measured31.25 FPS (4.8MB/s,
96% of nominal5MB/s). Current scenes fitting beneath DMA reach 30.303 FPS
(4.655MB/s,93.1%). Their31.6 ms calls plus yield/scheduler align near 33 ms.
Smaller source formats save storage/computation; the LCD still receives RGB565.

The earlier strip sweep approached30.742 ms with 120-row wire tiles. Large tiles
consume SRAM and reduce overlap opportunities. AtROWS8, each5120 B strip has an
ideal1.024 ms payload time. Four-layer compute39.16 ms and 8-plane compute32.42 ms
exceed the overlap budget. Compute and DMA spans overlap and cannot simply be
added. Submission/wait includes busy polling, not idle CPU. No CPU occupancy or
logic-analyzer SPI trace was measured.

## Arithmetic and memory budgets

For5120 precomputed pixels current packed/scalar medians are470/619 us constant
RGB565 blend,619/683 us per-pixel alpha,491/545 us ARGB1555,870/881 us RGB222half/black,
881/891 us invert and 1223/1223 us four-alpha. Two initially slower branchless/
variable-weight candidates were replaced with measured branch/constant-weight
formulas. The earlier image/report preserves those negative results separately.

| Resource | Measured/reserved value |
| --- | ---: |
| Static internal data | 25264 B |
| Two maximum DMA tiles, including atROWS8 | 20480 B |
| Worker requested stack | 3072 B |
| Worker highwater free after both suites | 2308 B |
| Idle MODE2 after finite suites | 251088 B internal8bit free |
| Idle MODE3 after finite suites | 247640 B internal8bit free |
| Largest internal8bit contiguous block | 110580 B |
| MODE2 active8-plane allocation view | 174160 B free |
| MODE3 active8-plane allocation view | 170712 B free |

Each plane allocation accounts for payload+16 B in these captures and is freed
between cases. Matched post-suite worker delta 3448 B includes task/allocator
costs, not separately attributed. Both dual boots reproduce248472 B before and
247640 B after; the same832 B phase difference occurs in the control. This follows
native conversion-path use, consistent with retained driver buffers; exact
allocator attribution is uninstrumented. Do not claim zero leak or compare
unlike phases. Largest block stays110580 B. Capability heap views overlap.
Full contiguous153600 B RGB565 allocation failed. MALLOC_CAP_32BIT alone is not
safe for ordinary byte/halfword/floating-point buffers. PSRAM was not initialized.

## Correctness and evidence

Native O2/O3 ASan/UBSan strict-warning oracles cover all 65536 ARGB1555 words,
all 256 packed8bit codes against37 bases, RGB565 rounding, seven scenes/five
phases, mask offsets/tails/in-place and wire order. Target COMPCHECK covers
2688000 logical pixels/invocation; MASKCHECK1536000, including actual worker
paths. Timed paired hashes cover final tiles; full logical checks are separate.
All three current finite cohorts pass pre/post checks. Both dual boots have
identical complete benchmark output-hash maps.

Eleven full-frame LCD GRAM readbacks atphase17 match native references exactly:
844800 pixels,0different. [Gallery/raw evidence](evidence/lcd-shots-core/README.md).
These establish stored controller pixels, not optical tearing/panel response or
temporal quality. Owner separately accepted the original feedback static image.
Host previews/video are labeled separately.

Current-image MODE3/ROWS8 COMPSTRESS ran 840.024446 s and 24693 frames, all 7scenes twice. MASKSTRESS ran 240.024743 s and 7120 frames:1/2/4/8 planes produced1818/1818/1817/1667. Pre/post logical checks and heap integrity pass. Released internal8bit heap returns to 248472 B after both; largest remains 110580 B. [Receipt/raw](evidence/graphics-core-endurance/receipt.json). The last roughly 60s8-plane segment is about27.8 FPS, below the finite 28.572 FPS; cause remains unmeasured. Preserve phase/cadence scope and resolve with next-day A/B captures before a sustained FPS claim. Fresh-boot current-image MODE5/ROWS8 SCENES gives about31.25 FPS for each original scene (120 pipeline samples/scene), followed by240 s/7499 frames across all 4 and passing final checks; released heap248472 B/largest110580 B. [Follow-up](evidence/graphics-post-endurance/receipt.json). Final offline replay verifies62 complete captures against11 preserved images; no accepted capture remains incomplete. See [audit](evidence/audit-final.json).
The C7 image's30-minute56238-frame run remains separate evidence in
[initial findings](FINDINGS.md).

## Recommendations for the primary renderer

1. Use specialized LUT/scanline generation and direct RGB565 wire output with
   two DMA tiles. Separate source/state storage from LCD transfer format.
2. Use next-state core0 prefetch for the original Life/feedback simulations;
   use tile-split generation for these heavier compositors/modifier stacks.
   Select scheduling by workload rather than one global dual-core policy.
3. Adopt packed RGB565 blend, bit-sliced Life and rolling feedback with reference
   oracles. Branchless arithmetic did not automatically outperform branches.
4. Four full modifier planes are a useful measured point:38400 B, fill included,
   30.303 FPS dual-core. Eight cost 76800 B and reach 28.572 FPS in this workload.
5. Partial rectangle updates reduce transfer for bounded damage. Controller scroll
   command timing is promising, but rotation-aware optical scrolling is unqualified.
   Extra full-screen FPS needs fewer bytes or another verified interface budget.
6. Keep crypto to deterministic-PRNG A/B research. Dithering and user-proposed
   moirémapping need quality/precalculation study before hardware adoption.
   See the [next-days roadmap](ROADMAP.md).
