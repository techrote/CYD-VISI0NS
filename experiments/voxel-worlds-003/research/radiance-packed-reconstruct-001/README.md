# Packed two-channel exact reconstruction probe

This is a standalone algorithm prototype. It does not edit or build the R0b
checkout, alter a firmware package, open a serial port, or claim a target speed
gain. The generated reference body is extracted from clean commit
`0b630a1f5b3614f489b61b36ed2f841cf809f811`, Git tree
`8bdf009e4a7efb632ff14a937f343f4ddf824f49`; the pinned
`src/population/radiance_voxel.cpp` SHA-256 is
`c6de33671cfbe9bec42b4f25baa6d526262875c1ff91a27efcca9797b4f13952`.
`generate_probe.py` refuses a changed source hash, dirty checkout, or different
commit before emitting the probe. It copies the original `reconstruct()` and
the exact mapped/row-LUT `reconstructMapped()` body (lines 48–84), changing only
the mapped function name and adding a no-inline entry attribute for isolated
measurement.

The current Radiance path maps X once per output column, uses the 240-entry row
LUT, loads four 4+4-bit samples, and rounds the exact separable result with
`(sum + 15) / 30`. The probe compares that source body with alternatives that
produce identical packed output bytes:

- `scalar_source_reference`: exact source mapped function.
- `packed_separable`: two 16-bit channel lanes through the same separable
  weights; six packed multiplies instead of twelve scalar sample multiplies.
- `scalar_direct_inline` / `packed_direct_inline`: direct bilinear coefficients
  computed per pixel.
- `scalar_direct_lut` / `packed_direct_lut`: 30-entry table of four bilinear
  coefficients; eight scalar or four packed sample multiplies.
- `packed9_direct_lut` / `packed9_quotient_lut`: independent 9-bit lanes
  (`high << 9 | low`) with direct packing; the latter replaces two reciprocal
  divide multiplies with a 466-byte exact quotient table.
- `packed9_expand_lut` / `packed9_expand_quotient_lut`: also expand each source
  byte through a 256-entry, 512-byte table before weighting.

## Exactness checks

For each of the 30 `(fx, fy)` combinations, the probe exhausts all 65,536
four-nibble input tuples. It checks the scalar reference, 16-bit packed lanes,
and 9-bit packed lanes, including a complementary low-channel pattern that
exercises both lanes independently. This covers **1,966,080 nibble/weight
tuples**. It also checks **500,000 randomized mixed-byte quads** and every
pixel of 51 mapped 320×240 fields: the three deterministic source patterns
plus 48 random 64×40 byte fields. Every candidate is compared against the
extracted source `reconstructMapped()` body, and that mapped body is compared
with the extracted original `reconstruct()`.

The no-carry bounds are direct: the four weights are nonnegative and sum to
30. Either 4-bit channel contributes at most `15 × 30 = 450`; rounding adds 15,
so each accumulated lane is at most **465**. That fits below both the 16-bit
lane limit 65,536 and the 9-bit lane limit 512. The 9-bit packed sum remains
below 238,546 in a 32-bit accumulator. No cross-lane carry is possible under
these bounds.

## Native timing

Compiler: Clang 23.1.4, `-std=c++17 -O3 -DNDEBUG -march=native`, on an AMD Ryzen
5 5600X Windows host. Each independent process reports the median of seven
timed samples, each processing 32 full 320×240 mapped rasters and four rotating
2,560-byte fields. The table reports the median of seven independent process
medians; ranges show those seven process medians. Every variant had the same
checksum `315310840`.

| Variant | Median ns/call | Three-run range | Host speed vs source |
| --- | ---: | ---: | ---: |
| Scalar source reference | 7.21 | 7.07–7.31 | 1.00× |
| Packed separable | 4.62 | 4.60–4.77 | 1.56× |
| Scalar direct, inline weights | 5.79 | 5.64–5.92 | 1.25× |
| Packed direct, inline weights | 4.46 | 4.34–4.68 | 1.62× |
| Scalar direct, coefficient LUT | 5.72 | 5.67–5.95 | 1.26× |
| Packed direct, coefficient LUT | 3.23 | 3.10–3.35 | 2.23× |
| Packed 9-bit, coefficient LUT | 3.44 | 3.29–3.64 | 2.10× |
| Packed 9-bit + quotient LUT | 3.21 | 3.08–3.33 | 2.25× |
| Packed 9-bit + expansion LUT | 4.25 | 4.17–4.57 | 1.70× |
| Packed 9-bit + expansion and quotient LUTs | 3.81 | 3.74–3.86 | 1.89× |

On this host, the packed coefficient-LUT variant wins over the exact source
body. The quotient LUT gives a small additional host gain. The 512-byte
expansion LUT is a negative: it is slower than direct packing, even when
combined with the quotient LUT. The inline packed form avoids the 120-byte
coefficient table but pays for coefficient setup; it is also slower than the
coefficient-LUT form here. These are host results only.

## Xtensa GCC 8.4 object comparison

The standalone kernels were compiled with
`xtensa-esp32-elf-g++ 8.4.0 -std=gnu++17 -O3 -DNDEBUG
-DPROBE_TARGET_OBJECT=1 -fno-exceptions -fno-rtti -ffunction-sections
-fdata-sections -fstack-usage -fno-lto`. Each entry point is no-inline so the
object exposes isolated kernel costs. Counts below come from the actual Xtensa
object disassembly. “Variable multiplies” counts `mull` and `mul16u`; the two
“divide multiplies” in ordinary forms are reciprocal-constant operations
(`mulsh` or `muluh`) for division by 30.

| Variant | Variable multiplies | Divide multiplies | Instructions | Text + literals | Added const tables | Static stack |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Scalar source reference | 12 | 2 | 72 | 205 B | 0 B | 32 B |
| Packed separable | 6 | 2 | 69 | 210 B | 0 B | 32 B |
| Scalar direct, inline weights | 12 | 2 | 74 | 213 B | 0 B | 32 B |
| Packed direct, inline weights | 8 | 2 | 78 | 237 B | 0 B | 32 B |
| Scalar direct, coefficient LUT | 8 | 2 | 69 | 201 B | 120 B | 32 B |
| Packed direct, coefficient LUT | 4 | 2 | 73 | 225 B | 120 B | 32 B |
| Packed 9-bit, coefficient LUT | 4 | 2 | 73 | 225 B | 120 B | 32 B |
| Packed 9-bit + quotient LUT | 4 | 0 | 73 | 223 B | 586 B | 32 B |
| Packed 9-bit + expansion LUT | 4 | 2 | 69 | 209 B | 632 B | 32 B |
| Packed 9-bit + expansion and quotient LUTs | 4 | 0 | 69 | 207 B | 1,098 B | 32 B |

All variants share the existing 480-byte row LUT; “added const tables” includes
only tables required by that variant. The coefficient table is 120 bytes, the
quotient table is 466 bytes and the expansion table is 512 bytes. The 9-bit
expansion variants reduce instruction and text counts but add four 16-bit
table reads per pixel. The quotient-LUT form removes the two reciprocal
multiply instructions but adds two byte-table reads. GCC 8.4’s object confirms
the multiply reductions; it does not establish cycle savings on the ESP32.

The disassembly makes those setup loads visible: the source kernel has seven
`l8ui`, one row-table `l16ui` and three literal-pool `l32r` loads. The packed
coefficient-LUT kernels have eleven `l8ui` (four additional coefficient
bytes), one `l16ui` and six `l32r`. The quotient-LUT form has thirteen `l8ui`
(two additional quotient bytes) and no reciprocal-division multiply. The
expansion-LUT forms have five `l16ui` loads, four more than the source path,
for the four sample expansions. These are Xtensa instruction counts from the
object, not measured memory latency.

This is object-level cost, not linked firmware delta. Production inlining,
linker garbage collection, flash-cache behavior, scene call frequency and
overall memory layout can change both code size and speed. No cloud buffers or
arena allocations are added by these probes.

## Frame-budget context and next step

The active target gates are **100,000 µs/frame** for the 10 FPS hard floor and
**83,333 µs/frame** for the 12 FPS target. The current retained physical
Radiance comparison is 92,007 µs for the reference and 88,993 µs for the
combined image; the latter still needs 5,660 µs saved to reach the 12 FPS
target. If every output pixel made exactly one reconstruction call, the native
host microkernel alone would take about 0.554 ms with the source function and
0.247 ms with the fastest prototype. This is only a host arithmetic scale check;
it cannot be converted into an ESP32 frame-time estimate or a claim that the
candidate closes the target gap.

No target firmware build, board execution, clock change, S3 SIMD, or frame-rate
claim is part of this probe. A reasonable future target test would first
compare the compact 16-bit packed coefficient-LUT form against the source
function in the existing native/ET_REL workflow, then retain exact image/state
checks before any authorized physical A/B. The 9-bit quotient-table version
should remain a separate candidate because its 466-byte flash table trades two
multiply instructions for data loads. Neither candidate is integrated here.

## Reproduction and artifacts

From the primary repository root, run:

    powershell -ExecutionPolicy Bypass -File experiments/voxel-worlds-003/research/radiance-packed-reconstruct-001/build_probe.ps1
    python experiments/voxel-worlds-003/research/radiance-packed-reconstruct-001/analyze_results.py

The generator checks that the R checkout is still clean at the pinned commit
and that the exact source file hash matches before emitting
`reconstruct_probe.cpp`. `native-results.log` records exactness and one native
timing run; `native-repeat-001..007.log` retain the seven independent timing
runs. `reconstruct_probe_xtensa.o`, `.asm`, `.su`, `xtensa-section-sizes.txt`,
and `xtensa-symbol-sizes.txt` retain the GCC 8.4 code and stack evidence.
