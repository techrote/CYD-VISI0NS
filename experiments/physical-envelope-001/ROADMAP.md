# CYD-VISI0NS physical graphics roadmap

**Window:** finish the current graphics qualification by approximately 21:00
UTC on 2026-11-30, then pause for owner review. **Board:** the dedicated COM28 classic ESP32
CYD. **Branch:** `lab/visions-physical-envelope-001`. This lab stays independent
of VISIONS-FOUNDATION-001.

## Installed checkpoint

The current source is commit `6fcfcf1470aae4e7e2391f145627c8aab01de56e`, with
campaign source digest `d136faace0b60c40c7de20b3c447ae7ef69446bde3f3b8c358dac4abe252ed0d`.
The installed O3 image is 453,488 bytes, SHA-256
`defa46cb7a1e567a10c057b9b23b79f0ee683f451e1adf880e699b713300bcdd`, MD5
`b228bfee0fa8b5eb89b94a55cf97f9d1`; reported static RAM is 25,264 bytes.
The O2/O3 image and per-source hashes are in
[`evidence/build-manifest.json`](evidence/build-manifest.json). O3 applies to
the application sources; Arduino/IDF and LovyanGFX retain their configured
optimization. The PlatformIO RAM figure is retained in
[`evidence/build-graphics-core-masks.log`](evidence/build-graphics-core-masks.log).

The identified board is an ESP32-D0WD-V3, revision 3, two cores at 240 MHz,
4 MiB flash, no initialized PSRAM, ILI9341 at landscape rotation 5, SPI2 at
40 MHz write / 4 MHz read. No overclocking was used.

Seven procedural RGB565 composite scenes and one-, two-, four- and eight-plane
packed 1bpp modifiers are implemented. The latest complete O3 MODE 2 / ROWS 8
control capture is
[`core-control-o3-m2-rows8-r0`](evidence/core-control-o3-m2-rows8-r0/receipt.json),
with machine-readable reports in
[`core-control-composite-report`](evidence/core-control-composite-report/report.md)
and [`core-control-mask-report`](evidence/core-control-mask-report/report.md).
It passes `SELFTEST`, `VERIFY`, pre/post `COMPCHECK` and pre/post `MASKCHECK`.
The separate current-source MODE 3 / ROWS 8 smoke capture
[`graphics-core-smoke-o3`](evidence/graphics-core-smoke-o3/receipt.json)
passes the same logical compositor and mask checks while using the actual
split fast-wire worker path. The two fresh MODE3/ROWS8 both-family boots are complete, with240 samples per frame case in the pooled dual reports and exact cross-boot output-hash agreement. They establish a bounded two-boot comparison, not three-boot or long-term repeatability.

Eleven full 320 × 240 LCD-GRAM snapshots—seven composite scenes and four mask
layer counts—match their native RGB565 references at frame 17: 844,800 pixels,
zero differences. The raw reads and comparison are in
[`lcd-shots-core`](evidence/lcd-shots-core/README.md). These are controller
GRAM readbacks through SPI, not camera photographs, optical scanout or tearing
measurements. The owner has visually accepted one static feedback reference;
full-cycle visual acceptance is still open.

## Measured envelope so far

One complete current-source MODE 2 / ROWS 8 fresh-boot capture gives a bounded
control for the completed split-worker repeats. The following are its packed-wire
pipeline values; `CFR`/`CFC` are medians and `CFI` is the mean completion
interval from 120 samples. It is one boot, not a pooled result.

| Scene | CFR, µs | CFC, µs | Mean CFI, µs | Mean-interval FPS |
| --- | ---: | ---: | ---: | ---: |
| dual-field | 43,305 | 42,017 | 44,357 | 22.544 |
| layered-four-layer | 75,374 | 74,081 | 76,553 | 13.063 |

At 40 MHz one full 153,600-byte RGB565 frame has a 30.72 ms payload-only lower
bound (32.55 FPS). The four-layer and dual-field complete generation spans are
well above that bound, so they remain compute-heavy. The old four-scene
workloads reaching roughly 31 FPS do not describe these seven scenes. `CFC` is
a wall-time span, not CPU cycle accounting; `CFI` includes scheduling/yield and
is not optical refresh.

The corrected packed-format results show a 16-row scalar/packed median of
881/870 µs for RGB222 half alpha and 1,223/1,223 µs for four-level RGBA2222.
Packed arithmetic is not uniformly faster. In the mask control, eight 9,600 B
planes reserve 76,800 B and leave a measured 110,580 B largest internal 8-bit
block; eight-layer fast-wire pipeline mean interval is 64 ms (15.625 FPS),
while four layers are 41 ms (24.390 FPS). See the two reports for all layer,
tile, wait and repetition data.

Current `ROWS 8` changes transfer tile size but still holds two 16-row DMA
buffers (20,480 B). A future true 8-row allocation could release 10,240 B, but
that candidate has not been implemented or measured. Do not report this as a
current saving.

## Completed closeout

| Order | Work | Acceptance | Status |
| --- | --- | --- | --- |
| 1 | Finish the active O3 MODE 3 / ROWS 8 both-family `r1` capture. The matching `r0` capture is complete. | Require both receipts to complete, raw SHA-256 to verify, image/source/identity/mode/rows/worker policy to match, and all record grids and paired hashes to pass. Keep each receipt and raw stream intact. | Both receipts complete; pre/post checks and raw SHA verified. |
| 2 | Pool the two matched fresh MODE 3 captures after `r1`, using `tools/composite_report.py` and `tools/mask_report.py`. | Compare their same-image results with the MODE 2 control; keep MODE 2 and MODE 3 as separate groups. Describe the result as a two-boot matched comparison, not a broader stability guarantee. | Complete: core-dual-composite-report and core-dual-mask-report,240 completion samples/case; cross-boot output hashes agree. |
| 3 | Run the scheduled current-image stress after the pair: `COMPSTRESS 840`, then `MASKSTRESS 240`, followed by the scheduled postchecks. | Preserve complete raw receipt, pre/post `SELFTEST`, `VERIFY`, `COMPCHECK`, `MASKCHECK`, `MEM`, heap integrity, scene/layer totals and stress stop state. Stop on a reset, mismatch, incomplete block or declining allocation health. | Complete:24693 composite frames/840s and7120 mask frames/240s; all postchecks pass, released heap248472B and largest110580B. |
| 4 | Rebuild reports and the final audit only from complete SHA-verified captures; update the manifest only if source/image changes. | Keep O2/O3, MODE 2/3, rows and firmware digests separate. Preserve failed attempts. | Complete: final fresh-boot SCENES + STRESS240/7499frames and postchecks pass; offline replay/audit verifies62 captures against11 images. |
| 5 | Hand over the evidence, recommendations and remaining limits; keep PR #10 Draft/HOLD and pause by approximately 21:00 UTC. | No more firmware edits or builds today; no overclocking or unqualified image install. | Complete: hardware idle, serial released, Draft/HOLD; paused for owner review. |

`GO.ps1` remains the full no-flash baseline runner. Its default composite
stress is 420 s; the completed closeout stress for this image is deliberately
separate and uses `COMPSTRESS 840` followed by `MASKSTRESS 240` and postchecks.
Do not launch a second capture while the campaign owner is using COM28.

For a future matched family-only cohort after owner review,
`tools/run_graphics.py` can use a unique prefix and two fresh boots:

```powershell
python tools\run_graphics.py --profile O3 --mode 3 --rows 8 `
  --repetitions 2 --prefix later-owner-review --family both
```

Do not reuse an existing prefix or overwrite any capture. The core-repeat
paths are complete preserved evidence; use a new prefix for later work.

## Practical priorities for the next implementation window

After today's closeout, wait for owner review before changing firmware. Use the
next few days for one measured question at a time, guided by whichever complete
frame path remains compute-limited:

1. **Eight-plane cadence and exact LUT A/B:** finite28.572FPS contrasts with roughly27.8FPS over the stress8-plane minute. Cause is unmeasured. Record per-frame phases/completion cadence, isolate wrapper/phase costs, then compare current application with the host-verified2KB-per-group channel LUTs. Setup, table placement, extraction and frame transfer all count.
2. **User-proposed Moiré mapping / bitplane shaders:** theory and bounded host
   precalculation only at first. The current 1bpp modifier kernel already
   applies ordered invert, halfshade, tint and channel-XOR operations. Model
   Boolean interactions, beat frequency and sampling before deciding whether
   any result is extra useful structure or merely aliasing. Measure spatial
   spectra and temporal changes on host; this is a new experimental proposal,
   not an established display technique.
3. **Indexed or palette modifier state:** compare applying ordered operations
   to compact indices before RGB565 expansion against the existing per-pixel
   path. Measure palette update, lookup, packing and displayed conversion;
   include quantization and image-quality tradeoffs. The LCD has no palette
   offload in this path.
4. **Paired/aligned Life words:** compare the portable bit-parallel Life path
   with aligned loads and pair-oriented output, using the exact toroidal byte
   oracle and end-to-end displayed frames.
5. **Fixed LUT controls and palettes:** test a small parameter table or
   256-entry palette with exact numeric outputs. Include setup, lookup,
   interpolation/conversion and complete RGB565 transfer; a few per-frame
   parameters should stay with ordinary integer multiply/LUT until a measured
   batch break-even says otherwise.
6. **True 8-row buffer reservation:** pursue two 5,120-byte DMA tiles only if
   measured memory pressure makes a 10,240 B recovery valuable. Measure heap,
   largest block and exact frame output; the saving remains untested.
7. **Scroll/partial-update visuals:** if needed, send the full definition and
   start-line sequence, draw a moving strip, validate rotation-5 coordinates,
   wrap and restoration, and obtain owner visual review. Command timing alone
   does not prove visible scrolling.
8. **IRAM/cache placement:** current O3 compositing is large and heavily inlined,
   but no instruction-cache bottleneck is measured. Run an A/B only if timing
   or stall evidence points there.
9. **AES-counter PRNG only:** O2/O3 native vectors/continuity/guard tests pass.
   Classic ESP32 target timing/replay are **NOT RUN**, and statistical quality
   is not assessed. Consider a bounded target test only if the graphics/noise
   workload needs deterministic random bytes. No crypto-engine FX integration.

The existing O2 300 s and O3 1,800 s endurance runs, plus the original four
scene MODE 5 repeats, qualify earlier source images only. They do not qualify
the current compositor or masks. No further firmware work is planned today;
after the current stress and handover, pause for owner review before taking on
these later experiments.

Final state: all bounded physical closeout captures complete, including a fresh-boot original-scene follow-up. No capture or waiter remains active. The next session starts only after owner review; preserve the current firmware and use GO.ps1 for a new dated campaign.
