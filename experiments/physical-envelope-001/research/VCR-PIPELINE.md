# Visual Compute Renaissance — pipeline and multicore

**Changed-source physical qualification: NOT-RUN. Draft/HOLD.** The existing
core-0 worker now performs disjoint scalar-grid preparation rows, then
disjoint immutable RGB565 raster rows. This is portable scheduling with a
classic-ESP32 FreeRTOS adapter. No S3 SIMD, PSRAM, new framebuffer or server.

## Evidence and scope

PR #12 at `20dc3aafe921455482ca889df9d8e634eac41312` retains the
[physical oil qualification](../OIL-FLOW-QUALIFICATION.md): source
`1849515e88b6590e0f4641f05ca924766c6d9864`, image SHA-256
`723dccc6b36bceb983beef74970de66074096606486424253baf98d67b25acf2`.
Its MODE2/ROWS8 windows measured 26.7–26.8 ms preparation, 50.5 ms
interpolation/colour, 25.5 ms submission/wait, and 104.0 ms completion
including yield (9.615 software FPS). Oil stayed serial even in MODE3;
earlier compositor speedups did not establish an oil multicore gain.

153,600 payload bytes at 40 MHz require 30,720 microseconds of ideal wire
time: 32.552 full payloads/s before commands, gaps and scheduling. This
calculated bound is not panel scanout. Existing LCD and new VCRCOMPUTE
commands enable transfer-only and LCD-free changed-image measurements.

## Ownership and memory

The production two-tile scheduler is also the native ownership test subject.
It bounds dimensions to 320×240, strip height to sixteen, and retains two
320×16 RGB565 DMA tiles: **20,480 reserved bytes**. It adds no per-frame
allocation, queue or framebuffer. ROWS4/8/16 changes granularity without
changing that reservation.

A release-published stack job stays alive until the caller joins. The worker
release-publishes completion/timing, acquired by the caller before releasing
context. Preparation joins before finishOilFlow. Raster reads completed
state; workers never call the display driver. MODE3 needs one preparation
dispatch plus one per tile: 61/31/16 dispatches at ROWS4/8/16 for fresh grids.
Repeated cached frames omit preparation. MODE2 remains serial; MODE5's
historical background simulation remains independent.

An accepted submission borrows one tile; generation uses its peer. Every
borrow drains before another submission and before return. Failed submissions
borrow nothing; failed waits still release ownership. Native RGB565 conversion
stays in the typed Lovyan submission call. The native model tests in-place
conversion and failure paths. No target measurement yet selects an optimal
strip height or establishes a multicore speedup.

## Commands and timing

FLOWMODEL reference|exact|fast|rich selects the candidate. Legacy
FLOWCHECK/FLOWFRAMES and SNAP oil2/3/4 remain serial Reference controls.
VCRCHECK, VCRFRAMES, VCRCOMPUTE and SNAP vcr-oil2/3/4 use the selected model and
MODE2/3. Existing physical receipts do not qualify changed source.

| Tag | Scope |
| --- | --- |
| VTT | Preparation through completed tile pipeline |
| VTP | Preparation wall time including join |
| VTR | Reconstruction, palette and RGB565 raster wall time |
| VTS | Native conversion and LCD driver submission |
| VTW | Explicit waitDMA calls |
| VTO | Observed submission-to-release borrow, overlapping raster |
| VTI | Completion interval including yield and bounded witness |
| VTM | Caller useful preparation and raster |
| VTB | Worker useful preparation and raster |
| VTJ | Caller waiting for worker completion |

Overlapping scopes are not additive. VCRCOMPUTE calls no LCD operation and
records zero VTS/VTW/VTO and payload. Its bounded two-pixel witness runs after
VTT but before VTI. Full hashes repeat the selected worker/serial raster after
the measured window with immutable state; they are not the timed framebuffer.
SNAP vcr-oilN reads actual LCD GRAM. Neither hash measures optical scanout.

The benchmark uses 3 warmups and 3×40 frames per preset, retaining raw timing
grids, post-window hashes, active/reserved field bytes, heap integrity and
stack high-water. Failed preparation or mismatched model aborts. The legacy
flow controls also refuse to hash or display stale state after allocation
failure.

## Validation and owner controls

The scheduler test covers **180 cases**: seven strip heights, native threads
over disjoint rows, three generation/wire cost regimes, conversion, complete
image equality, guards, zero-LCD execution, invalid dimensions and
begin/submit/wait failures. Additional gesture controls cover startup-held
contact, tap/hold, noise, bounce and millisecond rollover. Actual oil-state
concurrency is tested against the frozen predecessor by the visual checker.
These tests model ownership, not ESP32 timing.

The actual-main fixture includes production `main.cpp` directly with narrow
Arduino/FreeRTOS/Lovyan API doubles. Native worker threads run real render
kernels; the fake LCD defers reads until wait and detects any write to a
borrowed tile. It executes 107 commands, 24 check cohorts, eight presented
timing cohorts and eight LCD-free cohorts (5,760 sampled host frames).
Seventy-two full oil frames and 252 compositor frames are compared with
independent serial raster output. Four injected task/allocation failures,
MODE5-to-MODE3 transitions and the actual owner tap/hold loop are checked.
The production `vcr_report` parser validates all forty successful VCR blocks.
API-model timers and heap counters are explicitly host/synthetic; none is
an ESP32 performance or heap result.

The compositor fixture caught an inherited presentation defect in PR #12:
variant 2 generated wire-order pixels but submitted a native `uint16_t*`.
With `setSwapBytes(true)`,
[LovyanGFX 1.2.32](https://github.com/lovyan03/LovyanGFX/blob/1.2.32/src/lgfx/v1/LGFXBase.hpp)
interprets that type as native RGB565. The matching `lgfx::swap565_t*` overload
now preserves the generated wire order. The fixture failed before this
one-line fix and passes all seven scenes, three variants, both modes, both
pipeline strategies and all three owner strip heights afterwards. The
mismatch entered in OILSLICK commit
[`6f1d35d2c3202546e52dee866c2e25fa206a89d3`](https://github.com/techrote/CYD-VISI0NS/commit/6f1d35d2c3202546e52dee866c2e25fa206a89d3)
and was inherited by the PR #12 base.

This does **not** invalidate the older PHYSICAL-ENVELOPE GRAM evidence:
its source `6fcfcf1470aae4e7e2391f145627c8aab01de56e` already used the
correct `swap565_t*` submission. The preserved
[MODE3/ROWS8 snapshot receipt](https://github.com/techrote/CYD-VISI0NS/blob/6f365d3208ccd9554582d96dd05c1834fe2a1b2d/experiments/physical-envelope-001/evidence/lcd-shots-core-dual-field/receipt.json)
uses SNAP, which selects compositor variant 2 with pipelining. All seven
compositor frame-17 captures therefore covered the packed-wire path, not
only a default native-color path. Their
[comparison](https://github.com/techrote/CYD-VISI0NS/blob/6f365d3208ccd9554582d96dd05c1834fe2a1b2d/experiments/physical-envelope-001/evidence/lcd-shots-core/comparison.json)
has zero RGB565 differences on firmware
`defa46cb7a1e567a10c057b9b23b79f0ee683f451e1adf880e699b713300bcdd`
(537,600 compositor pixels; 844,800 including masks). Those results remain
valid for that image. The later oil snapshots exercise separate native-RGB565
oil paths and do not requalify the compositor. This mission restores the
qualified submission type, but changed-source physical GRAM qualification
still remains NOT-RUN.

Build/run the actual-main fixture from this laboratory directory:

```sh
c++ -std=c++17 -O2 -pthread -DVLAB_HOST=1 -DVL_OIL_TEST_ALLOCATOR=1 \
  -Itools/vcr_main_model tools/vcr_main_check.cpp \
  src/lab_kernels.cpp src/life_bits.cpp src/composite_kernels.cpp \
  src/mask_kernels.cpp src/oil_kernels.cpp src/oil_flow.cpp src/visual_noise.cpp \
  -o /tmp/vcr-main-check
python3 tools/check_vcr_main.py --exe /tmp/vcr-main-check \
  --transcript /tmp/vcr-main-protocol.log
```

The runner also accepts `--native-log` for the separate oil oracle and writes
a validation JSON beside its transcript. It deliberately does not create a
physical capture receipt or a throughput report.

Only VLAB_RENAISSANCE auto-starts Exact/marbled-film, MODE3/ROWS8. Raw XPT2046
presence on independent SPI3 at 1 MHz needs no coordinate calibration.
Tap release cycles model; a hold of at least 0.8 seconds cycles preset.
Release debounce is 30 ms, presses under 40 ms are ignored, and startup-held
contact must first release. A transient 1.5-second label identifies selection.
Touch and labels run only between completed live frames, outside finite
benchmarks and GRAM capture. OWNER_SELECTION reports cumulative poll/overlay
cost and maximum poll duration. Physical touch and optical review are NOT-RUN;
serial controls remain available.

The native scheduler can be compiled with C++17, -O2, -pthread, -Wall,
-Wextra and -Werror. Address/undefined sanitizers add -O1 -g
-fsanitize=address,undefined -fno-omit-frame-pointer. In environments where
LeakSanitizer cannot run under ptrace, ASAN_OPTIONS=detect_leaks=0 disables
only leak detection; do not describe that as a leak test.
