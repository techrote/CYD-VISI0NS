# Packed 1-bit modifier and mask frames

The mask extension applies one or more animated 1-bpp planes to the full-color
Plasma field. It compares an independent scalar reference with a block-of-eight
portable fast path, then writes the result through the existing RGB565 DMA
tiles. It adds no audio, networking or display framework dependencies.

## Format and API

The display is 320 × 240. Each mask plane is a packed **9,600-byte** bitmap,
LSB-first within each byte, with a 40-byte row stride. For each pixel, a set bit
applies that layer's modifier. Layers run in order and are not combined into a
single alpha value. The operation is selected by `layer % 4`:

| Layer operation | RGB565 result |
| --- | --- |
| 0 | Invert all bits: `pixel ^ 0xffff` |
| 1 | Floor each channel to half intensity. The fast path uses `(pixel & 0xf7de) >> 1`. |
| 2 | Floor-rounded 50% blend with that layer's fixed RGB565 tint. Active tint layers 2 and 6 use blue and white. |
| 3 | XOR the full green channel mask: `pixel ^ 0x07e0` |

Additional layers repeat this operation order; each new operation uses the
already modified pixel. The complete tint table and buffer contracts are in
[`src/mask_kernels.h`](src/mask_kernels.h). `fillMaskPlanes()` writes complete
planes using explicit little-endian 32-bit periodic patterns. The moving
patterns include broad and narrow diagonals, checker blocks and mixed-frequency
interference; generation uses integer rotations and row/frame phase only. It
does not allocate memory or use trigonometry.

`applyMaskPlanesReference()` extracts individual LSB-first bits and blends
channels independently. `applyMaskPlanesFast()` reads unaligned-safe byte
windows in blocks of eight pixels and skips a block when all active masks are
zero. Both support 1, 2, 4 or 8 planes, arbitrary bit offsets/crops, zero-pixel
no-ops and exact in-place `dst == base` operation. Partial buffer overlap is not
supported.

This is a binary modifier over a full RGB565 image, not a low-bit color or
multi-level alpha format. An unset mask bit leaves the base pixel unchanged;
a set bit applies the layer's ordered operation, potentially changing the
entire pixel or selected RGB565 channels. This keeps the base's full color
precision outside modified locations, while the activation at each layer is
only on/off. The composite lab's ARGB1555, RGB222 and RGBA2222 cases instead
carry quantized source colors and binary, half, or multi-level coverage; their
color and coverage quality tradeoffs are distinct from these 1-bpp modifiers.

## Storage and concurrency

Only the active mask count is allocated for a mask command. Active plane payload
is 9,600 / 19,200 / 38,400 / 76,800 bytes for 1 / 2 / 4 / 8 layers; allocation
headers are additional. Planes use internal byte-addressable memory and are
released when the command finishes. The two 16-row RGB565 DMA tiles remain
reserved at 20,480 bytes for every row setting. Mask rendering reuses those
tiles; firmware does not allocate a full RGB565 frame.

MODE 2 applies each optimized wire-order tile on one core. MODE 3 dispatches
half-row render-and-mask tasks to the worker core and submits the matching
wire-order tile. MODE 5's background task is for the original cellular/feedback
state update and is parked during mask rendering. Keep foreground, worker and
LCD timer spans separate; elapsed spans overlap and do not report CPU occupancy.

## Current O3 MODE 2 control and pooled MODE 3 results

Both modes ran the same mask-augmented O3 image (`6fcfcf1`, source digest
`d136fa…` in the build manifest), with `ROWS 8`. MODE 2 is one complete
fresh-boot control capture; MODE 3 pools two complete fresh boots. Each table
entry has 120 samples for MODE 2 and 240 for MODE 3. The unequal boot counts
make this a useful first cross-mode comparison, but a repeated MODE 2 capture
would strengthen the comparison. See the [MODE 2 control
report](evidence/core-control-mask-report/report.md) and [two-boot MODE 3
report](evidence/core-dual-mask-report/report.md).

The table shows the fast path with pipelined presentation. `MFC` is the elapsed
foreground compute span for the frame and includes full-plane generation;
`MFU` is the generation subspan already included in `MFC` and `MFR`. `MFW`
covers submission plus explicit DMA waits. `MFI` is the software completion
interval including yield. These are elapsed boundaries around work that can
overlap between cores; the elapsed compute span does not separate coordinator
and worker cycles. The spans are not additive CPU time, bus occupancy, or
optical refresh. FPS is 1,000,000 divided by mean `MFI`.

| Layers | MODE 2 MFC median, µs | MODE 2 mean MFI, µs | MODE 2 FPS | MODE 3 MFC median, µs | MODE 3 mean MFI, µs | MODE 3 FPS |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 20,738 | 33,000.000 | 30.303 | 10,907 | 32,999.792 | 30.303 |
| 2 | 25,430 | 32,999.992 | 30.303 | 13,643 | 32,999.996 | 30.303 |
| 4 | 38,327 | 41,000.017 | 24.390 | 20,487 | 32,999.992 | 30.303 |
| 8 | 61,343 | 64,000.000 | 15.625 | 32,417 | 34,999.887 | 28.572 |

The two MODE 3 boots reproduce the measured frame cadence for 1, 2 and 4
layers, and are close at 8 layers. The largest workload drops from a 64 ms mean
interval in the single MODE 2 capture to about 35 ms pooled in MODE 3. This is
evidence for a useful worker split on the heavier mask counts, with the
single-control limitation above. It does not establish processor utilization.
Full-screen RGB565 payload alone has a 30.72 ms ideal transfer-time floor at
40 MHz; measured intervals do not show actual bus occupancy or an optical
refresh measurement. The `MFU` generation subspan is 94 / 185 / 362 / 762 µs
for 1 / 2 / 4 / 8 planes in both cohorts, much smaller than the corresponding
frame compute spans. The separate bounded MASKSTRESS run is complete and
recorded below; finite sweeps alone do not establish sustained stability.

## Correctness, physical readback and timing

- Native `tools/mask_check.cpp` passes O2 and O3 ASan/UBSan runs. It checks
  pattern words, deterministic frame movement, hand-calculated operations,
  1/2/4/8-layer output, bit offsets 0–15, odd lengths/tails, aliasing, guards,
  and 307,200 full-frame output pixels against an independent channel oracle.
  Logs: [`native-mask-o2.log`](evidence/native-mask-o2.log) and
  [`native-mask-o3.log`](evidence/native-mask-o3.log).
- On-target `MASKCHECK` passed 1,536,000 logical pixels across 1/2/4/8 layers
  and five phases. It compares scalar, fast and wire/worker paths before DMA.
- Frame-17 native artifacts are in [`evidence/native-mask-preview.json`](evidence/native-mask-preview.json),
  with one RGB565LE image and PNG per active layer count. They use the same
  `initTables()` → Plasma `renderFast()` → `fillMaskPlanes()` → in-place
  `applyMaskPlanesReference()` sequence. They are host references, not panel
  readbacks, and their full-frame allocations are not a firmware memory budget.
- [`evidence/lcd-shots-core/README.md`](evidence/lcd-shots-core/README.md) and
  [`comparison.json`](evidence/lcd-shots-core/comparison.json) record 11 physical
  frame-17 LCD GRAM comparisons (seven composites and four mask counts): 844,800
  pixels total, zero byte-level RGB565 differences. GRAM readback is over the
  4 MHz display read path and UART hex output takes about 27 seconds per screen;
  it is not a camera or optical tearing measurement.

| Command / tag | Timing boundary |
| --- | --- |
| `MASKKERNELS` / `MGR` | Full-plane generation, one record for each active layer count. |
| `MASKKERNELS` / `MKR` | Application only over precomputed Plasma base and masks; reference/fast, 8/16-row tiles, three repetitions of 256 samples. |
| `MASKFRAMES` / `MFR` | Whole frame, including filling masks, tiled render/composition and LCD transfer. |
| `MASKFRAMES` / `MFC` | Compute span including the full-plane fill; `MFU` is the fill subspan and is already included. |
| `MASKFRAMES` / `MFW` | Submission plus explicit DMA waits. |
| `MASKFRAMES` / `MFI` | Inter-present interval including scheduler yield. It is not optical refresh. |

`MASKFRAMES` compares reference/fast output and wait-each/pipeline submission,
with 40 samples per case and three repetitions. Frame hashes cover the final
tile after DMA drain. The dual-core values above pool two complete, matching
MODE 3 boots; the MODE 2 values are one boot. Do not treat an incomplete
capture as data or infer a repeated control from the MODE 3 repeats.

## Capture and comparison tools

`tools/run_graphics.py` runs fresh-boot graphics cohorts and defaults to three
repetitions, MODE 3, ROWS 8 and both compositor/mask families. For example:

```powershell
python tools\run_graphics.py --profile O3 --prefix mask-m3-r3 --mode 3 --rows 8 --repetitions 3 --family masks
```

Every attempt gets its own evidence directory; the runner never flashes. Keep
O2/O3, source digest, mode and row count separate. `tools/mask_report.py` pools
only complete SHA-verified captures with matching identity/configuration and
exact sample/hash grids.

For full-screen LCD GRAM readback, `tools/screenshots.py take` accepts
`mask-1`, `mask-2`, `mask-4` and `mask-8`; the default frame is 17. It retains
the raw RGB565LE, PNG, row log, receipt and source/image provenance.
`tools/compare_screenshots.py` compares those files to the native mask previews
and builds the labelled gallery. These files classify controller GRAM bytes,
not a camera photograph or an optical display test.

## Sustained current-image check

MASKSTRESS240 completed 240.024743 seconds and 7120 frames:1/2/4/8 planes produced1818/1818/1817/1667 frames. Post SELFTEST/VERIFY/COMPCHECK/MASKCHECK and heap integrity pass. After releasing planes, internal8bit free returned to 248472 B and largest block remained110580 B. [Raw receipt](evidence/graphics-core-endurance/receipt.json). The last roughly 60second8-plane segment is about27.8 FPS, lower than the finite 28.572 FPS benchmark above; its longer phase sequence and complete stress loop are a distinct scope. The cause is unmeasured. Next-day phase/cadence A/B work should resolve that difference before a sustained FPS claim.
