# Full-color compositing and transparency

This lab benchmarks seven fused, full-color FX workloads. They exercise
multi-layer compositing patterns; they are not a replay of the Diviner
application's complete scene graph and do not prescribe Foundation architecture.

## Current image and physical checks

The physically installed O3 image contains both these compositors and the newer
1-bit mask pipeline. Its source checkpoint is `6fcfcf1`; use
[`evidence/build-manifest.json`](evidence/build-manifest.json) for the exact
source digest, binary hashes, build details and saved packages. The installed
O3 image is 453,488 bytes with 25,264 bytes static RAM according to that build.

On-target `COMPCHECK` passed across all seven scenes at five phases, comparing
2,688,000 logical pixels before DMA. `MASKCHECK` also passed for all four mask
layer counts and five phases, comparing 1,536,000 pixels. Eleven frame-17 LCD
GRAM readbacks (seven composite scenes and four mask scenes) match their native
RGB565 references at all 844,800 pixels: zero differing pixels. The readbacks
come from the LCD controller's GRAM over the 4 MHz read path. They are not camera
photographs and do not establish optical scanout, tearing or viewing quality.
See [`evidence/lcd-shots-core/README.md`](evidence/lcd-shots-core/README.md),
[`comparison.json`](evidence/lcd-shots-core/comparison.json), and the
[labelled gallery](evidence/lcd-shots-core/gallery.png).

## Scenes and pixel contracts

| Scene | Work per output pixel |
| --- | --- |
| `dual-field` | Two procedural RGB565 fields, one constant 8/16 blend |
| `masked-field` | Procedural base and second field, one moving feathered radial blend |
| `layered-four-layer` | Base, ribbon, disk and grid with three ordered variable-alpha blends |
| `binary-argb1555` | Moving binary mask with 5:5:5 color converted to RGB565 |
| `rgb222-half` | One-byte RGB222 plus transparent/half/opaque/black coverage |
| `rgba2222-four` | One-byte RGB222 with transparent, 1/3, 2/3 and opaque coverage |
| `rgb222-invert` | RGB222 coverage whose fourth code complements the RGB565 destination |

RGB565 alpha uses 17 integer weights from 0 through 16 with floor rounding in
quantized channel space. It is not gamma-correct linear-light blending. ARGB1555
uses A15/R14:10/G9:5/B4:0; 5-bit green is expanded by bit replication. RGB222
uses R7:6/G5:4/B3:2/A1:0, with R/B expanded to 0/10/21/31 and green to
0/21/42/63. The black, four-alpha and invert variants have distinct operation
contracts and quality tradeoffs from full RGB565 alpha.

## Measurements and memory

| Command | Cases and timing meaning |
| --- | --- |
| `COMPCHECK` | Full logical reference/packed/wire equality at five phases before DMA. |
| `COMPBLEND` | Twelve scalar/packed operations, 8/16 rows, three repetitions of 256 samples on precomputed inputs. Allocation, setup and hashes are outside timing. |
| `COMPKERNELS` | Seven scenes × 8/16 rows × scalar/packed × three repetitions of 256 samples. Tiles start at x=0,y=112; mask occupancy may differ from a full frame. |
| `COMPOSITE` | Seven scenes × three output variants × wait-each/pipeline × three repetitions of 40 frames. CFR=frame call, CFC=foreground compute, CFW=submit plus DMA wait, CFI=completion interval including yield. Frame hash covers the final tile after DMA drain. |
| `COMPSTRESS seconds` | Bounded seven-scene pipeline stress with elapsed time, per-scene frame totals and resource checks. The launcher defaults to 420 seconds; command range is 1–7,200 seconds. |

The compositor generates directly into strip buffers and does not retain four
full RGB565 framebuffers. The two 16-row DMA buffers remain reserved at
20,480 B, including `ROWS 8` and `ROWS 4`. `COMPBLEND` temporarily adds
30,720 B of precomputed source/base/mask payload. It is a separate blend-cost
probe, not retained scene memory.

`tools/capture.py` enforces bounded records and paired output hashes.
`tools/composite_report.py` accepts only complete, raw-hash-verified captures
with matching source, image, identity and configuration. Keep unlike source
revisions, rows and worker configurations in separate groups. `FRI` is software
completion cadence, not optical refresh; `CFW` includes busy-wait behavior.
Overlapping spans do not measure CPU occupancy.

## Current O3 MODE 2 control and pooled MODE 3 results

These captures use the same mask-augmented O3 image (`6fcfcf1`, source digest
`d136fa…` in the build manifest). MODE 2 is one complete fresh-boot control
capture (120 pipeline samples per scene). MODE 3 renders optimized wire-order
composite tiles as half-row tasks on the worker core; its table values pool two
complete fresh boots (240 samples per scene). This is a useful first
cross-mode comparison, while the unequal boot counts mean a repeated MODE 2
control is still needed for stronger qualification. See the [MODE 2 control
report](evidence/core-control-composite-report/report.md) and [two-boot MODE 3
report](evidence/core-dual-composite-report/report.md).

Values below are the packed-wire pipeline. `CFC` is the elapsed foreground
compute span; `CFI` is the mean completion interval including the firmware's
yield. `FPS = 1,000,000 / mean CFI`, rather than the reciprocal of a median.
The per-core work overlaps, and the elapsed timers do not measure CPU
occupancy or separate coordinator and worker cycles. `CFW` includes submission
and explicit DMA waits, so it is not a measurement of wire-only time.

| Scene | MODE 2 CFC median, µs | MODE 2 mean CFI, µs | MODE 2 FPS | MODE 3 CFC median, µs | MODE 3 mean CFI, µs | MODE 3 FPS |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Dual field | 42,017 | 44,357.217 | 22.544 | 21,743 | 33,000.167 | 30.303 |
| Masked field | 39,609 | 42,001.425 | 23.809 | 20,563 | 33,000.321 | 30.303 |
| Four layer | 74,081 | 76,553.125 | 13.063 | 39,159 | 41,691.946 | 23.985 |
| ARGB1555 | 44,765 | 46,999.033 | 21.277 | 23,109 | 33,000.246 | 30.303 |
| RGB222 half / black | 41,196 | 43,926.567 | 22.765 | 21,327 | 33,000.325 | 30.303 |
| RGBA2222 four level | 43,487 | 45,995.442 | 21.741 | 22,470 | 33,000.371 | 30.303 |
| RGB222 invert | 42,505 | 44,994.542 | 22.225 | 21,971 | 33,000.217 | 30.303 |

The pooled MODE 3 captures have lower elapsed `CFC` medians in every listed
scene than the single MODE 2 control. Mean `CFI` was near 33 ms for six scenes
and 41.692 ms for the four-layer scene. These two boots show repeatability
within MODE 3; a repeated MODE 2 cohort would strengthen the cross-mode
comparison. A 320 × 240 RGB565 payload clocked at 40 MHz has a 30.72 ms
ideal transfer-time floor; the observed intervals and `CFW` spans do not
separate actual bus occupancy, synchronization or scheduler delay, and do not
establish an optical refresh rate.

The separate current-image COMPSTRESS840 completed 840.024446 seconds and 24693 frames across all seven scenes, followed by passing COMPCHECK/MASKCHECK and heap checks. Free internal8bit heap returned to 248472 B and largest block remained110580 B. Full raw evidence and per-scene counts are in [graphics-core-endurance](evidence/graphics-core-endurance/receipt.json). This is bounded qualification, not an optical or universal stability guarantee.

## Preliminary single-cohort result — older source revision

The first physical composite timing capture is
[`evidence/composite-single-o3/report.md`](evidence/composite-single-o3/report.md),
a single O3 cohort from the earlier `25872c5` / `e40ff0…` source revision. Each
scene has 120 `FRI` samples (three repetitions of 40) from one fresh capture.
The table shows packed-wire pipeline mean FPS calculated as 1,000,000 divided
by mean `FRI`. These results predate the currently installed mask-augmented
`6fcfcf1` image and are not a repeated-boot or dual-core comparison.

| Scene | Mean FRI, µs | FPS |
| --- | ---: | ---: |
| Dual field | 43,998.825 | 22.728 |
| Masked field | 42,001.383 | 23.809 |
| Four-layer | 76,556.142 | 13.062 |
| ARGB1555 | 46,999.100 | 21.277 |
| RGB222 half / black | 47,739.175 | 20.947 |
| RGBA2222 four-level | 44,994.758 | 22.225 |
| RGB222 invert | 44,994.558 | 22.225 |

The older isolated 16-row `COMPBLEND` results also show an important negative
case: the RGB222 half/black `2222` packed path measured 1,501 µs versus 881 µs
scalar; the four-level path measured 1,506 µs versus 1,223 µs scalar. Packed
arithmetic is not inherently faster for every format.

A subsequent constant-weight optimization passed native tests. The physical
MODE 2 control and pooled MODE 3 captures above use the current
mask-augmented image. MODE 5's background worker is for the original
cellular/feedback state step and remains parked during composite rendering.
The older single-cohort table above remains useful only as a historical result
for its earlier source revision.
