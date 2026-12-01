# Visual Compute Renaissance 001 — owner evaluator

**Draft/HOLD. Classic ESP32-2432S028R, standalone. Changed-source physical qualification: NOT-RUN.**

The candidate boots directly into Exact oil on both cores. It contains Reference, Exact, Fast and Rich for all three oil presets. No S3, network, PSRAM, host renderer or audio device is required during playback.

## Start with the images

Open the downloaded package's **START-HERE.html**. Its native comparison sheet and three animated triptychs show Reference, Fast and Rich at matched simulation ticks. Exact has the same RGB565 pixels as Reference in the frozen-source oracle and therefore shares its preview column. Animation playback is an appearance demonstration, not measured CYD FPS.

- **Reference:** preserves the PR #12 scalar oil appearance.
- **Exact:** caches repeated fixed-point noise work and reconstructs fields incrementally, preserving complete pixels.
- **Fast:** doubles field spacing to 8 px. Broad slick is the best first audition. Fine eddies visibly loses small contours; this is a selectable approximation.
- **Rich:** adds a second contour family, saturated correlated colour and derivative lighting using the same 4 px field allocation.

## Choose and install an image yourself

The package contains **cyd-renaissance-o3** and **cyd-renaissance-o2** under firmware/. O3 applies to application source; the framework and graphics library remain O2. Both are compiled for the original ESP32 at 240 MHz, 4 MiB flash and 40 MHz LCD writes.

Each directory contains its application, bootloader, partition image, ELF/map and build-manifest.json. The manifest binds source commit, source digest, exact compiler/framework packages, application MD5/SHA-256 and linker memory figures.

No script in this evaluator flashes a board. Installation remains a separate owner action.

For the already dedicated CYD with the previously verified huge_app partition layout, the application offset is **0x10000**. An application-only update preserves the existing partition table. Before writing, select the intended port/device and retain your known working image or flash backup. Do not install these images on an S3, another display variant or a board whose partition layout has not been checked.

A manual esptool application update, after you have deliberately placed the intended board in download mode, has this form:

    python -m esptool --chip esp32 --port COM28 --baud 115200 --before no_reset --after hard_reset write_flash 0x10000 firmware/cyd-renaissance-o3/firmware.bin

This command is provided for the owner's later use; it was not executed during this mission. COM28 and MAC b8:bb:11:82:b2:24 are historical identifiers for the dedicated lab CYD, not an instruction to probe or trust whichever device now occupies that port. The source package can instead be built with PlatformIO 6.1.18 from experiments/physical-envelope-001 using environment cyd-renaissance-o3.

## Audition without a computer

After installation and reset, oil moves immediately.

- Release a short tap anywhere on the screen to cycle Reference → Exact → Fast → Rich.
- Hold for at least 0.8 seconds and release to cycle marbled film → broad slick → fine eddies.
- A temporary label identifies the selection.
- Touch is calibration-free because only press/release duration is used.
- Touch polling and labels run between live frames. They are excluded from timed benchmark and GRAM capture windows.

The live clock uses elapsed time at a nominal 30 simulation ticks per second; this does not force or claim 30 physical FPS. The physical touch/display interaction still needs owner assessment.

## Run the controlled comparison

Install Python 3 and pyserial 3.5 on the owner's computer:

    python -m pip install pyserial==3.5

From the extracted evaluator package, inspect the exact command plan first if desired:

    python tools/owner_compare.py --port COM28 --expected-mac b8:bb:11:82:b2:24 --profile O3 --output owner-run-001 --plan-only

Run the same command without --plan-only when the corresponding image is already installed:

    python tools/owner_compare.py --port COM28 --expected-mac b8:bb:11:82:b2:24 --profile O3 --output owner-run-001

The default sequence measures a prefilled LCD sweep, then all four models with serial rendering and with the persistent second-core worker, at 8-row strips. Each model/core combination runs VCRCHECK, VCRCOMPUTE and VCRFRAMES across all three presets. It ends in a live Rich demonstration.

Expect several minutes; let each command finish. Timing commands emit raw samples after their measured windows, which can produce apparently quiet serial intervals. The tool never scans ports, never writes firmware, sets DTR/RTS inactive before opening, and checks firmware MD5, source digest and expected MAC before starting the requested workload. It sends STOP and ID for identification. A failed identity check prevents benchmark commands.

Use a new output directory each time. For an O2/O3 comparison, deliberately install the other profile and repeat with --profile O2 and a different directory.

## Evaluate the multicore/strip tradeoff

For the full strip-height sweep, add:

    --rows 4 8 16

To inspect only one model or core mode, use --models exact or --modes 2. Mode 2 is serial generation with the bounded display pipeline. Mode 3 splits preparation rows and raster strips between Core 1 and the persistent Core 0 worker. Both retain exactly the same output for a selected model.

The worker is scheduled at coarse strip/field boundaries. The main thread owns LCD submission. Neither core may render a borrowed DMA buffer. Production command tests model delayed DMA ownership, failure paths and all 4/8/16 strip sizes; that proves software contracts, not physical throughput or FreeRTOS timing.

## Verify physical pixels

Add --snapshots to include actual ILI9341 GRAM readback at tick 17 for each preset/model/core selection. Readback is slow at 115200 baud and is outside benchmark windows.

The capture preserves all 240 RGB565 rows, their FNV checksum, and the requested model/core/strip context. Reference and Exact should match each other and the frozen native oracle. The three historical Reference tick-17 hashes are:

| Preset | Hash |
| --- | --- |
| Marbled film | 3db6142e |
| Broad slick | e8d39a2e |
| Fine eddies | 6418ae66 |

VCR_FRAME_HASH is a complete control frame recomputed after each timed cohort. It is not a readback of every timed transfer. Use SNAP for evidence about bytes actually retained by LCD GRAM. A clean software hash alone does not prove physical display output.

## Read the result

The launcher writes capture/receipt.json, the untouched serial bytes and ordered TX/RX events. It then generates report/report.md, summary.csv, summary.json, lcd-summary.json and evidence.json after strict offline validation against the package's native oracle.

| Scope | Meaning |
| --- | --- |
| VTT | Generation through final transfer drain, or computation only in VCRCOMPUTE |
| VTP | Field preparation wall time |
| VTR | Reconstruction, colour/palette and RGB565 raster wall time |
| VTS | Submission including any native RGB565 driver conversion |
| VTW | Explicit DMA waiting |
| VTO | Observed DMA buffer borrow interval; overlaps useful raster work |
| VTI | Whole completion interval, including scheduler yield and no-LCD witness overhead |
| VTM / VTB | Useful main-thread / worker generation |
| VTJ | Worker join waiting |

Scopes overlap; do not add their values as if disjoint. Colour conversion remains fused with raster unless performed by the driver; there is no invented per-stage time. Touch/label overhead is separately visible in live telemetry, outside controlled measurements.

A full 320×240 RGB565 payload is 153,600 bytes. At 40 MHz, its calculated wire floor is **30.72 ms**, or **32.552 payloads/s** before commands/gaps. The prefilled LCD sweep measures actual submission/transfer paths without scene generation. VCRCOMPUTE supplies matched computation with LCD work absent. These comparisons answer which resource is limiting each scene; neither measures optical panel refresh.

The report verifies all sample grids, 48 native control identities, allocation/heap context, requested selections, complete command boundaries, raw transcript hash and exact image/source/device identity. Incomplete or inconsistent evidence fails closed. The standalone reporter can be rerun without connecting a board:

    python tools/vcr_report.py owner-run-001/capture owner-run-001/replayed --firmware firmware/cyd-renaissance-o3/firmware.bin --native-log qualification/native-O2/vcr_oil.log --native-images qualification/native-images

## Memory and failure expectations

Reference, Exact and Rich each own two 81×61×16-bit fields: **19,764 bytes**. Fast owns two 41×31×16-bit fields: **5,084 bytes**, releasing **14,680 bytes (74.3%)** of resident field payload.

Model changes allocate replacement fields before releasing the old complete fields. The largest field-only transition peak is **24,848 bytes**. A failed allocation retains the old usable model and reports failure instead of displaying a stale frame under a new model label.

Two 320×16×16-bit tile buffers reserve **20,480 bytes**, regardless of selected active strip height. The worker reserves a 3,072-byte stack. Heap snapshots and stack high-water marks must be inspected on the actual board; kernel state accessors include metadata/constant storage and are not a substitute for linker/static DRAM or measured free heap.

## Qualification status

The package is created only after native O2, native O3, ASan/UBSan, production command-model, six original-ESP32 firmware profiles and native visual export jobs pass for one source commit. The source archive, logs, images, firmware and every package file are bound by SHA-256 manifests.

This is a **build- and native-qualified Draft/HOLD candidate**. Physical FPS, heap margins, touch reliability, actual DMA overlap and changed-source GRAM output are pending the owner's run. Historical PR #10/#12 measurements remain attributed to their original source/images. Nothing was merged, no hardware was flashed, and the donor repositories were not modified.
