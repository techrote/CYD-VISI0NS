# CYD Vision Lab: Physical Envelope 001

An independent, graphics-only physical lab for the classic ESP32 CYD. It
contains the original procedural/stateful kernels, seven full-color compositor
workloads, packed 1-bit mask planes, LCD/DMA experiments, raw capture tools and
host correctness checks. It does not initialize audio, networking or PSRAM, and
does not change CPU, flash or SPI clocks.

PR #10 remains **Draft/HOLD**. This lab does not prescribe application
architecture for VISIONS-FOUNDATION-001.

## Hardware and installed image

Only the designated **COM28** specimen may be accessed by this campaign:
classic ESP32-D0WD-V3 rev3.1, 4 MiB flash, ILI9341 320 × 240 in landscape
rotation 5. Writes are 40 MHz; reads are 4 MHz. Do not open or reset the other
connected specimens used by the audio and SDR work.

The installed physical profile is O3. Its current image includes the full-color
compositors and packed 1-bit modifier/mask kernels. Source, whole-image and
component hashes, binary sizes and toolchain are authoritative in
[`evidence/build-manifest.json`](evidence/build-manifest.json); the preserved
packages are in `package/`. Current O3 image size is 453,488 bytes and its
reported static RAM is 25,264 bytes. Do not substitute a rebuilt image in a
capture without updating the manifest and preserving its actual package.

```powershell
pio run -e cyd-lab-o2
pio run -e cyd-lab-o3
```

Platform: espressif32 7.1.3, Arduino ESP32 2.0.17 / IDF 4.4.7-dirty,
Xtensa GCC 8.4.0+2021r2-patch5 and LovyanGFX 1.2.32. O3 applies to application
sources; framework and driver remain O2. Historical driver attribution is in
[`NOTICE.md`](NOTICE.md).

## Commands and execution

Serial is 115200 baud. `tools/capture.py` owns one serial session, verifies
identity/profile/runtime MD5, and preserves exact RX bytes, timestamped events,
receipt and summary. Do not open a second serial monitor. The capture and report
tools never flash; a future flash requires the owner-controlled manual BOOT/reset
step and the MAC-checking `tools/flash.py`.

| Command | Purpose |
| --- | --- |
| `ID`, `REBOOT`, `STOP` | Identity/provenance, normal restart, stop and release buffers |
| `MODE 0..5`, `ROWS 4\|8\|16` | Select generator/pipeline configuration and strip height |
| `SELFTEST`, `VERIFY`, `MEM` | Numerical/color/DMA and heap checks; repeated final-tile comparison; capability memory view |
| `KERNELS`, `OPT` | Original isolated and optimized kernel timing grids |
| `LCD`, `PARTIAL`, `CORES`, `SCROLL` | Transfer, ordinary rectangle, compute-core and controller-scroll command probes |
| `SCENES`, `STRESS seconds`, `DEMO ...` | Original four scene timing, bounded cycling stress or continuous scene |
| `COMPCHECK`, `COMPBLEND`, `COMPKERNELS`, `COMPOSITE`, `COMPSTRESS seconds` | Full-color compositor correctness, isolated kernels, displayed frames and bounded stress |
| `MASKCHECK`, `MASKKERNELS`, `MASKFRAMES`, `MASKSTRESS seconds` | Packed mask correctness, generation/apply/frame timings and bounded stress |
| `SNAP name [frame]` | Full LCD GRAM readback for a composite scene or `mask-1`, `mask-2`, `mask-4`, `mask-8`; defaults to frame 17 |

| Mode | Core and output behavior |
| --- | --- |
| 0 | Original scalar simulation/generation and native RGB565 submission |
| 1 | Optimized original simulation/generation and native RGB565 submission |
| 2 | Optimized wire-order single-core output; composite and mask tile work stays on one core |
| 3 | Wire-order half-row tile work is dispatched to the worker core for optimized composite/mask paths |
| 4 | MODE 2 with smaller default tiles |
| 5 | Next cellular/feedback state step on the worker core while the current state renders; worker is parked for composite/mask frames |

`ROWS` changes actual tile geometry. The two DMA tiles remain allocated for 16
rows (20,480 bytes total) even when 4 or 8 rows are selected. The mask path
allocates only its active 1-bpp planes during mask commands; eight planes use
76,800 bytes plus allocation headers. Details and contracts are in
[`COMPOSITING.md`](COMPOSITING.md) and [`MASKS.md`](MASKS.md).

`GO.ps1` defaults to the original scene profile O3/MODE 5/ROWS 8 with a
600-second stress, then runs compositing and masks at MODE 3/ROWS 8 with
420-second compositor stress and 240-second mask stress. It also runs the
before/after checks. `tools/run_graphics.py` creates separate fresh-boot
compositor/mask cohorts; its defaults are O3, MODE 3, ROWS 8, three repetitions
and both families. Give every attempt a unique prefix and retain incomplete
captures rather than overwriting them.

## Correctness and physical visual evidence

Native O2/O3 sanitizer checks pass for the compositors and mask kernels. On the
installed target, `COMPCHECK` and `MASKCHECK` passed their full generated-buffer
comparisons. Frame-17 snapshots of all seven composite scenes and mask counts
1/2/4/8 were read back from LCD GRAM. The 11 frames match native RGB565
references at all 844,800 tested pixels. The labelled gallery and hashes are in
[`evidence/lcd-shots-core/README.md`](evidence/lcd-shots-core/README.md) and
[`comparison.json`](evidence/lcd-shots-core/comparison.json).

`SNAP` reads 320 × 240 RGB565 pixels over the configured 4 MHz display read
path, then emits hexadecimal rows over serial; one screen takes about 27 seconds.
This confirms controller GRAM contents for the captured frame. It is not a
camera photograph or an optical test of scanout, tearing or full-cycle visual
preference. The timing commands also have narrower scopes: COMPOSITE/MASKFRAMES
hash only the final tile after DMA drain, and `SCROLL` times the scroll-register
command without a drawn/verified scroll strip.

The first composite performance report is a **single fresh-boot cohort from an
earlier source revision** (`evidence/composite-single-o3/`); it is not the
current mask-augmented image and is not a repeated-boot/mode-control result.
The current source has a separate MODE2 control and two fresh MODE3 boots;
[`GRAPHICS-FINDINGS.md`](GRAPHICS-FINDINGS.md) compares the measured results.
Do not mix captures across different source digests,
image hashes, row settings or worker configurations.

## Reports and reusable code

- [`GRAPHICS-FINDINGS.md`](GRAPHICS-FINDINGS.md) records current compositing and
  ordered bitplane-shader comparisons, budgets and renderer recommendations.
- [`FINDINGS.md`](FINDINGS.md) records the initial four-scene physical envelope
  checkpoint; it describes the earlier C7 source revision.
- [`KERNELS.md`](KERNELS.md) describes the original portable kernels and native
  reproduction commands. The C7 provenance there applies only to that original
  kernel set, not the current firmware.
- [`COMPOSITING.md`](COMPOSITING.md) and [`MASKS.md`](MASKS.md) define current
  workloads, buffers, timing boundaries and evidence.
- `tools/composite_report.py` and `tools/mask_report.py` pool only complete,
  raw-hash-verified, configuration-matched graphics captures.
- `tools/screenshots.py` captures or decodes snapshots; `tools/compare_screenshots.py`
  checks RGB565 bytes against native references and writes a labelled gallery.
- [`HANDOVER.md`](HANDOVER.md) and [`CAMPAIGN.md`](CAMPAIGN.md) preserve the
  installed state and experimental chronology. See [`RESEARCH.md`](RESEARCH.md)
  and [`ESP-DSP-APPLICABILITY.md`](ESP-DSP-APPLICABILITY.md) for static research.

FR/CFI/MFI are software completion spans, not optical refresh. FRW/CFW/MFW
include explicit driver waits; FRB is overlapping worker time. None measures CPU
occupancy. Keep those scopes separate when assessing the 40 MHz display ceiling.

GO.ps1 defaults to the exact tested image under evidence/core-masks-image, with optional -Firmware for a separately reviewed image. It never rebuilds or flashes; a timestamp-changed rebuild cannot silently replace the installed image in its identity check.
