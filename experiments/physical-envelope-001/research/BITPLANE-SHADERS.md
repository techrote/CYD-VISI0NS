# Binary bitplane shader and Moiré mapping hypothesis

This is a host-side research checkpoint for the user's proposed moirémapping
scheme: binary spatial fields and ordered pixel operators producing apparent
continuous or multiscale structure, with beats and generated harmonics as
initial controls. Moiré and sampling phenomena are known; the proposed renderer
design is experimental and its novelty has not been assessed. It has no
physical target result. The
separate current renderer uses ordered 1-bit modifiers; see
[`../MASKS.md`](../MASKS.md) for its real workload and the current physical
measurements.

## Sampling and beat interpretation

For two signed sinusoidal carriers with spatial frequencies `kA` and `kB`, a
product contains sum and difference frequencies. Thresholding each carrier to
one bit adds odd harmonics. AND/OR/XOR combinations therefore create carrier,
DC and beat terms whose amplitudes depend on threshold phase and operation. A
visible difference-frequency fringe is newly synthesized output structure; it
is not recovered detail from the analog source carriers. On a 320 × 240 pixel
lattice, frequencies are sampled modulo integer cycles per pixel, with
additional reflection equivalences for real cosine fields. Different
continuous carriers can therefore produce the exact same sampled bitmap.

As a concrete rational-phase example, `A = cos(2π·0.5x)` and
`B = cos(2π·(0.49x + 0.01y))`, both thresholded at zero on integer pixel
coordinates, predict a difference vector of magnitude `sqrt(2)·0.01` cycles
per pixel, or a 70.71 pixel period normal to its fringes. Since `A` is exactly
Nyquist, its binary sign is column alternation. Away from samples exactly on a
threshold boundary, XOR with `B` demodulates to a low-frequency binary field;
AND/OR additionally retain DC and high-frequency content. The beat geometry is
an analytic hypothesis to verify against the finite sampled array and its 2D
spectrum. Use an explicit rational-phase threshold and tie rule: host floating
`cos()` near zero can create false discrepancies between mathematically
equivalent aliases.

An alias control is `B' = cos(2π·(0.51x − 0.01y))`. It equals `B` at integer
coordinates for zero phase because `(0.51, −0.01) = (1, 0) − (0.49, 0.01)`;
for nonzero phase, transform the phase sign consistently. A checker should
prove exact equality of the generated 1-bpp arrays before comparing spectra.
This is evidence of sampling ambiguity, not extra spatial resolution.

Phase, orientation, crop, threshold tie behavior and display motion all matter.
Near-Nyquist patterns are phase-sensitive; rotation changes their relation to
the pixel lattice. A moving phase can introduce temporal flicker or a temporal
beat at the frame rate. LCD GRAM equality does not establish optical appearance
or temporal comfort. A host study should report spatial peaks and windowing,
frame-to-frame correlation and temporal frequency, rather than relying on an
unlabelled preview.

## Exact channel-LUT precalculation candidate

The current modifiers are channel-separable: invert, floor-halfshade,
floor-rounded half-tint and green-channel XOR. For each channel, an enabled
layer pattern determines a small exact map from its input channel value to its
output value. The candidate in
[`bitplane_lut_precalc.py`](bitplane_lut_precalc.py) builds:

- One four-layer table: `16 × (32 red + 64 green + 32 blue) = 2,048` bytes.
- Two sequential four-layer tables for eight layers: 4,096 bytes total.
- One full eight-layer-pattern table: `256 × 128 = 32,768` bytes.

The two-table form preserves ordering and intermediate RGB565 quantization by
applying the first group to the input channels, then using those channel values
as the second group's table indices. The script exhaustively compares both
LUT forms with an independent word-level version of the current modifier
contract across all 65,536 RGB565 words and all 256 selection patterns. It
also asserts hand-calculated color vectors and emits byte counts and SHA256s
for reproducibility. The current fixed order and tint values (blue at layer 2,
white at layer 6) are part of the table contract; changing them requires a new
table and new verification.

The command `python research/bitplane_lut_precalc.py` passed 16,777,216 full
RGB565/pattern comparisons for each candidate. The hashes are for the
channel-major, row-major `uint8` serialization described in the script:

| Candidate | Bytes | SHA256 |
| --- | ---: | --- |
| One four-layer group | 2,048 | Not emitted as a standalone artifact |
| Two sequential four-layer groups | 4,096 | `455011792081f91d13b97051933f7f4dcee175923a41a854ac329e1cb0a76915` |
| Full eight-layer pattern map | 32,768 | `0098bdd98b9188f990110159fd1752193ffe2243545fee8e73a81381916aa188` |

This is an exactness and storage check only. Table build time, target fetch
cost, internal SRAM versus flash/cache placement, mask-bit gathering,
cache contention and full-frame performance are **NOT RUN**. A lookup may
cost more than the existing block-of-eight path, which skips zero-mask blocks.
The 4 KiB grouped table is a bounded candidate, not an optimization result; the
32 KiB table may impose avoidable SRAM pressure. Any later A/B must include
table construction or update, bit extraction, table fetch/application,
allocation and complete displayed-frame timing, while preserving the current
ordered RGB565 results.

## Bounded next experiments

1. **Host sampling model:** generate exact fixed-point/rational binary carriers
   with explicit phase and boundary rules; compare direct fields, AND, OR and
   XOR. Include an exact-alias pair, small integer phase shifts, rotations,
   finite crops and at least one non-Nyquist control. Verify bit equality and
   report 2D FFT energy/peaks, local contrast and frame-to-frame correlation.
2. **Host mask path:** feed selected planes through the existing reference and
   fast mask kernels. Compare unchanged fields, one combined Boolean plane and
   ordered multi-plane modifier output. Where operations commute (for example,
   repeated inversion reduces to XOR of its enable masks), state and test that
   exact equivalence; do not collapse noncommuting shade/tint stages by
   assumption.
3. **Host LUT oracle:** run `python research/bitplane_lut_precalc.py`. Preserve
   the generated table sizes and hashes with any later target artifact. The
   completed host result is retained in
   [`../evidence/bitplane-lut-precalc.json`](../evidence/bitplane-lut-precalc.json).
4. **Only after host review:** if an output is useful and phase-stable, run a
   bounded O3 target comparison at the existing row setting. Keep generated
   masks, precombined masks and LUT variants separate; verify full-frame pixels
   and compare memory, per-kernel time, foreground/worker timer spans, interval
   and the complete display path. No firmware adoption is implied by this
   checkpoint.
