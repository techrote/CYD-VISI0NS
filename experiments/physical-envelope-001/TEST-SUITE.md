# CYD-VISI0NS test and evidence suite

This suite separates source correctness, image identity, logical output,
physical LCD-GRAM contents, timing, stress and optical review. A pass in one
category does not imply a pass in another. Current source, binaries and
component hashes are recorded in
[`evidence/build-manifest.json`](evidence/build-manifest.json).

## Current image and board

| Item | Current evidence |
| --- | --- |
| Source checkpoint | `6fcfcf1470aae4e7e2391f145627c8aab01de56e`, campaign source digest `d136faace0b60c40c7de20b3c447ae7ef69446bde3f3b8c358dac4abe252ed0d`. |
| O3 firmware | 453,488 B, SHA-256 `defa46cb7a1e567a10c057b9b23b79f0ee683f451e1adf880e699b713300bcdd`, MD5 `b228bfee0fa8b5eb89b94a55cf97f9d1`. O3 is application-only; framework/library remain configured O2. |
| Board | COM28, ESP32-D0WD-V3 revision 3, dual core at 240 MHz, 4 MiB flash, PSRAM not initialized, ILI9341 landscape rotation 5, SPI2 at 40 MHz write / 4 MHz read. |
| Static RAM | 25,264 B, from [`evidence/build-graphics-core-masks.log`](evidence/build-graphics-core-masks.log). Runtime heap and largest-block receipts remain separate. |

The installed O3 source/image match is proved by the current-source receipts
[`graphics-core-smoke-o3`](evidence/graphics-core-smoke-o3/receipt.json) and
[`core-control-o3-m2-rows8-r0`](evidence/core-control-o3-m2-rows8-r0/receipt.json).
The earlier O2 300 s and O3 1,800 s endurance runs apply to earlier four-scene
source images and do not qualify current compositing/mask workloads.

## Evidence status

| Layer | Check and reproduction | Current result | Limit |
| --- | --- | --- | --- |
| **O2/O3 firmware build** | From this directory run `pio run -e cyd-lab-o2` and `pio run -e cyd-lab-o3`. Keep logs, package hashes and updated `evidence/build-manifest.json`. | Both current environments build. Current O3 binary is 453,488 B; current O2 binary is 445,488 B. | Build success does not prove installation or visual output. Do not rebuild or replace an image during an active measured cohort. |
| **Original rendering kernels** | Reproduce the O2/O3 ASan/UBSan and Life tests from [KERNELS.md](KERNELS.md). | Existing O2/O3 native kernel and Life evidence passes. | Host runs do not measure Xtensa or DMA timing. |
| **Composite pixel kernels** | `tools/composite_check.cpp` with `src/composite_kernels.cpp`, native O2/O3 and ASan/UBSan. See `evidence/native-composite-revised-o2.log` and `evidence/native-composite-revised-o3.log`. | Seven scene paths, quantized RGB565 blend/format contracts, wire representation, crops, hashes and guards pass. The older physical packed-alpha slowdown was corrected: current O3 control reports RGB222 half-alpha scalar/packed medians 881/870 µs for 16 rows; four-level RGBA2222 is 1,223/1,223 µs. | Shared procedural geometry means this is exact path parity plus selected format oracles, not an independent oracle for every scene formula. |
| **1bpp mask kernels** | `tools/mask_check.cpp` with `src/mask_kernels.cpp`, native O2/O3 ASan/UBSan. See `evidence/native-mask-o2.log` and `evidence/native-mask-o3.log`. | Pattern words, ordered operations, 1/2/4/8 layers, bit offsets/tails, aliasing, guards and independent channel oracle pass. | Native checks do not establish the on-board worker lifetime or panel transfer. |
| **Host raw-evidence tests** | `C:\cyd-diviner\.venv\Scripts\python.exe tools\test_composite_validation.py`; likewise `test_mask_validation.py` and `test_screenshots.py`. | 21 bounded host tests pass normally and under python -O: 10 composite capture/report cases, 6 mask capture/readback cases and 5 snapshot decoder cases. They cover malformed/incomplete records, raw hashes, count/config mismatches, cross-cohort deterministic output changes, snapshot rows and RGB565 order. Final logs are evidence/host-validation-final.log and evidence/host-validation-optimized-final.log. | Synthetic fixtures never open COM28 and are not physical qualification. |
| **Mode 3 split correctness smoke** | Current O3 installed capture `evidence/graphics-core-smoke-o3`: `REBOOT`, `MODE 3`, `ROWS 8`, `ID`, `SELFTEST`, `VERIFY`, `COMPCHECK`, `MASKCHECK`, `MEM`. | Complete receipt; `SELFTEST` and `VERIFY` pass; `COMPCHECK` passes 2,688,000 logical pixels; `MASKCHECK` passes 1,536,000 logical pixels; heap integrity passes. MODE 3 exercises split fast-wire half-tile composition/mask work with the 3,072 B worker stack. | This is a correctness/resource smoke, not the complete composite/mask performance matrix. |
| **Mode 2 complete control** | `evidence/core-control-o3-m2-rows8-r0`, with reports in `evidence/core-control-composite-report/` and `evidence/core-control-mask-report/`. | One complete current-source O3 / MODE 2 / ROWS 8 boot. Receipt includes identity, self-tests, verification, pre/post full checks, all 7-scene composite and 1/2/4/8-layer mask measurements, and memory receipts. Four-layer packed-wire pipeline: CFR median 75,374 µs, CFC median 74,081 µs, mean CFI 76,553 µs (13.063 FPS). Dual-field packed-wire pipeline: 43,305 / 42,017 / 44,357 µs (22.544 FPS). | One measured boot is a control, not a repeated result. CFC is a wall-time span; CFI includes scheduling/yield and is not optical refresh or CPU occupancy. |
| **Full logical composite equality** | `COMPCHECK` in the current-source receipts. | Seven scenes × five phases × 320 × 240 = 2,688,000 pixels per check, reference/packed/wire before DMA. Current MODE 2 control passed before and after benchmarks; current MODE 3 smoke passed. | Logical buffers before display submission. Not full panel GRAM readback or optical scanout. |
| **Full logical mask equality** | `MASKCHECK` in the current-source receipts. | Four plane counts × five phases × 320 × 240 = 1,536,000 pixels per check. Compares scalar, packed and wire output; the MODE 3 smoke runs the actual split worker path. Current MODE 2 control and MODE 3 smoke pass. | The check is full logical frame equality before DMA; it does not establish camera/scanout quality. |
| **Physical LCD-GRAM comparison** | `evidence/lcd-shots-core/README.md` and `comparison.json`; produced through `SNAP` and `tools/compare_screenshots.py`. | Eleven frame-17 images—seven compositor scenes and four mask counts—total 844,800 pixels with zero RGB565 differences from native reference files. Native color probes and `readPixel` corner checks are included. | These are LCD controller GRAM reads through the 4 MHz SPI path, not camera images or optical tearing/scanout measurements. Owner visual review accepted one static feedback reference; full-cycle visual acceptance is open. |
| **Composite isolated kernels** | `COMPKERNELS`, parsed by `tools/composite_report.py`. | 7 scenes × 2 tile heights × 2 paths × 3 repetitions = 84 CKR cases, each with 256 timings and paired hashes. | Fixed tile origin x=0,y=112; tile mask occupancy may differ from the full frame. |
| **Composite blend kernels** | `COMPBLEND`, parsed by `tools/composite_report.py`. | 12 scalar/packed operations × 2 tile heights × 3 repetitions = 72 CBR cases, 256 timings per case and paired hashes. Includes constant/per-pixel blending, ARGB1555, RGB222 half/four-level/invert. | Precomputed input allocation/setup is outside timing; active payload is 30,720 B. Packed implementation is not always faster. |
| **Complete composite frame paths** | `COMPOSITE`, parsed by `tools/composite_report.py`. | 7 scenes × 3 output variants × 2 submission strategies × 3 repetitions = 126 cases. CFR/CFC/CFW/CFI each retain 40 samples per case; final-tile hashes are checked after DMA drain. | Hash scope is one final tile. Percentile/FPS and wait semantics are described in [COMPOSITING.md](COMPOSITING.md); timing spans overlap. |
| **Mask isolated/frame paths** | `MASKKERNELS` and `MASKFRAMES`, parsed by `tools/mask_report.py`. | MKR: 48 cases; MGR: 12 cases; each MFR/MFC/MFU/MFW/MFI grid has 48 cases and 40 samples per case. All cases have paired hashes. Current MODE 2 report includes 120 samples per configuration. | Full mask planes consume 9,600 B per layer; one through eight layers allocate 9,600–76,800 B on top of the fixed 20,480 B two-tile reservation. MFU fill is included in MFC and MFR; spans are not additive CPU usage. |
| **Repeated MODE 3 matrix** | `evidence/core-repeat-o3-m3-rows8-r0` and `...-r1`; pooled in `evidence/core-dual-composite-report/` and `evidence/core-dual-mask-report/`. | Both boots complete on the same O3 image/source/board at MODE3/ROWS8. Each frame scope has240 samples/case; full raw grids and cross-boot deterministic hashes agree. This is a two-boot comparison. | The MODE2 control has one boot. Do not pool configurations or describe finite repetitions as long-term qualification. |
| **Bounded stress** | `evidence/graphics-core-endurance`: COMPSTRESS840 then MASKSTRESS240, with full pre/post checks. | Complete:24693 composite frames and7120 mask frames, all scenes/counts exercised; heap integrity passes, released internal8bit248472B and largest110580B before/after. | Finite workload/image qualification only. The8-plane stress segment is roughly27.8FPS vs finite28.572FPS; cause is unmeasured. Earlier image endurance remains separate. |
| **Bitplane shader / user-proposed Moire mapping** | Physical mechanism in MASKS.md; host designs in research/MOIREMAPPING.md and research/BITPLANE-SHADERS.md. | Three host theory/precalculation/peer-review rounds, rational alias/parity checks across8phases, spectra and8x/axis coverage reference are complete. Grouped/full channel LUTs pass16,777,216 RGB565/pattern comparisons each. | New Moire generators and LUT target timings remain NOT RUN. Host models do not prove extra resolution, optical integration or flicker behavior. |
| **Deterministic PRNG candidate** | See [`research/prng-candidate/README.md`](research/prng-candidate/README.md) and `native-o2.log` / `native-o3.log`. | O2/O3 host vectors, state continuity and guard tests pass. Classic ESP32 target timing/replay validation is **NOT RUN**; candidate is not in the installed firmware and statistical quality is unassessed. | Keep as a possible later bounded graphics/noise experiment. It is not crypto-engine FX integration or current physical evidence. |

## Reproduction sequence

`GO.ps1` is the full no-flash campaign runner. Its defaults run the original
MODE 5 / ROWS 8 checks first, then switch to MODE 3 / ROWS 8 for composite and
mask checks/stress, then return to MODE 5 for original stress. Default stress
limits are 600 s, 420 s and 240 s respectively; each parameter accepts 1–7,200
seconds. The current closeout instead has a separately scheduled 840 s
composite plus 240 s mask stress waiter; do not launch `GO.ps1` while that
waiter or another capture owns COM28. Every invocation creates a timestamped
evidence directory and uses `tools/capture.py`; it does not flash firmware.

```powershell
.\GO.ps1 -Profile O3 -Mode 5 -Rows 8 -CompositeMode 3 `
  -StressSeconds 600 -CompositeStressSeconds 420 -MaskStressSeconds 240
```

For future repeated composite/mask timing without stress,
`tools/run_graphics.py` creates a distinct directory per fresh reboot,
validates it with `capture.py` and runs `analyze.py`. Defaults are O3, MODE 3,
ROWS 8, three repetitions and both families. Use a prefix that has never existed:

```powershell
python tools\run_graphics.py --profile O3 --mode 3 --rows 8 `
  --repetitions 3 --prefix owner-review --family both
```

After complete receipts exist, `tools/composite_report.py` and
`tools/mask_report.py` pool only captures with identical image/source/identity
and configuration, verified raw SHA-256, exact record/sample grids and
matching deterministic hashes. Do not pool MODE 2 with MODE 3, O2 with O3,
different row heights, source digests, worker policies or image hashes.

## Acceptance and failure handling

Before calling a capture qualified, verify all of the following:

1. `receipt.json` is complete; `commands` equals `completed`; its SHA-256 agrees
   with the full `serial-rx.bin`; events and summaries are retained.
2. COM28 model, MAC/profile, runtime image digest, CPU/flash settings and source
   provenance match the current manifest and intended O3 image.
3. Each raw command has one complete BEGIN/END block, expected record/sample
   counts, paired hashes and no failure marker.
4. Pre/post `SELFTEST`, `VERIFY`, `COMPCHECK`, `MASKCHECK`, heap integrity and
   memory receipts are complete. Stress frame/layer counts sum correctly.
5. Any user-visible claim distinguishes logical equality, controller GRAM
   readback, visible panel appearance and optical scanout.

Every attempt gets a new directory. Preserve incomplete receipts/raw bytes and
the first failed command. If COM28 identity/image, any check/hash, heap
integrity or stress condition fails, stop and return control of the board to
the campaign owner. Never repair serial evidence by hand or flash/reset another
specimen to recover a run.

`FRI`/`CFI`/`MFI` are completion intervals, not optical refresh. Compute,
background and DMA wait spans overlap and do not sum to CPU occupancy. `SNAP`
validates LCD GRAM content but not tearing or backlight/panel scanout. A
successful complete capture is bounded evidence for its exact image, mode,
rows, worker policy and panel; it is not a universal FPS claim.

GO.ps1 uses the preserved current image in evidence/core-masks-image by default, independent of ignored .pio build output. Its optional -Firmware selects an explicit separately reviewed binary; profile/runtime MD5 checks remain enforced. Final GO syntax and both default archived image SHA256 values were verified without opening serial.

Final closeout: graphics-post-endurance rebooted the installed image, completed MODE5/ROWS8 SCENES (120 pipeline samples/scene near31.25FPS), STRESS240/7499frames across all4scenes and all final logical/heap checks. Released internal8bit heap248472B/largest110580B. tools/reproduce_reports.py completed successfully; audit-final.json verifies62 complete captures against11 preserved images, with no incomplete accepted capture. Hardware is idle and serial released; no waiter or automation remains.


## OILSLICK-001 Draft/HOLD suite

The oil extension uses separate `cyd-oil-o2/o3` environments so existing PHYSICAL-ENVELOPE evidence remains tied to the original `cyd-lab-*` source/image hashes. CI requires the independent native oil oracle, deterministic 1/2/4 previews, evidence-parser tests and both isolated firmware builds. Target commands are `OILCHECK`, `OILFRAMES`, `OILSTRESS`, `DEMO oil` and `SNAP oil`. No physical FPS, optical quality or owner acceptance is claimed until a complete oil capture is produced and the four-plane GRAM readback is compared with its native RGB565 reference.
