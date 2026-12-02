# CYD Vision Lab: Physical Envelope 001

This checkout's current continuation is the
[CyberSand inspired materials gallery](MATERIALS-001.md), followed by the
finished [oil side mission](OIL-FLOW-QUALIFICATION.md), with the original
[preserved iridescent-band specimen](IRIDESCENT-BANDS-001.md) plus three
CyberSand-style live presets. Its exact installed image and physical results
are recorded separately from the inherited lab checkpoint below. Portable
models are indexed in the [shader reference cards](research/shader-reference/INDEX.md).
The baseline physical qualification, measured follow-up experiments and Astra
brief are in [HANDOVER.md](HANDOVER.md),
[OPTIMIZATION-ROADMAP-001.md](OPTIMIZATION-ROADMAP-001.md), and
[ASTRA-STRIKEFORCE-PERFORMANCE-BRIEF.md](ASTRA-STRIKEFORCE-PERFORMANCE-BRIEF.md).
The native-resolution playable tribute is scoped in
[DELTAV-FUNCTIONAL-FACSIMILE-001.md](DELTAV-FUNCTIONAL-FACSIMILE-001.md).

This is an isolated, graphics-only PlatformIO project for characterising the
classic ESP32 CYD. It is independent of the main application firmware and the
VISIONS foundation branch.

## Preparation status

The inherited physical-envelope and OILSLICK checkpoints and the 24-scene
materials baseline are physically qualified on COM28. The native-resolution
Delta-V world and standalone cockpit renderers now have separate `DEMO` and
`SNAP` commands; `PLAY deltav` adds touch steering, tap-fire and collision
recoil. `FLIGHTFRAMES` separates raster, DMA submit/wait, completion intervals,
and heap for both scenes. O2 and O3 target images compile and are preserved in
`evidence/deltav-scenes-target-candidate-001/`. These scenes and per-scene
portrait framing still need LCD GRAM and physical input qualification. The
24-scene baseline evidence remains recorded in `HANDOVER.md` and
`MATERIALS-001.md`.
The initial build and 8 MHz readback captures in `evidence/validation-01` and
`validation-02` are diagnostic history and are not final performance results.
The final firmware uses 40 MHz writes and conservative 4 MHz reads.

The owner-designated COM28 CYD was positively identified by esptool as an
ESP32-D0WD-V3 revision 3.1 with 4 MB flash. Only COM28 has been opened.
The donor pin configuration is attributed in `NOTICE.md`. This isolated
continuation is on branch `lab/cyd-materials-001`; it leaves the VISIONS
foundation integration branch untouched.

## Build

From this directory:

```powershell
pio run -e cyd-lab-o2
pio run -e cyd-lab-o3
pio run -e cyd-materials-o2
pio run -e cyd-materials-o3
```

Both use PlatformIO Espressif32 7.1.3, Arduino-ESP32 core 2.0.17,
Xtensa-ESP32 toolchain 8.4.0, and LovyanGFX 1.2.32. `cyd-lab-o2` is the
baseline. `cyd-lab-o3` changes the application-source compiler optimization level, allowing
the same workloads to compare the normal `-O2` build with application `-O3` (driver/framework remain O2). The firmware
does not change the CPU clock, enable Wi-Fi/Bluetooth, start audio/I2S, assume
PSRAM, or use S3-only vector instructions.

The built image is for the identified 4 MB flash device and uses the standard
`esp32dev` target with a large application partition. Upload flags are set to
`no_reset` because COM28 required a manual BOOT/reset sequence to enter the
loader. Use the documented manual BOOT/reset sequence for a later reflash.

## Serial commands in the built image

The board starts idle. Open a 115200 baud serial connection and send one command per line:

| Command | Workload |
| --- | --- |
| `STOP` | Stop demo and release its state; return to idle |
| `SELFTEST` | Life equivalence, oscillator error, RGB565 DMA/readback and heap integrity |
| `ID` | Chip, clock, flash, PSRAM API value, display profile, and build optimization |
| `MEM` | Heap capability snapshots, largest-block allocation probes, a bounded 32 KiB fragmentation pattern, and heap integrity |
| `KERNELS` | 11 compute kernels at two sizes, 3 repetitions, 256 timed samples each |
| `LCD` | Full-frame RGB565 transfer across 13 strip heights using synchronous and explicit DMA calls |
| `PARTIAL` | Centered DMA updates at six rectangle sizes |
| `SCENES` | Plasma, interference, cellular, and feedback full frames; blocking and compute/DMA pipeline paths |
| `CORES` | LUT RGB565 field generation on one core and on two cores, with worker creation outside timed samples |
| `SCROLL` | ILI9341 `VSCRDEF` / `VSCRSADD` command timing and visible scroll demonstration in portrait mode |
| `STRESS seconds` | Continuous four-scene rotation with heap and frame-rate checkpoints, up to 2 hours |
| `DEMO name` | Leave one procedural scene running on the display |

The materials extension retains oil and adds a 26-effect gallery,
`MATERIALCHECK`, `MATERIALFRAMES`, `MATERIALSTRESS seconds`, and
`SNAP <material> [tick]`. `DEMO materials` rotates through every effect for
five seconds. Signal, nature, and caustics share one 9,882-byte internal field
workspace, allocated lazily on first use; prismatic is stateless.
`MATERIALCHECK` reports the workspace alongside the active cache payload.

`KERNELS` returns per-sample timings, not only summaries. Each case uses three
warmups and 256 timed steps. Allocation, initialization, and output checks are
outside the timed interval; a 1 ms yield is also outside each interval. The
suite includes direct `sinf` field generation, Q15/LUT field generation,
indexed and packed-4 palette expansion, RGB565 blending, float and fixed-point
oscillators, byte and packed cellular stencils, and a feedback stencil.

`LCD` uses a precomputed RGB565 pattern, so its timings isolate the selected
display call path from field generation. It includes the full frame's start,
strip transfers, DMA wait, and end-write. `SCENES` separately includes field
generation and the displayed frame; its pipeline path computes each next
buffer while the previous DMA transfer is pending. Serial output is emitted
after the measured work.

The test suite emits `BEGIN`/`END`, summary records, and raw sample records.
Host capture and analysis tools will preserve the source revision, compiler
profile, firmware SHA-256, serial stream, and derived tables once the physical
campaign is cleared to proceed.

## Source layout

- `src/main.cpp` contains the ILI9341 setup, bounded measurement runners,
  allocator probes, serial protocol, core comparison, and visible demos.
- `src/lab_kernels.h` and `src/lab_kernels.cpp` contain the reusable scalar
  kernels. They do not depend on the application or its audio/network layers.
- `platformio.ini` defines separate `-O2` and `-O3` profiles.

The display driver pin map was checked against the historical CYD HAL and
`Panel_ILI9341_2` profile. In LovyanGFX 1.2.32, its `scroll()` convenience
method performs a software rectangle copy; the lab therefore sends the
ILI9341 scroll registers directly for the hardware-scroll experiment.


## Measurement interpretation

- Source digest and sketch MD5 are emitted by `ID`. Host capture checks the
  running MD5 against the local O2 firmware before accepting any command.
- `FRW` reports submission plus explicit waiting, not pure DMA duration.
  `FRC` is generation plus simulation. These overlapped intervals are not
  additive CPU utilization and do not establish per-core occupancy.
- Scene checksums cover the **last 320x16 RGB565 tile (10,240 bytes)**.
- Each timed LCD/partial/scene sample is followed by a 1 ms scheduler yield,
  outside its timer. Stress yields once per frame and includes that in its
  wall-clock average FPS. No panel scanout or touch-to-photon timing is claimed.
- Nearest-rank p99 in firmware records with fewer than 100 samples is effectively
  a sample maximum; host analysis suppresses p99 until pooled n >= 100.
- Kernels use identical byte/packed Life states and fixed seeds for repeated
  trials. Packed Life is scalar bit extraction, not an optimized bit-parallel
  implementation. Float direct plasma and LUT plasma have different quantization
  and amplitude; treat their speed comparison as a quality tradeoff.
- The single/dual core comparison is compute-only over 320x64 pixels, not a
  displayed full-frame speedup. Worker setup is excluded, notification/join is
  included. Runtime reports core placement and raw samples.
- `SCROLL` exercises controller registers in portrait coordinates. Command
  completion is measured; visible scroll quality still requires owner inspection.
- `MEM` allocation probes deliberately lower lifetime heap minima. Record each
  cohort's command order; these minima are not application steady-state budgets.
- Long endurance, physical visual acceptance and primary-renderer recommendations
  remain the Luna campaign's work. Readback and finite smoke checks do not replace it.


## OILSLICK-001 Draft/HOLD extension

Oil experimentation is isolated in `cyd-oil-o2` / `cyd-oil-o3`; the qualified `cyd-lab-*` image identities remain unchanged. Commands: `OILCHECK`, `OILFRAMES`, `OILSTRESS [seconds]`, `DEMO oil`, and `SNAP oil [frame]`. See [OILSLICK-001.md](OILSLICK-001.md). Physical/visual acceptance remains open.
