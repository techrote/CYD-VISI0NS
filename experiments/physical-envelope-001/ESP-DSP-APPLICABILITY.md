# ESP-DSP applicability to the classic CYD lab

**Scope:** read-only assessment of the current graphics kernels and the ESP-DSP
build already installed with this PlatformIO Arduino toolchain. No firmware was
changed for this review and no ESP-DSP candidate was run on COM28. “Measured” in
this note therefore means an upstream published benchmark only; it does not mean
a CYD result.

## Provenance and target

The current lab uses classic ESP32 (`esp32dev`) with `espressif32 @ 7.1.3` and
does not declare ESP-DSP in [platformio.ini](platformio.ini). The installed
Arduino SDK on this workstation already has an ESP-DSP archive:

| Evidence | Value |
|---|---|
| Installed SDK manifest | `espressif__esp-dsp: master 9b4a8b4` in `framework-arduinoespressif32/tools/sdk/versions.txt` |
| Corresponding upstream source revision | [`9b4a8b42b98f2f7cd614e47bb4d159acbe500bee`](https://github.com/espressif/esp-dsp/tree/9b4a8b42b98f2f7cd614e47bb4d159acbe500bee), dated 2024-02-21 in its [changelog](https://github.com/espressif/esp-dsp/blob/3c8ac0fdfec83740b783e200862c8d0c056de0ad/CHANGELOG.md) as ESP-DSP 1.4.11 |
| Installed classic archive | `.../tools/sdk/esp32/lib/libespressif__esp-dsp.a`, 2,005,488 bytes, SHA-256 `F424BEF66D4EFE4F8CE5B10B6C60CFB0AB1402C88E5775FE294DAF555B120FB2` |
| Installed build configuration | SDK manifest reports `CONFIG_DSP_OPTIMIZED=1`, `CONFIG_DSP_MAX_FFT_SIZE=4096` (local SDK configuration, not a CYD runtime measurement) |
| Current upstream checked for comparison | [`3c8ac0fdfec83740b783e200862c8d0c056de0ad`](https://github.com/espressif/esp-dsp/tree/3c8ac0fdfec83740b783e200862c8d0c056de0ad), HEAD; distinct from tag `v1.8.2` at `7a0f3edf86dd530f7a7f42a4b54eb04a0cd57384` |

ESP-DSP calls the classic ESP32 assembler implementation suffix `_ae32` and the
ESP32-S3 suffix `_aes3`; the two are different target implementations. The
recommendations below use only the classic `_ae32` path. They do not assume S3
vector instructions. See Espressif’s [implementation naming documentation](https://docs.espressif.com/projects/esp-dsp/en/latest/esp32/esp-dsp-library.html).

The archive appears as a linker input in the lab firmware map. This does not
establish that any ESP-DSP routine is retained or called by the current lab.
The review did not add a dependency or change the qualified kernels. Do not mix
the 2024 archive with headers from current ESP-DSP: upstream FIR structures and
APIs have changed since then. The exact bundled headers and library must be used
together if a later experiment links this SDK copy.

## Match to the current kernels

| Current lab workload | ESP-DSP candidate | Assessment |
|---|---|---|
| Plasma/interference: table-driven `renderLutQ15` and `renderInterference` | `dsps_cplx_gen_ae32` for a one-dimensional sine/cosine row or oscillator | Bounded exploratory candidate. It emits interleaved cosine/sine samples from a LUT. The classic assembly uses floating-point phase to choose a LUT index and does not interpolate between entries; it does not return the advanced phase to the state object. Compared with `oscillatorQ15`, which linearly interpolates a Q15 table, this changes output precision/quality and doubles the output channels. Use a caller-provided LUT, keep setup outside the timed interval, and carry phase explicitly between calls. It is not a drop-in replacement for either current 2D field renderer. [Pinned assembly](https://raw.githubusercontent.com/espressif/esp-dsp/9b4a8b42b98f2f7cd614e47bb4d159acbe500bee/modules/support/cplx_gen/dsps_cplx_gen.S) · [initializer](https://github.com/espressif/esp-dsp/blob/9b4a8b42b98f2f7cd614e47bb4d159acbe500bee/modules/support/cplx_gen/dsps_cplx_gen_init.c) |
| Feedback: byte-valued 5-point cross stencil `4*center + left + right + up + down`, shift, decay and sparse excitation | `dsps_fird_s16_ae32` as a separate row-filter or blur experiment | A possible *new* visual effect, not a matched implementation of `feedbackFastStep`. The bundled public S16 FIR is the decimating `dsps_fird_s16` API configured with decimation 1; `dsps_fir_s16_ae32` is not a public non-decimating entry point. A centered horizontal pass needs halos and carefully controlled fixed-point scaling; vertical terms, integer truncation, decay and sparse excitation remain separate. Conversion from bytes to S16, workspace traffic, boundary handling and setup can erase the kernel gain. The bundled assembly also does not persist its position fields like the ANSI implementation; do not stream chunks as if state carries across calls without an oracle. Coefficients and delay storage require aligned/padded buffers. If tested, use a whole row per call, compare against a scalar oracle, and measure setup-inclusive and steady-state cost separately. [Pinned S16 FIR source](https://github.com/espressif/esp-dsp/blob/9b4a8b42b98f2f7cd614e47bb4d159acbe500bee/modules/fir/fixed/dsps_fird_s16_ae32.S) · [initializer](https://github.com/espressif/esp-dsp/blob/9b4a8b42b98f2f7cd614e47bb4d159acbe500bee/modules/fir/fixed/dsps_fird_init_s16.c) |
| Feedback stencil reduction | `dsps_dotprod_s16_ae32` | It is a dot product that returns a scalar reduction, not a per-pixel convolution/output vector. Gathering five taps for every pixel and calling it once per pixel is unlikely to beat the current rolling byte loop. It may be useful for a deliberately reduced scalar statistic, but that is not a current renderer bottleneck. |
| Cellular automaton | None identified | `lifeBitsStep` is already bit-sliced with 32 cells processed in parallel using integer bit planes. ESP-DSP MAC/FIR arithmetic does not replace this Boolean stencil; retain the native packed kernel. |
| RGB565 interpolation/blending and palette expansion | `dsps_mul_s16_ae32`, `dsps_mulc_s16_ae32` | Not a direct match: RGB565 channels are packed, and unpacking/temporary arrays add work. The lab’s packed blend is exact against its reference for all 4-bit weights. More importantly, the bundled `dsps_mul_s16_ae32` has a static correctness issue described below and should be excluded from experiments until fixed and requalified. |

ESP-DSP’s image-domain dot-product APIs do not provide a classic fast path in
the inspected source: the current API lists ANSI implementations and S3
`_aes3` versions, but no `_ae32` image dot-product symbol. Upstream added 2D
convolution in 1.4.14, after this SDK’s 1.4.11-derived bundle; current upstream
still lists `dspi_conv_f32_ansi.c`, not a classic assembly implementation.
Therefore neither function is a route to a classic-ESP32 vectorized image
convolution. See the [pinned change log](https://github.com/espressif/esp-dsp/blob/3c8ac0fdfec83740b783e200862c8d0c056de0ad/CHANGELOG.md), [current source list](https://github.com/espressif/esp-dsp/blob/3c8ac0fdfec83740b783e200862c8d0c056de0ad/CMakeLists.txt), and [API reference](https://docs.espressif.com/projects/esp-dsp/en/latest/esp32/esp-dsp-apis.html).

## Static correctness finding: `dsps_mul_s16_ae32`

The API and ANSI reference implement elementwise multiplication, but both the
installed bundled assembly and current upstream classic assembly compute a sum
for the first output. The assembly preloads element zero, uses `add` before the
loop, then advances and preloads the next input pair before storing the previous
result. The later outputs use `mull`. This is visible in the [bundled source at
9b4a8b4](https://github.com/espressif/esp-dsp/blob/9b4a8b42b98f2f7cd614e47bb4d159acbe500bee/modules/math/mul/fixed/dsps_mul_s16_ae32.S),
the [current upstream copy at 3c8ac0f](https://github.com/espressif/esp-dsp/blob/3c8ac0fdfec83740b783e200862c8d0c056de0ad/modules/math/mul/fixed/dsps_mul_s16_ae32.S), and the [ANSI reference](https://github.com/espressif/esp-dsp/blob/9b4a8b42b98f2f7cd614e47bb4d159acbe500bee/modules/math/mul/fixed/dsps_mul_s16_ansi.c).

For `len=2`, unit strides, and `shift=0`, a manual trace with padded inputs
`a={2,4,0}`, `b={3,5,0}` predicts assembly output `{5,20}` while the ANSI
reference yields `{6,20}`. The loop also reads the next input pair on its last
iteration; exact-length arrays therefore need extra readable padding to avoid
that access. This conclusion was independently checked against the installed
`libespressif__esp-dsp.a` with the bundled Xtensa `nm` and `objdump` tools. It is
a source/disassembly control-flow analysis and a manual scalar trace, **not** a
call to the function and not a physical CYD test. No timing or graphic-output
claim is made from it. Do not use this function in a color/kernel A/B until the
implementation is corrected and an explicit first-sample, last-sample, nonzero,
negative-value, stride and padded-buffer oracle passes on the exact bundled
archive.

## What the published speed figures do and do not show

Espressif’s current [ESP32 benchmark table](https://docs.espressif.com/projects/esp-dsp/en/latest/esp32/esp-dsp-benchmarks.html)
reports 437 cycles for classic-ESP32 O2 `dsps_dotprod_s16` with 256 elements,
versus 3,635 cycles for its ANSI Xtensa implementation; for float dot product
it reports 1,047 versus 1,311 cycles. These are library microbenchmarks, not
complete frames, not measurements on this CYD, and not evidence that a scalar
dot product maps to the current output kernels. They do justify a small,
isolated test if its operation and numeric format truly match.

## Bounded experiments after the current qualification run

1. **Oscillator generator:** compare `oscillatorQ15` with
   `dsps_cplx_gen_ae32` using an explicitly supplied table. Test lengths 128,
   256 and 512; report setup cost separately; compare cycle/time distribution,
   max absolute error, RMSE, output checksum and a rendered one-dimensional
   interference/plasma row. Preserve an ANSI reference and explicitly label
   the nearest-LUT versus interpolated result difference.
2. **New blur kernel, separate from existing feedback:** use one small S16 FIR
   workload at 160x120 with decimation 1 and a 3- or 5-tap kernel. Keep a
   straightforward scalar oracle, define toroidal or halo boundaries, and
   check all output rows before timing. Report conversion and workspace cost,
   coefficient/delay setup, kernel-only time, complete-field time and a
   representative display. Do not claim it accelerates the existing
   feedback stencil unless it reproduces the same output and wins end to end.
3. **Keep candidates out of normal rendering** until the numeric oracle passes
   and a full displayed frame improves. Measure both an isolated kernel and
   full-frame cadence because the 40 MHz LCD transfer can hide CPU-only gains.

For any future S16 or float work arrays, request internal byte-addressable RAM
with the same explicit heap-capability discipline as current code (for example
`MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT`), then verify the returned allocation
and alignment. Do not assume `MALLOC_CAP_32BIT` alone means suitable DRAM for
float access or DMA. Keep LCD DMA buffers on their existing DMA-capable path.

## Results ledger

| Item | Status |
|---|---|
| Upstream `_ae32` versus `_aes3` naming | Documented by Espressif; source links above |
| ESP-DSP cycles in this note | Upstream-published microbenchmark only |
| Local classic archive/revision and `dsps_mul_s16_ae32` disassembly | Read-only local static inspection; no hardware timing |
| Manual `{5,20}` versus `{6,20}` multiply trace | Static trace only; not an execution on ESP32 |
| `dsps_cplx_gen` versus `oscillatorQ15` on CYD | **NOT RUN** |
| S16 FIR visual kernel A/B on CYD | **NOT RUN** |
| ESP-DSP full-frame timing or renderer recommendation | **NOT RUN** |
