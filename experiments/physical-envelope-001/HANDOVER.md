# PHYSICAL-ENVELOPE-001 — Luna handover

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
reuse one lazily allocated 9,882-byte internal workspace. The O3 materials
image is installed and physically qualified on COM28. Its image SHA-256 is
`0e43e973b37d1da66ac36906924fbd5f25f7b01a20b2d227033655604b6c481b`; source
digest `e95f0476d9ddccdd0493070703e6a0f32853053b9f7b949269b3569d3438f80b`.
The 24-scene LCD GRAM captures all match the native RGB565 images with zero
different pixels. The complete physical timing table is in
`evidence/material-report-o3-001/README.md` and the raw 24-effect cohort is
under `evidence/material-frames-o3-001/`.

The 30-minute `MATERIALSTRESS 1800` completed 10,940 frames with no errors;
heap integrity passed and free/largest heap were unchanged at 148,472 / 110,580
bytes. `MATERIALCHECK` and the post-stress `ID SELFTEST MEM MATERIALCHECK`
capture passed. The full baseline status is in [MATERIALS-001.md](MATERIALS-001.md).

The source and image revisions are preserved in `evidence/material-image-001/`.
The Draft/HOLD PR remains unmerged. Acid, the 26-scene materials extension,
portrait framing, and Delta-V world/cockpit work have since received separate
target builds and physical LCD qualification; detailed receipts follow below.
The exact-output optimization and 24 FPS plan is
[OPTIMIZATION-ROADMAP-001.md](OPTIMIZATION-ROADMAP-001.md); a five-hour Astra
strikeforce prompt is in
[ASTRA-STRIKEFORCE-PERFORMANCE-BRIEF.md](ASTRA-STRIKEFORCE-PERFORMANCE-BRIEF.md).
The separate playable tribute scope is
[DELTAV-FUNCTIONAL-FACSIMILE-001.md](DELTAV-FUNCTIONAL-FACSIMILE-001.md).

## Caustics and prismatic live textures — 2026-12-01

The CyberSand-inspired caustics and prismatic Moire kernels are registered in
the 26-effect gallery. Caustics reuses the existing 9,882-byte signal/nature
workspace; prismatic is stateless. Both have native host references, target
hashes, and matching LCD GRAM readbacks. The physically installed O3 image is
`evidence/material-caustics-prismatic-candidate-001/firmware-o3.bin`, SHA-256
`30cdaafd86caca8f97e09d8b046d7d3011926d4121476fc8e2d788dd49aa48b2`, source
digest `e77ab40b34d178212a552c3dc228adbf2f50a802c160ab2efd0b6baa23128fcb`.
The full source snapshot, O2/O3 images, serial evidence, exact LCD comparisons,
and row-4 O3 performance report are retained in that folder. Boot self-test,
memory, 26-effect hash checks, portrait checks, and heap integrity passed.

The one-versus-two-stream portrait steam A/B is under
`evidence/material-steam-stream-ab-candidate-001/`. Across 120 measured frames
per variant at 240×320 with row-4 DMA tiles, one stream reduced raster median
by 3.91% and full-frame median by 2.31%. The second plume disappears; the
remaining plume's detailed texture is retained. The two-stream default matches
its native reference exactly, and the normal default remains unchanged.

The requested plume-free full-screen smoke and steam variants are implemented
as `DEMO smoke-fullscreen portrait` and `DEMO steam-fullscreen portrait`.
Their O3 image was physically installed on the same MAC-verified CYD. Each live
scene ran for 20 seconds; boot/self-test, memory, default material hash, and
portrait checks passed. Frame-17 LCD GRAM readbacks are preserved in
`evidence/material-vapour-fullscreen-candidate-001/fullscreen-physical-audition-o3-001/`.
They show the intended fully populated field: smoke is dark and subdued, steam
is bright and densely textured. Matched row-4/8/16 O3 cohorts cover all 26
effects; row-4 has the best median completion time (7.99% faster than row-8,
9.65% faster than row-16). The 600-second row-4 stress completed 4,067 frames
with heap integrity intact, followed by passing reboot, self-test, memory,
material-hash, and portrait checks. Raw timing and stress evidence are retained
in `evidence/material-vapour-fullscreen-candidate-001/`.

A first frozen-field audition is retained in
`evidence/material-vapour-no-pan-candidate-001/`. It saves the roughly 116 ms
field preparation and improved full-frame service time by 38.2% for smoke and
37.8% for steam, while raster time did not get faster. The owner rejected that
visual treatment because it read as isolated sparkles without a swirl; its
timings remain historical and it is not the recommended no-pan rendering.

The corrected fixed-camera swirl is physically qualified in
`evidence/material-vapour-no-pan-swirl-candidate-002/`. It caches the base
field, animates a bounded two-axis coordinate warp in place, fades the warp at
the outer eight pixels, and suppresses soot/glint particles. O3 passed startup,
memory, all 26 default material hashes, portrait checks, and 3×40-frame timing
captures on COM28. Median full-frame time is 195,631 µs for smoke and 197,206 µs
for steam, 34.56% and 35.75% faster than their moving-field variants. Three
physical steam GRAM snapshots across ticks 17/77/137 changed 93.5% of pixels
between adjacent samples, confirming broad texture motion. The edge bands seen
in the first swirl image are removed. COM28 is left live on
`DEMO steam-fullscreen-no-pan portrait`.

## Delta-V world and cockpit candidate — 2026-12-01

The game world and cockpit are separate full-screen native-resolution scenes.
`DEMO deltav` shows the world-only trench, `DEMO cockpit` shows the standalone
cockpit, and `SNAP deltav 17` / `SNAP cockpit 17` capture each independently.
`PLAY deltav` runs the world with touch-drag steering, tap-to-fire, a brief
target removal on a successful shot, and collision recoil. `TOUCHCHECK` streams
normalized touchscreen points for calibration; the target CYD's XPT2046 is
configured on the separate VSPI pins CS 33, SCLK 25, MOSI 32, MISO 39.
`FLIGHTFRAMES` collects 3×40 frame samples per scene and separates raster,
submit/wait, completion interval, and heap observations.

The physical A/B sequence and evidence map are summarized in
[DELTAV-PHYSICAL-QUALIFICATION-001.md](DELTAV-PHYSICAL-QUALIFICATION-001.md).

The world renderer is allocation-free and direct-to-RGB565 tile based. It has a
perspective tunnel with four depth-ordered encounter types: a gate, a craft,
side-wall block, and overhang. It contains no cockpit, text, HUD, reticle,
scaling, or test-pattern overlay. The cockpit has its own direct renderer and
is not composited over the route. The Genesis Sonic Special Stage mechanics
research is recorded in
[SONIC-GENESIS-SPECIAL-STAGES-RESEARCH-001.md](SONIC-GENESIS-SPECIAL-STAGES-RESEARCH-001.md);
it remains a separate future scene direction.

The first O3 scene candidate was physically installed on COM28 after MAC
confirmation (`b8:bb:11:82:b2:24`). Its identity, source digest, firmware MD5,
self-test, memory report and native LCD screenshots are preserved under
`evidence/deltav-scenes-qual-o3-001/` and
`evidence/deltav-scenes-qual-o3-001-screens/`. Both screenshots match the host
RGB565 references exactly. The frame cohort measured the trench at 4.65 FPS
and the cockpit at 30.30 FPS. Trench raster computation consumed 88% of its
pipeline time; the cockpit was transfer limited. Heap free and largest-block
values were unchanged across the cohort. The original image was read back from
the board before replacement and is preserved at
`evidence/deltav-scenes-baseline-o3-001/`.

Optimization history is now physically measured. Exact quotient/remainder
perspective-ray stepping plus scanline-level encounter culling raised the world
from 4.65 to 6.53 FPS while preserving the frozen frame and crop outputs. A
packed 2-bit patch cache and per-row facet-width lookup then raised it to 6.70
FPS. That O3 image is installed and qualified; the board's previous scanline
image was read back first and preserved as
`evidence/deltav-scenes-scanline-o3-qual-001/firmware-readback-001.bin`
(SHA-256 `a4efe3e5ac49be7d07da2b825c7eea463d58509382cef5ffb7a23c117aae5b2f`).

For the packed-cache O3 image, LCD GRAM matches the host trench and cockpit
references with 0 differing pixels each. Reproducible 3×40 cohorts measured
6.70 FPS world (148.09 ms p50 pipeline, 121.76 ms raster, 26.23 ms DMA
submit/wait) and 29.41 FPS cockpit. Heap integrity passed; in mode 3 the flight
cohort held free heap at 148,896 bytes and largest block at 110,580 bytes before
and after, with a 53,412-byte minimum during the cohort. Captures, manifests and
timings are under `evidence/deltav-scenes-cache-o3-qual-001/`,
`evidence/deltav-scenes-cache-o3-001-screens/` and
`evidence/deltav-flight-frames-cache-o3-001/`. Candidate 001's package manifest
records its qualification.

The latest O3 source adds row-level projected geometry for the gate, craft and
solid encounters, moving their integer divisions out of the per-pixel loop.
After confirming the mission MAC and verifying the flash, candidate 002 passed
ID/provenance, `SELFTEST`, heap checks, and both LCD references with 0 differing
pixels. Three matched 3×40 cohorts each measured 7.63 FPS for the world
(130.10 ms p50 pipeline, 103.85 ms raster, 26.16 ms DMA submit/wait) and
30.30 FPS for the cockpit. The world rate is 13.9% above candidate 001 and 64%
above the initial world. A monitored 1,800.07-second `DEMO deltav` completed
without reset; post-run self-test and heap integrity passed. The active image
has source digest `23139a393e5d3498555f16c7faa27735b8e1162f4425a7a04ed86909ed391660`
and SHA-256 `bfa652a98b3b51fbb3afe681c2df43248a529717584829dc1c9dc3e39a63c838`.
Its exact build inputs are archived at
`evidence/deltav-scenes-target-candidate-002/source-snapshot.zip`; all physical
receipts, screenshots and frame cohorts are linked in that package manifest.
The subsequent tile sweep measured 8.33 FPS with 4-row tiles across three
cohorts, compared with 7.63 at 8 rows and 7.47 at 16. Mode 0 / 4 rows matched
mode 3 / 4 rows while retaining 3,320 more free bytes; the board is left
displaying `DEMO deltav` in mode 0 / 4 rows. The row/core measurements are
summarized in
`evidence/deltav-flight-frames-rowgeo-o3-rowsweep-summary.md`.
The ray-step proof remains available at `tools/verify_trench_ray_scanline.py`
and covers 351,540 full-row and crop cases.

Run `python tools/analyze_flightframes.py <capture-folder>` to reproduce each
timing table from raw `events.jsonl`. Touch calibration and play feel remain
open; the display-only world has repeated timing cohorts, a 4/8/16-row sweep,
and a 30-minute stability run.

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
