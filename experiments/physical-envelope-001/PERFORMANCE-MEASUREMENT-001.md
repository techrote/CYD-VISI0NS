# CYD 24 Hz measurement and handoff protocol

## Status and scope

This separate Draft/HOLD candidate starts at
`32c947c5e2af850839770aad5ac444c78c8ebe0a`. The strikeforce did not open,
enumerate, reset or flash any board or COM port. Luna owns physical qualification.

At the inspected pushed base, `material-report-o3-001/README.md`,
`summary.json`, `material-frames-o3-001/` and
`OPTIMIZATION-ROADMAP-001.md` were absent. The owner's supplied summary is
context, not a raw cohort independently replayed here. The matching baseline
O3 image SHA-256 is
`0e43e973b37d1da66ac36906924fbd5f25f7b01a20b2d227033655604b6c481b`.
No candidate physical p95, speedup or 24 Hz pass is claimed.

Keep classic ESP32 LX6 at 240 MHz, ILI9341 writes at 40 MHz, output 320×240
RGB565 and PSRAM unused. Command completion is not optical panel cadence.

## Commands and defaults

| Command | Workload |
| --- | --- |
| `MATERIALFRAMES` | Original all-24 full-quality default; 3 repetitions × 40 samples |
| `MATERIALFRAMES ice mercury lava led` | Full-quality targets plus LED control |
| `MATERIALFRAMES BLOCK2 ice mercury lava` | Explicit reduced-detail mode; other scenes rejected |
| `DEMO ice` / `DEMO BLOCK2 ice` | Full default / explicit reduced-detail live scene |
| `MATERIALCHECK` | Original full-quality 24-scene frame-17 hashes |
| `SNAP ice 17` / `SNAPBLOCK2 ice 17` | Separate full / BLOCK2 LCD-GRAM readback |
| `ROWS 4`, `ROWS 8`, `ROWS 16` | Transfer row count; fixed buffer allocation |

Names are case insensitive, space separated, unique and run in canonical order.
Invalid or duplicate names fail before benchmarking. BLOCK2 requires an
explicit supported selection. No persistent quality option changes canonical
SNAP, MATERIALCHECK or the gallery default. Commands reset live BLOCK2 state.

Each repetition has three warmup frames followed by 40 samples at ticks
`17+i+43*rep`. Serial arrays and end hashes print outside the sample loop.
The explicit `delay(1)` is retained between completions. Use one
MATERIALFRAMES command per capture directory.

## Timing and DMA ownership

| Tag | Report key | Scope |
| --- | --- | --- |
| MFP | prepare | Elapsed wall time around preparation, including interruptions |
| MFR | raster | Summed elapsed wall time around tile raster, including interruptions |
| MFQ | submit_api | pushImageDMA duration, including conversion/copying/blocking |
| MFV | pre_submit_wait | Wait after alternate tile raster and before submission |
| MFU | reuse_wait | Wait before writing an active source; zero in this schedule |
| MFD | final_drain | Final explicit waitDMA |
| MFW | submit_wait | Exact MFQ + MFV + MFU + MFD sum |
| MFT | total | Independent preparation-start through final drain/endWrite wall clock |
| MFI | interval | Completion-to-completion interval including explicit yield |

Preparation/raster are elapsed duration around CPU work, not exclusive process
CPU time. MFW is not wire time and does not prove overlap. Do not add theoretical
wire time to MFT. The ideal 153,600-byte calculation at 40 MHz is 30.72 ms, not
a measured duration.

The pipeline renders alternate buffers, drains the preceding submission, then
submits the new tile. That drain completes a buffer before its reuse two
iterations later. A defensive same-buffer guard records reuse waits separately.
Final drain precedes endWrite and timing completion.

| Rows | Submits/frame | Pre-submit waits | Reuse waits | Final drains | Total waits |
| --- | ---: | ---: | ---: | ---: | ---: |
| 4 | 60 | 59 | 0 | 1 | 60 |
| 8 | 30 | 29 | 0 | 1 | 30 |
| 16 | 15 | 14 | 0 | 1 | 15 |

Serial call counts aggregate 40 frames. Validators check row-dependent counts,
phase sums, complete grids, command selection/quality, hashes and heap/stack
accounting. Two 320×16 RGB565 DMA buffers remain 20,480 bytes at every row
setting. Nine timing arrays use 1,440 task-stack bytes (+640 bytes).
`loop_stack_min_free_bytes` reports actual low-water in bytes, matching the
pinned ESP-IDF API. Inspect it physically; default stack size is not a measured
margin. Measurement adds no heap allocation.


## Luna's physical sequence

Retrieve and preserve the missing baseline raw capture/report first. Verify
the delivery manifest for the untouched original O3 image, instrumentation-only
A image and optimized B image. A/B must share the harness, selected commands,
clocks, profile and rows. A is a documented source overlay with the original
three kernels, not a claim of a pure original source revision.

Luna should use the established positive board-identity and application-only
installation procedure, retaining installation receipts. A COM number alone is
not identity. Confirm running sketch identity against the selected image.

From the verified application's `experiments/physical-envelope-001`
directory, capture one selected run:

~~~powershell
python tools/capture.py --profile O3 --firmware .pio/build/cyd-materials-o3/firmware.bin --output evidence/physical-24hz-A-r16-run1 --commands "MODE 2" "ROWS 16" "MATERIALFRAMES ice mercury lava led"
~~~

Use distinct directories for image/profile/rows/run. MODE resets rows, so issue
it before ROWS. Sweep 4, 8 and 16 rows only. Retain at least three independent
captures for each A/B cohort using repeated A/B rounds with matched idle and
warmup conditions. Record resets, corruption, allocation failure, heap trend,
stack low-water and LED-control regressions. One warm run is insufficient.

Run canonical MATERIALCHECK, frame-17 SNAP readbacks and a live full-quality
audition. Full-quality RGB565 hashes must equal the native references. For
BLOCK2, retain separate `MATERIALFRAMES BLOCK2 ice mercury lava` captures,
`SNAPBLOCK2` readbacks, previews and hashes. It still sends 153,600 bytes.
A reduced-detail pass cannot qualify the full-quality default.

## Reproduce analysis without hardware

~~~powershell
python tools/material_report.py evidence/physical-24hz-B-r16-run1 evidence/physical-24hz-B-r16-run2 evidence/physical-24hz-B-r16-run3 --baseline evidence/physical-24hz-A-r16-run1 --baseline evidence/physical-24hz-A-r16-run2 --baseline evidence/physical-24hz-A-r16-run3 --output evidence/physical-24hz-r16-comparison
~~~

The report re-hashes raw serial bytes, requires complete receipts/image hashes,
applies strict validation and keeps run/repetition boundaries. Statistics use
nearest-rank median/p95/p99/worst. Every phase and independent total is retained,
along with per-run p95, run-to-run median spread and baseline deltas. Duplicate
raw captures cannot count as independent runs.

Pooling never mixes image, row, quality, schema, identity/profile or selection.
Comparisons match hardware/profile/row/quality and flag schema/selection changes.
Scene ordering and thermal history remain confounders. Legacy all-24 receipts
remain analyzable; their aggregate MFW cannot retrospectively be split.

The command-level engineering gate is **p95 completion interval ≤41,667 µs** for
ice, mercury and lava independently at fixed settings. Cohorts report whether
every recorded run passed and whether three independent captures exist.
Confirm visible cadence separately with a suitable high-speed camera or optical
fixture; firmware completion does not measure panel scanout or tearing.

## Host checks and cross-review

`python -m unittest discover -s tools -v` exercises synthetic selected-grid,
quality separation, phase/count, percentile, noise, corrupted hash and duplicate
capture cases. Fixtures explicitly say synthetic; they are not physical data.
The production DMA test extracts the actual main.cpp renderer into a temporary
native translation unit and consumes DMA source pointers only at drain. O2/O3
ASan/UBSan covers full 320×240 contents, 4/8/16 rows, full/BLOCK2 and accounting.

Kernel and compiler reviewers found no source-level DMA/default-quality blocker.
Elapsed-wall-time wording and same-selection metadata incorporate their review.
The 28 original Python tests passed locally before the execution environment
became unavailable. Reconstructed source, the added selection-comparison test
and production-DMA test require final CI verification; an interrupted local
campaign is not a completed target result.
