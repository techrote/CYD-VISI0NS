# Optional caustics and marble approximations

These are separate experimental APIs. The high-quality renderer remains the
reference; this folder does not change it or the firmware. All output is native
320x240 RGB565, with no scaling or overlays. Visual acceptance is pending
review, and no physical FPS result is claimed.

## Candidate equations

- **Two-wave caustics** keeps the two warped carriers and their product-based
  convergence, but removes the third coupled sine field. It retains broad
  crossing lobes and the original palette/control mapping.
- **No-cloud marble** keeps the warped fiber ribbon and fine grain, but omits
  the cloud-feedback wave. Its base index offset is raised to retain a similar
  palette brightness range.

Both use the same 256-entry sine and RGB565 palette tables, frame-phase rules,
strength mapping, hue rotation, and RGB565 output. They introduce no new
quantization, lower temporal rate, or palette banding mechanism. Their motion
phase increments match the reference. The approximations deliberately remove
one pixel-driven sine fetch per pixel in the respective equation (with the
row-invariant sine work still hoisted once per row); that is a source-level
operation count, not an instruction-cycle or FPS estimate.

## Integration shape

If a later physical A/B accepts these images, add `src/approx_candidates.cpp`
to the target build, include `src/approx_candidates.h`, and call
`shader_caustics_approx::renderRect(effect, controls, frame, x, y, width,
height, dst)` for either supported effect. It uses the same controls and
caller-owned RGB565 rectangle contract as the baseline. Keep the baseline API
available for the reference and other renderer choices; this isolated pack
does not change application dispatch.

## Host verification and previews

Run from this directory:

```powershell
python tools/approx_check.py --compiler 'C:\Program Files\LLVM\bin\clang++.exe'
python tools/build_xtensa.py
```

The C++ harness stitches 16-row strips and emits full frames plus the
nonzero-origin `(23,29) 73x41` ROI for all 32 existing control vectors. The
Python oracle checks C++ byte equality. It also writes four native temporal
samples at frames 0, 4, 8, and 12, both individually and as unlabeled comparison
panels: left column is the original, right column is the approximation, top to
bottom follows increasing frame. `results/approx-check.json` records RGB
channel error from the baseline and temporal frame hashes. The samples are
distinct, and the formulas keep the original 256-entry sine and output palette,
so no additional band quantization or phase step was introduced. These checks
describe output differences and sampled motion; they do not decide whether the
visual quality is acceptable.

### Preview notes

The side-by-side panels use native-sized 320x240 crops in each column, with
reference on the left and approximation on the right. In frame 0 the two-wave
caustic keeps its smooth bright convergence around dark lobes, but the pattern
is more regular and lattice-like than the reference. The no-cloud marble keeps
continuous flowing ribbons and grain, with less broad cloudy variation. These
are materially different looks; review the images before selecting either.

The measured mean absolute RGB channel error at the default controls was 35.4
of 255 for two-wave caustics and 37.3 for no-cloud marble; 96.6% and 97.5% of
RGB565 pixels changed, respectively. The four time samples were all distinct.
For frames 0→4, 4→8, and 8→12, changed pixel counts were 73,947 / 74,397 /
73,677 for two-wave versus 74,425 / 74,638 / 74,437 for the baseline; marble
was 75,815 / 75,812 / 75,780 versus 75,857 / 75,863 / 75,849. This shows
similar motion extent at these samples, not perceptual smoothness or absence of
all flicker.

### Host timing only

`tools/host_benchmark.py` rendered 80 full 320x240 frames per sample, five
samples each, using Windows 11 and Clang 23.1.4 on the reported AMD64 CPU. The
medians in milliseconds per frame were:

| Effect | Baseline | Palette map | Row hoisted | Row + map | Approximation |
|---|---:|---:|---:|---:|---:|
| Pool caustics | 0.5512 | 0.4734 | 0.5483 | 0.4239 | 0.3113 |
| Turbulent marble | 0.3776 | 0.3233 | 0.3885 | 0.3130 | 0.2724 |

The host approximation ran 43.5% faster for caustics and 27.9% faster for
marble in this compute-only desktop test. Row-hoisting alone did not help on
this compiler/CPU. These times do not predict ESP32 LX6 speed or FPS and exclude
the LCD, DMA, and firmware scheduling.

The compile-only Xtensa receipts record `.text` at 802 bytes for the
approximation versus 894 bytes at O2 and 858 bytes at O3 for the baseline. The
approximate renderer uses three sine-table reads per pixel plus one y-driven
read per row for caustics, and four reads per pixel plus one y-driven read per
row for marble. Baseline source counts are five and six reads per pixel,
respectively. This implies roughly 40% fewer caustic and 33% fewer marble sine
loads at full-frame size; it is an operation-count estimate, not an LX6 timing
measurement.

The Xtensa O2/O3 receipts are compile-only. Physical performance and appearance
remain unqualified until installed and reviewed on the CYD.
