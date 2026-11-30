# Moiré mapping and bitplane shaders — host investigation

**Status:** exploratory host model only. No Moiré-specific firmware, COM28 run, LCD test, camera capture, or optical/temporal qualification has been performed.

The phrase **“Moiré mapping”** and the hypothesis to test came from the user: combine binary spatial fields so their interactions can produce apparent continuous or higher-frequency structure. This report treats it as a working idea, not an established rendering method or a claim of novelty. Binary mixing, harmonic generation, sampling aliases, and optical Moiré are familiar phenomena; literature novelty was not assessed.

“Bitplane shader” describes the current lab mechanism: LSB-first 1-bit planes select an *ordered* sequence of RGB565 operations (invert, floor-half, tint, green XOR, repeating). The planes are not independent alpha channels. Moiré synthesis would be a new way to generate their spatial patterns; the existing shader operations remain the fixed consumer.

## Round 1 — sampled model

Represent a thresholded carrier as `M(x,y)=1[cos(2π(kx·x + ky·y + φ)) > 0]`, with strict ties false. A Boolean operation between carriers can contain sum and difference spatial frequencies. In the sampled 320×240 grid, frequencies that differ by integer cycles per pixel produce identical samples; any predicted continuous detail is therefore ambiguous once it aliases onto the same raster.

The control pair is `A=(0.50,0)` and `B=(0.49,0.01)` cycles/pixel. The vector difference `B−A=(-0.01,+0.01)` has magnitude `0.014142` cycles/pixel and theoretical period `70.71` pixels along its normal. Since A is exactly horizontal Nyquist, its integer samples are `(-1)^x`. With the explicit rational threshold rule, XOR cancels that Nyquist carrier and produces a **binary baseband envelope**. This special case is not a smooth coverage field.

`B'=(0.51,-0.01)` with phase `-φ` has argument `100x−argument(B)` in hundredth-cycle units. Cosine reflection and the symmetric zero-tie rule make B and B' byte-for-byte identical on the integer raster. The alias is a direct reminder that an image alone cannot establish which continuous carrier generated it.

## Round 2 — deterministic native examples

The C++ host generator uses the current lab's `applyMaskPlanesReference` and `applyMaskPlanesFast` against a fixed RGB565 gradient. At phase offsets `0,1,2,4,8,16,25,50` hundredths of a cycle:

- B and B' had **zero differing pixels** in every case.
- Reference and fast four-plane ordered RGB565 results matched exactly at all eight phases.
- The strict threshold is rational integer arithmetic: phase modulo 100, positive for `[0,25)` or `(75,100)`, with both quarter-cycle zero crossings false. No RNG is used; no seed is applicable.
- AND/XOR/OR and A-not-B planes, analog cosine sum/product previews, the current four-operation mask result and the phase sequence are saved under [the generated host evidence](moire/generated/overview.png). The native checks and complete hashes are in [analysis.json](moire/generated/analysis.json).

For the control pair, the windowed 2D FFT's strongest low-band bin is `(0.009375,-0.008333)` cycles/pixel, wavelength `79.72` pixels. The theoretical vector is `(-0.01,+0.01)`, `70.71` pixels; the finite 320×240 FFT bins cannot land exactly on it. XOR low-band peak amplitude is `0.559` (Hann-window normalized), but the peak holds only `14.7%` of selected low-band power, so it is not a single clean sinusoid. AND and OR retain the strong sampled Nyquist carrier (peak amplitude `0.490` and `0.510`) along with lower-frequency structure. The observed XOR high-band peak near `(0.15,-0.15)` is much smaller (`0.039`), illustrating that operation and phase determine which components survive.

An independent review caught a modeling boundary: the phase-averaged XOR coverage of two 50%-duty square waves is triangular over a **full cycle** of phase difference. In cycle units, `coverage=2·min(z,1−z)`, `z=phaseDifference mod 1`; a half-cycle shift complements the mask and gives coverage 1. This is distinct from the exact-Nyquist digital demodulation above.

For that continuous-area estimate, a second pair was modeled below Nyquist: A=`(0.40,0)`, B=`(0.39,0.01)`. Integer-rational sampled XOR block means (16×16 pixels) differ from the block-averaged analytic triangle by MAE `0.0252`. An independent deterministic continuous square-wave evaluation at 8× samples/axis differs from that triangle by `0.00557`; sampled versus supersampled block means differ by `0.02956`. This supports the triangle as a useful local-area approximation for this chosen sub-Nyquist pair and block scale. It does **not** imply that an ILI9341 pixel performs this integration; the physical display has not been optically measured.

The `0.50/0.49` shader sequence changes by `2.0%` of RGB565 pixels for the smallest 0.01-cycle phase step and by `49.9%` between phase 0 and 0.5 cycle. The host GIF uses 240 ms/frame. These are numerical image differences, not panel flicker, tear, persistence, or motion-stability results.

## Round 3 — independent critique and revision

The independent reviewer confirmed the exact Nyquist demodulation and lattice alias, and flagged the need to separate that binary raster result from continuous carrier averaging. The analysis now keeps those two cases separate and reports exact phase/tie choices, full 2D frequency vectors, finite-window FFT bins, a supersampled host reference and temporal pixel differences.

The useful interpretation is **synthesized pattern**, not recovered information. Nonlinear Boolean composition can expose difference bands, retain carriers, and create odd harmonics; raster sampling folds those components modulo the pixel lattice. Multiple scales might make high-frequency structure or apparent continuous coverage, but no new independent detail is created beyond the sampled output. A later inverse-mapping experiment could choose carrier vectors whose sum or difference matches a desired effect frequency, then precompute row starts, phases, or a small basis of packed planes. That remains a hypothesis to test against direct procedural fields.

## CYD constraints and measured cost context

The connected lab target is an identified classic ESP32-D0WD-V3 driving a 320×240 RGB565 ILI9341 over 40 MHz SPI at the normal 240 MHz CPU setting. The ESP32 datasheet describes the classic part as one or two Xtensa LX6 cores with a 32-bit multiplier, divider and 40-bit MAC; no S3-only SIMD assumption is involved. The [ILI9341 controller datasheet](https://robu-prod-media.s3.ap-south-1.amazonaws.com/uploads/2018/02/ILI9341_v1.11.pdf#page=25) specifies 240RGB×320 GRAM, but that does not settle optical aperture or scanout behavior.

The campaign's measured O3 mask report provides a cost envelope for the existing bitplane path, not a timing claim for this new frequency generator:

| Existing operation | Measured result | Evidence |
| --- | ---: | --- |
| Full 1bpp plane | 9,600 B | `evidence/core-control-mask-report/report.md` |
| Fill 1/2/4/8 planes | 94/185/362/762 µs median | same |
| Fast apply, 8 rows, 1/2/4/8 layers | 345/493/906/1,646 µs median | same |
| Pipelined full-frame MFC, 1/2/4/8 layers | 20.738/25.430/38.327/61.353 ms median | same |
| Pipelined full-frame completion interval, 1/2/4/8 layers | 33/33/41/64 ms mean | same; scheduler quantization and present interval included |

The mask report's MFC/interval spans are not CPU occupancy or optical scanout. A candidate Moiré scene should start with two packed planes (19.2 KB), then compare a precombined plane or a few ordered planes against the fixed shader operations. A full 8-plane field costs 76.8 KB before buffers. Current data shows that plane fill is small relative to eight-layer apply; precomputing a carrier may save generation but does not remove per-pixel operation cost. The target also has limited SRAM and no PSRAM in this campaign; verify allocation and largest free block at runtime before considering any extra planes or lookup tables.

The current controller's GRAM readback checks establish RGB565 values in display memory, not what a viewer sees while the panel scans, how its pixel aperture integrates alternating patterns, or whether a phase-stepped effect shimmers. Static owner review and camera-based optical review would be separate qualification steps.

## Next experiments — bounded and not run

1. **Offline parameter sweep:** generate exact rational carrier frequencies, orientations, phases, threshold ties, and AND/XOR/OR/A-not-B outputs. Report full 2D low- and high-band spectra, peak vectors, aliased harmonics, occupancy, local contrast, unique output colors and temporal frame correlation. Include the exact Nyquist demodulation and sub-Nyquist area-coverage control.
2. **Multiscale synthesis:** test two or three binary planes at different scales and ordered operation choices, then a small 4–8-plane basis only if the smaller case is visually useful. Compare to direct scalar fields and analog products; no recovered-resolution claim. Explore a bounded inverse map from a desired FX spatial vector to carrier sum/difference vectors, with precomputed phase/row increments. Count setup, mask-generation, memory and apply costs separately.
3. **Host-to-target gate:** keep every target case NOT RUN until a stable offline example has an agreed visual purpose. Then run a matched O3/ROWS8 A/B using the existing MASKCHECK, frame hash, fresh boot and exact source identity. Start with two masks or one combined mask, avoid changing clock or bus configuration, and ask the owner to review the live display. GRAM readback alone cannot qualify visual moiré behavior.

## Reproduction and provenance

Tested from base repository commit `6fcfcf1470aae4e7e2391f145627c8aab01de56e` on Windows 11, using LLVM clang 23.1.4 (MSVC target), Python 3.12.10, NumPy 2.5.5 and Pillow 13.0.0. The native model was compiled with `-std=c++17 -O2 -Wall -Wextra -Werror`; `analysis.json` records source/output SHA256 values, environment, phase/tie rules, spectral metrics and the no-seed declaration.

From `experiments/physical-envelope-001`:

```powershell
& 'C:\Program Files\LLVM\bin\clang++.exe' -std=c++17 -O2 -Wall -Wextra -Werror `
  research\moire\generate_moire.cpp src\mask_kernels.cpp `
  -o "$env:TEMP\visions-moire.exe"
& "$env:TEMP\visions-moire.exe" research\moire\generated
& 'C:\cyd-diviner\.venv\Scripts\python.exe' `
  research\moire\analyze_moire.py research\moire\generated
```

The generated files are reproducible host evidence, not display recordings. The native tests pass alias equality and reference/fast RGB565 equality for all eight phases. No target performance or visual validation is claimed.

### Sources

- [Espressif ESP32 datasheet](https://documentation.espressif.com/esp32_datasheet_en.html) — classic LX6 and memory/peripheral limits.
- [ILI9341 controller datasheet](https://robu-prod-media.s3.ap-south-1.amazonaws.com/uploads/2018/02/ILI9341_v1.11.pdf#page=25) — controller resolution and GRAM context.
- Local measured mask evidence: `evidence/core-control-mask-report/report.md`; captured target identity and firmware provenance are in its `captures.json` and the campaign manifest.
