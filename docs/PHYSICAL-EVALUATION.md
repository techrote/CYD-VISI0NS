# Windows and classic CYD evaluator

The candidate remains **Draft/HOLD**. Native correctness and target compilation are separate from physical CYD performance, display appearance, touch feel and endurance. Physical gates are **NOT-RUN** until the owner executes and retains a capture.

## Start with the native viewer

Download the combined owner evaluator from the source-matched **Foundation qualification** Actions run. Extract both the Actions artifact wrapper and the contained CYD-VISI0NS ZIP completely, then double-click `Open-Visions.cmd`. The executable is a native Win32 program and requires no Python or SDL installation for viewing. `Open-Gallery.cmd` opens the local gallery. The package includes corresponding firmware, source, dependency notices and qualification receipts.

Before creating a virtual environment, screenshots or captures in that folder, you can verify the pristine extraction with `python tools/verify_delivery.py` using Python 3.10 or newer. This offline command uses only the standard library, hashes every delivered file and checks the Windows execution, five-file rebuild and gallery/browser receipt bindings. It does not execute a binary or contact hardware. It checks consistency with the supplied source and receipts; use the source-matched repository CI run as the artifact's provenance. Later added files are intentionally reported as an inventory mismatch, so retain an untouched extraction for repeat verification.

| Input | Action |
|---|---|
| Left / right | Previous / next scene |
| P | Next of three presets |
| C | Next of eight palettes |
| Space | Pause / resume |
| R | Reset selected deterministic seed |
| H | Show / hide the compact CYD controls |
| M | Switch MORPHOGEN precision or FLUID dye transport, restarting the same seed |
| Mouse drag in the visual | Adjust the two named scene parameters |
| Stationary hold and release | Pause / resume |
| S | Save a pixel-exact `visions-screenshot.bmp` in the current folder |
| F11 | Enter / leave fullscreen |
| F1 | Show all controls and model-switching help |
| Escape | Close |

The current 19-scene gallery contains `index.html`, 57 preset PNGs, 19 lossless animated WebP previews, a contact sheet and exact seeds/frame hashes. Open `index.html` locally. Animation preserves the renderer’s RGB colours exactly. Each clip records its warmup and stride: ordinary clips sample four 60 Hz model steps with a 66/67/67 ms cadence; EXCITABLE samples five steps to avoid aliasing its four-state cycle. ORGANISM shows early growth before its finite population cap. These are model-time samples, not measured CYD FPS.

The gallery respects reduced-motion preferences and offers a motion/stills switch. CI opens the extracted HTML directly in Chromium, checks that local images load, exercises that switch and records desktop/mobile screenshots. `experiments/temporal/` contains chronological thumbnails and successive-frame RGB differences from actual recorded clips. Those statistics exclude the loop reset and help direct visual review; they do not grade aesthetic quality or establish physical flicker freedom.

The Windows command-line executable also supports:

```powershell
.\visions.exe list
.\visions.exe render --scene gate --preset 1 --frames 240 --out gate.ppm
.\visions.exe render --scene morphogen --preset 2 --frames 600 --compute 1 --out morphogen.bmp
.\visions.exe render --scene morphogen --model float --preset 2 --frames 600 --out morphogen-float.bmp
.\visions.exe render --scene fluid --model first-order --preset 1 --frames 600 --out fluid-first-order.bmp
.\visions.exe benchmark --samples 120 --warmup 30 --out host-benchmark.csv
.\visions.exe benchmark --scene morphogen --model float --samples 120 --out morphogen-float.csv
```

## Hardware profile

Use an original **ESP32-2432S028R** with classic dual-core ESP32, 4 MiB flash, resistive XPT2046 touch and an ILI9341 LCD. This image is not for ESP32-S3 CYDs, capacitive-touch boards, ST7789 variants or arbitrary pin-compatible-looking boards. Confirm the board from its PCB/panel identity as well as the ROM chip readout. A COM number alone does not identify it.

| Function | Configuration |
|---|---|
| CPU / flash | 240 MHz / 40 MHz, DIO |
| LCD | SPI2, 40 MHz write; 320×240, rotation 5, RGB565 |
| LCD pins | SCLK14, MOSI13, MISO12, DC2, CS15, reset not connected |
| Backlight | GPIO21 |
| Touch | VSPI SCLK25, MOSI32, MISO39, CS33; library rotation 0 |
| BOOT | GPIO0, debounced overlay toggle |
| PSRAM | Not required or requested |

No hardware was flashed during mission development. There is no automatic upload step in CI or the viewer.

## Prepare the Python capture tools

Use Python 3.12 on Windows and open PowerShell in the extracted firmware evaluator:

```powershell
py -3.12 -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r tools\requirements-evaluator.txt
.\.venv\Scripts\python.exe tools\evaluate.py ports
.\.venv\Scripts\python.exe tools\evaluate.py identify --port COM7
```

Replace `COM7` with the selected port. `identify` resets that selected board into its ROM loader and reads its classic ESP32 MAC; it does not write flash. Record the MAC printed by the tool and independently confirm the CYD PCB/panel variant. Press the board's RESET button afterward to return to its installed firmware.

## Explicit installation choices

The app-only installer writes the application at `0x10000`. It checks the expected MAC, chip/flash identity, image checksum and exact existing partition table, then saves a full 4 MiB backup before any write. It verifies the programmed application afterward. This path does not write a bootloader, partition table or eFuses.

Run this only when you have chosen to install this candidate on that identified CYD:

```powershell
.\.venv\Scripts\python.exe tools\evaluate.py flash-app `
  --port COM7 --board ESP32-2432S028R `
  --expected-mac aa:bb:cc:dd:ee:ff `
  --package . --backup C:\CYD-Backups\visions-foundation-first
```

Substitute the actual recorded MAC; the backup directory must be new. Keep the backup private because it may contain data from the previous firmware. If the existing partition table differs, the tool stops without writing. The app-only path is compatible only with the matching single 3 MiB app layout described by `partitions.csv`.

For a first installation from a different layout, the owner can explicitly select the full candidate installation:

```powershell
.\.venv\Scripts\python.exe tools\evaluate.py flash-full `
  --port COM7 --board ESP32-2432S028R `
  --expected-mac aa:bb:cc:dd:ee:ff --allow-system-images `
  --package . --backup C:\CYD-Backups\visions-foundation-full-first
```

This deliberately replaces the bootloader at `0x1000`, partition table at `0x8000`, OTA-selection metadata at `0xe000` and application at `0x10000`. The different layout can make previous applications/data inaccessible, so the tool requires the explicit `--allow-system-images` flag, verifies all image hashes/regions, records the chip identity, saves and hashes a complete 4 MiB backup, and rechecks identity before writing. It verifies every selected image afterward. It never writes eFuses or requests a global flash erase. `installation.json` records the exact operation and whether verification succeeded; a failed operation remains a failure with its backup retained. These owner-operated paths have source-level tests with fake devices; physical installation remains NOT-RUN in mission evidence.

Press RESET after a successful verified application write. The instrument opens GATE with controls visible. Allow a few seconds for its geometry initialization. A fatal startup allocation error is shown on the LCD when available and on serial output. `status`, `help` and `stop` remain responsive after an early display or allocation failure; status retains `ready:false` and its failure reason. The capture tool rejects that state before attempting a performance window.

## Physical interaction pass

Check that the picture is upright and colour order is plausible. Test all four touch corners and X/Y drag direction; the initial raw calibration is inherited, not physically calibrated for every board. A tap shows controls; left/right header buttons select scenes, centre header changes preset, and the bottom row changes palette, pause/play, reset and hide. Check long-press pause and BOOT overlay toggling.

Cycle every specimen and all three presets. Inspect thin lines, dark gradients, tunnel centres, cellular edges and moving fine detail for tearing, flicker, aliasing or unstable colours. Try the parameter extremes and rapid changes. Pause, change palette, reset and return to each stateful scene. Long visual evolution is especially useful for MORPHOGEN, ORGANISM, FEEDBACK and FLOWFIELD.

Gallery cards show their curated palette index and deterministic seed. Match those settings when comparing the panel with a gallery image; the automated measurement plans deliberately use palette 0 for consistent workloads. Match the recorded warmup/model-step count as well when comparing an evolving simulation.

Scene initialization and initial warmup are synchronous. MORPHOGEN, ASHFIRE, RETICULUM and FEEDBACK perform substantial bounded warmups before accepting the next touch or serial command; `compute 1` does not accelerate this stage. Record `transition_us`, check that input resumes after each transition, and retain any reset/watchdog output. Native lifecycle completion does not establish physical transition latency or watchdog headroom.

Known endurance limitation: GATE and FEEDBACK retain a third-rate oscillator derived from a wrapping 32-bit phase. Their startup phase is bounded to 16 bits, but continuous multi-day operation can expose a visual phase jump. FLUID's analogous arbitrary-seed defect is corrected and independently tested; this does not qualify every scene for indefinite replay. Record long-run discontinuities separately from crashes, transfer faults and resets.

Record anything that differs from the native gallery, including panel inversion, calibration offsets, stalls, touch delay or boot resets. The native preview cannot certify these physical properties.

## Finite performance capture

Close other serial monitors. These commands operate on already installed firmware and do not flash or reset it. The evaluator checks source identity against the package manifest and the supplied board MAC.

```powershell
.\.venv\Scripts\python.exe tools\evaluate.py capture `
  --port COM7 --expected-mac aa:bb:cc:dd:ee:ff `
  --plan quick --samples 96 --out captures\quick-01
.\.venv\Scripts\python.exe tools\analyse_capture.py captures\quick-01
```

| Plan | Matched workload windows |
|---|---|
| `quick` | Six representative scenes, preset 0, eight-row serial strips |
| `portfolio` | All 19 scenes × three presets |
| `endurance` | Three complete portfolio cycles with identical eight-row serial workloads; compare replay and memory on every revisit |
| `display` | Four representative scenes × seven scanline/strip/core configurations |
| `transport` | Three scenes × three strip sizes × both core modes × window/continuous streaming |
| `damage` | KALEIDO, ORGANISM and ATTRACTOR × three presets × full/conservative partial transfer |
| `compute` | MORPHOGEN, RETICULUM and FLUID defaults × three presets × serial/parallel simulation × serial/parallel rendering; 36 windows |
| `models` | MORPHOGEN Q15/FP32 and FLUID corrected/first-order × three presets × serial/parallel rendering and supported simulation choices; 42 windows (FP32 chemistry keeps serial simulation) |

Every window has 30 excluded warmups, the requested exact number of samples, a reset deterministic seed, fixed parameters and one model step per presentation. The cap is removed, but a cooperative scheduling yield remains. No claims about 60 real simulation steps per second follow from the model timestep.

After collection, the target dumps samples from fixed storage. This can take several seconds at 115200 baud. Do not press controls during a timed window. Benchmark boundaries cancel queued gestures and require a release before touch is rearmed. Failed, incomplete or malformed streams remain failures; raw serial bytes and every complete retained window stay in the capture directory.

The analyser reports p50/p95/p99/max phase times, actual interval-derived present rate, generated/transmitted pixel counts, submission counts, heap minima, largest contiguous block, and tick-sampled per-core occupancy when available. It validates the authoritative benchmark-start configuration, exact request IDs and raw sample count, rejects telemetry loss or intervening commands, and checks fullscreen pixel workloads. Submission, DMA ownership, DMA wait and parallel render durations overlap in specific ways: do not simply add every column. These are software timings, not measured LCD scanout or physical contact-to-photon latency.

The `endurance` plan also exercises scene reconstruction repeatedly. Its analyser groups matching post-window states and reports first/last/minimum free heap, largest block, stack high-water marks and observed decreases, including intermediate dips that later recover. Review decreases against lazy driver/worker allocation and fragmentation; the tool does not label every decrease a leak or claim that a finite stable run proves leak freedom. Transition costs are retained per window. This is a finite automated companion to longer visual endurance review.

Each completed window also supplies state and complete software-frame hashes. The frame oracle rerenders into an existing strip after timed samples and DMA completion, so its cost is excluded from performance and CPU occupancy. It is a software expectation, not a readback of LCD memory or an optical capture. Within one numerical model, matched workloads must retain exactly the same state and frame across pipeline, transport and worker choices; a mismatch preserves its window and fails the cohort. Q15/FP32 trajectories and cross-compiler floating-point agreement use separate numerical/visual comparisons rather than identical-state assertions.

## Kernel laboratory and direct control

Capture the numerical and timing cohort with the same board/source checks:

```powershell
.\.venv\Scripts\python.exe tools\evaluate.py kernels `
  --port COM7 --expected-mac aa:bb:cc:dd:ee:ff `
  --repetitions 31 --out captures\kernels-01
```

This retains every named numerical gate, all 23 matched workloads and every chronological observation. Validation enforces the fixed workload sizes, representation descriptions and numerical tolerances, checks hashes between equivalent-layout exact alternatives, and recomputes the upper median, nearest-rank p95 and maximum from raw samples. Packed-versus-byte Life and particle layout hashes are intentionally distinct; their numerical gates compare decoded values. `kernels.json` preserves success/failure and scene restoration separately; `serial.raw` retains the received stream. Zero-duration samples can be valid at the declared one-microsecond timer resolution.

A serial terminal at 115200 baud can send one command per line:

```text
status
scene gate
preset 1
palette 2
params 0.35 0.70
hud 0
cap 0
pipeline 8
parallel 0
compute 0
transport window
damage 0
bench 96
kernels 31
pause 1
reset
help
```

`pipeline` accepts 1, 4, 8 or 16 rows; 1 is the blocking scanline reference. `parallel 1` enables the persistent second-core row worker; allocation failure retains serial operation and emits an error. The worker remains allocated when disabled, so compare actual heap receipts rather than assuming its reservation disappears.

`compute 1` shares simulation rows across that same worker for MORPHOGEN's chemical microsteps, RETICULUM's trail diffusion and both FLUID models' advection/projection stages. It is independent of `parallel`, which controls rendering. The updates finish before rendering begins, use the same persistent arrays, and preserve exact serial state and pixels. RETICULUM's interacting particles and FLUID's forcing retain their deterministic serial order. FP32 MORPHOGEN and the other scenes retain their existing serial update. Both controls default to 0 pending physical comparisons. FLUID requires 24 or 25 synchronous row dispatches per update and regressed in the retained native timing cohort. Native commands accept `--compute 1` for the corresponding host experiment; host timings do not establish target benefit.

After `scene morphogen`, `model q15` selects the rounded fixed-point engine and `model float` selects the complete FP32 alternative. Both retain the same 112×84 grid and 84,672-byte arena. The float engine reuses its appearance storage as temporary rows during chemistry and runs that dependent update serially; `parallel 1` can still share its later rasterisation. `model default` returns to Q15. Selection restarts the current seed, while preset/reset and the kernel laboratory preserve the selected model. The native viewer's M key offers the same comparison. This is one specimen with two numerical implementations, not an extra portfolio entry.

After `scene fluid`, `model maccormack` selects the bounded corrected dye transport and `model first-order` selects the retained semi-Lagrangian method. Both use 79,872 bytes with identical velocity/pressure resolution. Corrected dye reuses an existing work plane and limits overshoot to the original departure neighbourhood. In the Thermal plumes preset, dye also drives buoyancy, so changes in transported dye can change later velocity; the other two presets isolate transport quality with matching velocity. Both default to serial updates and optionally share advection/projection rows through `compute 1`; parallel rasterisation remains independently selectable. Both preserve selection through reset/preset/laboratory reconstruction and are selectable with M in the Windows viewer. Model aliases belonging to a different specimen are rejected.

`transport stream` sets one full-screen LCD address window and sends contiguous bands. `transport window` submits independent rectangles and is the default. `damage 1` enables conservative partial updates for scenes that explicitly supply changed bounds and skips unchanged paused images; other scenes still refresh fully. Damage requires window transport and 4/8/16-row strips. Incompatible combinations return an error. Compare transmitted pixels as well as presentation time.

`kernels 31` releases the active scene, runs numerical gates and portable reference/optimised cases using the same workspace, emits chronological samples after each case, then reconstructs the previous scene from its seed. It is a finite synchronous laboratory operation: display/simulation and touch interaction pause, and `stop` is not processed until the operation returns. It restarts visual history while retaining preset, seed, controls and pause state. UART driver buffering is disabled and an explicit bounded TX-completion barrier separates output from timed work. A barrier or scene-restoration failure remains a failed capture. This suite includes negative alternatives; a host advantage does not imply an ESP32 advantage.

Direct commands can use an optional decimal request prefix such as `@123 status`. The finite evaluator uses these IDs to reject stale replies. The parser rejects overflowing numbers, nonfinite parameters, embedded control bytes and extra tokens. `status` also emits correlated `touch_status` and `resource_status` records: software acquisition/dispatch observations, live allocator block sizes, benchmark storage and parallel simulation support. Driver/RTOS allocations are additional. No firmware status field establishes a measured physical touch latency.

## Endurance and owner gate

After finite captures, run a varied scene rotation for at least 30 minutes, revisit the most demanding scenes and repeat a quick capture. Compare free heap, largest block, stack high-water marks, resets and touch behaviour against the first cohort. Keep source/image identity and physical conditions with the evidence.

Acceptance remains separate: target build, native numerical tests, native visual inspection, physical performance, physical appearance, touch feel and endurance. Merge requires explicit owner acceptance. No result in this guide pre-asserts a physical pass.
