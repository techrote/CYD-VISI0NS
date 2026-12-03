# PHYSICAL-ENVELOPE-001 — Luna handover

> Historical handover log. Each dated section applies to its own source and
> firmware. Start with [current repository state](../../docs/CURRENT-STATE.md)
> for the last recorded installation and remaining qualification work. The
> materials/oil installation and branch statements below are historical.

## CYD materials expansion — 2026-12-01

This isolated worktree is on `lab/cyd-materials-001`, based on the completed
oil checkpoint. It adds 16 new interpretations to the first eight: eight
electric/industrial finishes and eight organic/surface finishes, for 24
total. Start at [MATERIALS-001.md](MATERIALS-001.md) for the scene index and
all-scene contact sheet. The accompanying reference cards are indexed at
`research/shader-reference/INDEX.md`.

All six kernel groups pass native O2/O3 ASan/UBSan checks, and the final
shared-workspace gallery reproduces all 576 RGB565 frames byte-for-byte. The
final `cyd-materials-o2` and `cyd-materials-o3` target builds both pass on the
classic ESP32 target. Each build reports 118,128 bytes RAM use; O2 reports
500,745 bytes flash use and O3 reports 514,645 bytes. The signal/nature caches
reuse one lazily allocated 9,882-byte internal workspace; target heap health
and timing still require COM28 receipts.

At this handover point, the new material image is **built but not physically
installed or qualified**. COM28 remains on its earlier oil audition firmware
until the owner-designated manual BOOT/reset entry. No physical results should
be inferred from the native previews or linker report. The final materials
source and both image hashes are in `evidence/material-image-001/` after the
package script runs. Physical installation, LCD GRAM screenshots, full 24-scene
timing, stress and final live scene must be added here before this can leave
Draft/HOLD.

## Oil side mission continuation — 2026-11-30

COM28 now runs the isolated oil audition image, source commit
`1849515e88b6590e0f4641f05ca924766c6d9864`, image SHA-256
`723dccc6b36bceb983beef74970de66074096606486424253baf98d67b25acf2`, runtime
MD5 `3b5cbf22bd808d5dadca14e33efc8ef0`. The exact packages, source archive,
hardware receipts, native/target comparisons and timings are in
[OIL-FLOW-QUALIFICATION.md](OIL-FLOW-QUALIFICATION.md). `DEMO oil` retains the
original appearance, frozen separately as
[IRIDESCENT-BANDS-001](IRIDESCENT-BANDS-001.md). `DEMO oil2/3/4` select the three
new CyberSand-style presets, all positively assessed by the owner on the panel.
The final display is live broad-slick (`DEMO oil3`), with serial released after
its passing 120.157-second monitored hold. The raw-evidence audit passes for
11 complete captures bound to four archived images.

Other agents should start at the compact
[shader reference index](research/shader-reference/INDEX.md), including
equations, source identifiers, coordinate/time units, numeric parameters,
portable kernels and visual references. This branch is
`lab/oilslick-physical-001`. Prior closeout records below apply to their own
archived images, and do not describe the current oil image.

## Resume here

Repository: https://github.com/techrote/CYD-VISI0NS

Checkout: `C:\cyd-diviner\CYD-VISI0NS-physical-envelope-001`

Branch: `lab/visions-physical-envelope-001`

Lab: `experiments/physical-envelope-001`

Owner authorizes flashing **only the new CYD on COM28**. It is positively
identified as ESP32-D0WD-V3 revision 3.1, MAC suffix `b2:24`, CH340 VID:PID
1A86:7523 at USB port 7. ROM reports 40 MHz crystal, 4 MB flash (JEDEC c8:4016).
COM12/16/21/24/27 are unrelated specimens: do not open or reset them.

The owner requested preparation, installation, validation and handover, then
pause. Do not autonomously begin the sustained optimization campaign until
the owner says go. `GO.ps1` is the prepared campaign entry point.

## Installed state and qualification result

**READY for the Luna campaign; paused.** Final O2 firmware is installed on
COM28, all written flash segments were hash-verified, runtime sketch MD5 matches
its binary, and the serial handle is released with the firmware idle.

- Image SHA-256: `a8ddfc09e9c28c1314c43e7c1939f914b5ca86dcc690ceb50a29b9a5f0c8f80e`
- Source digest: `f3d7ebbdafefc6ff1c31612ec625483adb671fd46c186c07bc7753d909e59f5a`
- Qualification: all 12 requested commands completed; before/after self-checks
  passed, heap integrity passed, all expected raw record counts were received.
- The short stress exercised 406 plasma frames over 15 seconds with the yield
  included, followed by a passing readback/self-check. It does not qualify
  long endurance or every scene under stress.
- Internal byte heap was 252,648 bytes before the suite and 252,620 afterward;
  largest block stayed 110,580 bytes. The 28-byte difference remains observable;
  do not claim zero leak or a sustained bound from this one run.
- The 153,600-byte contiguous full-frame allocation failed in both LCD paths;
  both emitted explicit skips. All 12 smaller strip sizes ran. This is expected
  capability evidence; full frames still display using strips.
- Firmware static RAM: 24,576 bytes; O2 program: 389,105 bytes, image 389,472 bytes.
- O3 application-only image: 391,552 bytes, SHA-256
  `a6b848d5a6b2cf4f4860932585fe4497fa4b03234338abc819f47bfc8ced6501`.

Canonical source is this CYD-VISI0NS checkout. The earlier Diviner worktree at
`C:\cyd-diviner\physical-envelope-001` is superseded scratch; do not launch it.

## One command after go

```powershell
Set-Location C:\cyd-diviner\CYD-VISI0NS-physical-envelope-001\experiments\physical-envelope-001
.\GO.ps1
```

This uses `C:\cyd-diviner\.venv\Scripts\python.exe` (pyserial available), opens
COM28 at 115200 with DTR/RTS initially inactive, verifies identity and the
running O2 firmware MD5, and executes ID, SELFTEST, MEM, KERNELS, LCD, PARTIAL,
SCENES, CORES, SCROLL, STRESS 600, SELFTEST, MEM. Every run creates a new dated
evidence directory and leaves the device idle. `-StressSeconds 3600` changes
the endurance window; the firmware enforces an upper bound of 7200 seconds.

The launcher never flashes. Close any serial monitor first. If it fails, inspect
`receipt.json`, `events.jsonl`, and `serial-rx.bin`; preserve the failed directory.
The firmware accepts `STOP` during stress and stops a demo when idle. Other
measurement commands complete synchronously; do not queue interactive commands
into an active measurement. A serial connection is not held during this pause.

## Implemented and reviewed

- Separate minimal PlatformIO project; no application, audio/I2S, Wi-Fi or
  Bluetooth setup, no networking, no PSRAM initialization, no clock changes.
- 40 MHz LCD writes, 4 MHz reads, ILI9341_2 on established CYD wiring. The
  conservative read speed follows a failed final color read in a preliminary
  8 MHz diagnostic run; retain that failure rather than pooling its data.
- Two internal DMA-capable 320x16 RGB565 tiles (20,480 bytes total), explicit
  DMA initialization, correct RGB565 byte order, one-tile fallback without
  overlapping writes into a pending transfer.
- Timed kernel dispatch uses integer IDs; byte and packed Life share initial
  states and repeatable seeds. Setup/warmup/inspection/yields are outside timing.
- Core 0 worker writes the lower half of a disjoint 320x64 output; notification
  and join are included in the dual-core sample, creation/deletion are excluded.
- Scheduler yields outside finite sample timers and once per stress/demo frame.
  Idle is the boot default. Every command releases retained demo state.
- Bounded allocation probes and heap-integrity checks; source digest, running
  sketch MD5, complete raw sample arrays, capture receipts and pooled analysis.

O2 is the installed baseline. The alternate profile applies O3 to application
sources and keeps framework/library O2. Full-library O3 triggers an Xtensa GCC
8.4 internal compiler error in LovyanGFX's gradient wedge routine, preserved
in `evidence/build-final.log`. Compare the actual compile commands, not the
profile name alone. O3 is build-qualified only; it is not installed.

## Validation and evidence

Read `evidence/build-manifest.json` for final image hashes and the source digest.
Firmware packages in `package/` contain application, bootloader, partition table,
boot_app0, and flash offsets. Builds use PlatformIO 6.2.0, espressif32 7.1.3,
Arduino ESP32 2.0.17 / IDF v4.4.7-dirty, Xtensa GCC 8.4.0+2021r2-patch5,
LovyanGFX 1.2.32. Neither application requires S3 SIMD.

Native checks compile the actual kernels under WSL with ASan/UBSan. Reproduce:

```sh
cd /mnt/c/cyd-diviner/CYD-VISI0NS-physical-envelope-001/experiments/physical-envelope-001
g++ -std=c++17 -O2 -DVLAB_HOST -fsanitize=address,undefined -fno-omit-frame-pointer src/lab_kernels.cpp tools/native_check.cpp -o /tmp/visions-native-check
/tmp/visions-native-check
```

They check byte/packed Life for multiple widths and generations, float/Q15
oscillator error over many phases (maximum 3 LSB), RGB565 blend endpoints,
state allocation/lifecycle, and full-frame generation of four scenes. Preview
PNGs and PPMs are **native output**, not photographs of the LCD. Physical color
readback validates the display path; owner visual acceptance remains separate.

`qualification-final` is the final O2 smoke capture. Earlier `validation-01`
and `validation-02` are diagnostic runs from an intermediate image that had
optimization flags accidentally removed by PlatformIO's build_unflags filter.
Their profile text says O2, but they were unoptimized: **do not use them for
performance claims**. The final compile database confirms effective O2, and
the O3 database confirms O2 followed by O3 for application sources.

## Scope of each metric

The README explains the raw records. Firmware percentiles use nearest rank.
Host analysis pools raw cohorts and withholds p99 when n<100. Finite scene
sample intervals include generation, simulation, transfer and completion, but
exclude checksum inspection and the following 1 ms yield. The stress rate is
a whole-loop average and includes yields and instrumentation.

`FRC` is simulation plus RGB565 generation; `FRW` combines API submission and
explicit DMA waits. They do not directly measure CPU occupancy or pure DMA
time. Scene fingerprints cover the last 320x16 tile only. LCD transfer records
exclude generation and send 153,600 RGB565 bytes per full frame. Allocation
failures (including a full-frame contiguous buffer) are explicit skips.

The cellular scene uses 160x120 packed state, feedback uses two 160x120 byte
fields. Both expand to 320x240 RGB565; packed state does not reduce wire traffic.
Packed Life currently uses scalar bit extraction; it is a memory competitor,
not a proven computational optimization. Direct float plasma and LUT plasma
have different quantization/amplitude; their relative speed is a quality tradeoff.

## Next research, after go

1. Capture repeated fresh-boot baseline cohorts, then long scene cycles and
   repeated command transitions. Preserve source/firmware identity and failure
   receipts. Avoid using MEM's deliberately depressed lifetime heap minima as
   application steady-state budgets.
2. Inspect physical animation, palette order, orientation, tearing/flicker,
   cellular evolution, feedback behavior, and portrait hardware scroll with
   the owner. Scroll command timing alone does not establish visible behavior.
3. Add matched optimized bit-parallel Life, native indexed/packed variants,
   interpolation alternatives, and displayed dual-core generation. The current
   CORES measurement is compute-only; it cannot establish full-frame speedup.
4. Separate submission/wait further and measure per-core occupancy, sample
   inter-present intervals including all overhead, verify DMA overlap, measure
   instrumentation cost, and vary pipeline tile sizes beyond the transfer sweep.
5. Explore safe scalar Xtensa/compiler changes against numeric oracles. Treat
   uninitialized PSRAM as unavailable; do not assume package absence from API 0.
6. Produce qualified comparative tables/budgets, source and image provenance,
   owner-accepted visual demonstrations, and renderer recommendations. Keep the
   PR Draft/HOLD. No integration-branch writes, merge, release, or overclocking.

## Historical sources

The independent research retrieved the Diviner profiling publication at
`771064d419c4391f8252a31107606f4a801e8186` and USBaudio empirical summary at
`ae7aaa3c84b74279aa4c25e9c71543fe6e84d4ca`. Historical classic CYD full-frame
transfer was about 32.28 ms for 153,600 bytes at 40 MHz; 320x16 RGB565 generation
was 322 us. These came from another specimen with normal application workers.
They are historical context, not new graphics-only lab results. The USBaudio
summary is advisory synthesis rather than a fresh raw timing replay.

Driver attribution and donor MIT notice are in `NOTICE.md`.
