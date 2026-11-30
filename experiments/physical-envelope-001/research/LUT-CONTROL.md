# LUT-CONTROL — repository comment snapshot

Source: https://github.com/techrote/CYD-VISI0NS/pull/10#issuecomment-7288694143

Posted: 2026-11-30T19:00:17Z; captured from PR conversation on 2026-11-30.
This is a historical snapshot; the live repository comment is authoritative.

## LUT-CONTROL — practical multiply work for FX and palettes

**Scope and provenance.** This is a read-only assessment; no firmware/source change or accelerator experiment was run. The earlier physical O2 kernel capture was on the identified ESP32-D0WD-V3 rev. 3 at 240 MHz, IDF 4.4.7: firmware SHA-256 `a8ddfc09e9c28c1314c43e7c1939f914b5ca86dcc690ceb50a29b9a5f0c8f80e`, source digest `f3d7ebbdafefc6ff1c31612ec625483adb671fd46c186c07bc7753d909e59f5a`, serial-capture SHA-256 `6a14cfda560d55e36e63df526236a4803fce3beb2e8ded725bcf087527a14d13`. It used three warmups and 768 timed samples per case. Later, same-source O2/O3 captures (`dfd7a90b…`; O2 image `53f00cb3…`, O3 image `7cc486fa…`) compared other renderer kernels; those do not isolate LUT-control math.

### What is available on this classic ESP32

The IDF 4.4.7 target configuration enables scalar `MULL`, `MUL16`, MAC16 and single-precision FP, while vector DSP options are absent ([pinned ESP32 core configuration](https://github.com/espressif/esp-idf/blob/v4.4.7/components/xtensa/esp32/include/xtensa/config/core-isa.h)). The compiler already emits `mull` for the `(b-a)*fraction` in this lab’s `oscillatorQ15`; it is an ordinary scalar CPU multiply, not a separate pixel engine. ESP-DSP’s classic `_ae32` signed-16 vector multiply and dot-product paths use MAC16 ([multiply-constant source, SDK-bundled revision 9b4a8b4](https://github.com/espressif/esp-dsp/blob/9b4a8b42b98f2f7cd614e47bb4d159acbe500bee/modules/math/mulc/fixed/dsps_mulc_s16_ae32.S), [dot-product source](https://github.com/espressif/esp-dsp/blob/9b4a8b42b98f2f7cd614e47bb4d159acbe500bee/modules/dotprod/fixed/dsps_dotprod_s16_ae32.S)). They are batch fixed-point APIs with packing, shift and tail constraints, not per-pixel accelerator calls. The multiply-constant assembly iterates in pairs; any candidate must handle odd tails explicitly and include API/setup cost.

### Where a small LUT is useful

The current Q15 plasma path already reduces each pixel to a table-derived palette index, then looks up one RGB565 color. O2 physical medians were:
- 320×16 Q15 plasma: **471 µs** versus **11,361 µs** for the three-`sinf` direct field. These expressions differ in precision and arithmetic, so this is evidence for table-driven generation, not a MULL-versus-FPU speed ratio.
- 512 oscillator samples: interpolated Q15 **41 µs** versus per-sample `sinf` **609 µs**; again, these are different algorithms/quality.
- 5,120-pixel palette expansion: direct 8-bit index lookup **171 µs** versus 4-bit palette interpolation **1,319 µs**. The smaller packed index did not pay for per-pixel interpolation.

For gain/bias, contrast, gamma-like curves or index remapping, build a 256-entry map when parameters change. Define `gain_q8` as unsigned Q8.8 in 0..1024 (0..4×), `bias` as signed integer in -255..255, and `mapped = clamp(((index * gain_q8 + 128) / 256) + bias, 0, 255)` for each index 0..255; the bounded intermediate fits signed 32-bit. This fixes nearest rounding before integer bias; each pixel then needs a map lookup plus the existing palette lookup. For a global palette crossfade, build 256 RGB565 entries once: per channel `floor(((16-a)*A + a*B)/16)`, with `a` clamped to 0..16. This matches the lab’s current blend contract while moving the multiply from every pixel to 256 palette entries. A 3×3 color transform is still bounded at 9 channel products × 256 entries per update, then one palette lookup per pixel. Double-buffer whichever table is published: an index map is 256 bytes, while an RGB565 palette is 512 bytes (two palettes use 1 KiB total); swap it at a frame boundary; count parameter conversion, buffer synchronization and table fill in update cost.

These are software-side LUTs. The ILI9341 still receives one RGB565 pixel per output pixel over SPI; palette processing does not remove the display transfer.

### Bounded follow-ups — **NOT RUN**

1. Compare per-pixel Q8.8 gain/bias and clamp against a 256-byte precomputed index map, using an identical integer oracle and varied parameter update rates (event-driven versus each frame). Include map-build, synchronization, render and full-frame times.
2. Compare direct per-pixel RGB565 palette blending against a 256-entry preblended palette. Preserve exact floor rounding and report table RAM, update time and end-to-end frame time. Only if per-pixel alpha varies widely, separately consider a 17×256 RGB565 lookup (8,704 bytes) and include that memory cost.
3. For batched Q15 tables only, compare ordinary C `MULL` against the installed `_ae32` routine at 256/512 entries, with odd-tail, negative-value, saturation and bit-exact tests before timing. Do not add an ESP-DSP dependency unless the whole table update wins.

Crypto peripherals are out of LUT-control scope. The AES-counter deterministic PRNG candidate is being bounded separately for effects that actually need pseudo-randomness.

