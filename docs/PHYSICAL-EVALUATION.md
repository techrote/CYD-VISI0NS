# Windows and classic CYD evaluator

The candidate remains **Draft/HOLD**. Native correctness and target compilation are separate from physical CYD performance, display appearance, touch feel and endurance. Physical gates are **NOT-RUN** until the owner executes and retains a capture.

## Start with the native viewer

Download the Windows evaluator from the source-matched **Foundation qualification** Actions run. Extract it completely, then double-click `Open-Visions.cmd`. The executable is a native Win32 program and requires no Python or SDL installation for viewing.

| Input | Action |
|---|---|
| Left / right | Previous / next scene |
| P | Next of three presets |
| C | Next of eight palettes |
| Space | Pause / resume |
| R | Reset selected deterministic seed |
| H | Show / hide the compact CYD controls |
| Mouse drag in the visual | Adjust the two named scene parameters |
| Stationary hold and release | Pause / resume |
| S | Save `visions-screenshot.ppm` in the current folder |
| Escape | Close |

The gallery artifact contains `index.html`, all 48 preset PNGs, 16 animated previews, a contact sheet and exact seeds/frame hashes. Open `index.html` locally. The GIF playback cadence is a preview convention; it is not measured CYD FPS.

The Windows command-line executable also supports:

```powershell
.\visions.exe list
.\visions.exe render --scene gate --preset 1 --frames 240 --out gate.ppm
.\visions.exe benchmark --samples 120 --warmup 30 --out host-benchmark.csv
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

## Explicit application-only installation

The provided installer writes only the application at `0x10000`. It checks the expected MAC, chip/flash identity, image checksum and exact existing partition table, then saves a full 4 MiB backup before any write. It verifies the programmed application afterward. It does not write a bootloader, partition table or eFuses.

Run this only when you have chosen to install this candidate on that identified CYD:

```powershell
.\.venv\Scripts\python.exe tools\evaluate.py flash-app `
  --port COM7 --board ESP32-2432S028R `
  --expected-mac aa:bb:cc:dd:ee:ff `
  --package . --backup C:\CYD-Backups\visions-foundation-first
```

Substitute the actual recorded MAC; the backup directory must be new. Keep the backup private because it may contain data from the previous firmware. If the existing partition table differs, the tool stops without writing. The included bootloader and partition image are reproducibility artifacts; replacing system images is a separate owner-authorized installation decision. The app-only path is compatible only with the matching single 3 MiB app layout described by `partitions.csv`.

Press RESET after a successful verified application write. The instrument opens GATE with controls visible. Allow a few seconds for its geometry initialization. A fatal startup allocation/display error is shown on the LCD and serial output; it is not silently downgraded to an incomplete scene.

## Physical interaction pass

Check that the picture is upright and colour order is plausible. Test all four touch corners and X/Y drag direction; the initial raw calibration is inherited, not physically calibrated for every board. A tap shows controls; left/right header buttons select scenes, centre header changes preset, and the bottom row changes palette, pause/play, reset and hide. Check long-press pause and BOOT overlay toggling.

Cycle every specimen and all three presets. Inspect thin lines, dark gradients, tunnel centres, cellular edges and moving fine detail for tearing, flicker, aliasing or unstable colours. Try the parameter extremes and rapid changes. Pause, change palette, reset and return to each stateful scene. Long visual evolution is especially useful for MORPHOGEN, ORGANISM, FEEDBACK and FLOWFIELD.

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
| `portfolio` | All 16 scenes × three presets |
| `display` | Four representative scenes × seven scanline/strip/core configurations |

Every window has 30 excluded warmups, the requested exact number of samples, a reset deterministic seed, fixed parameters and one model step per presentation. The cap is removed, but a cooperative scheduling yield remains. No claims about 60 real simulation steps per second follow from the model timestep.

After collection, the target dumps samples from fixed storage. This can take several seconds at 115200 baud. Do not press controls during a timed window. Benchmark boundaries cancel queued gestures and require a release before touch is rearmed. Failed, incomplete or malformed streams remain failures; raw serial bytes and every complete retained window stay in the capture directory.

The analyser reports p50/p95/p99/max phase times, actual interval-derived present rate, heap minima, largest contiguous block, and tick-sampled per-core occupancy when available. Submission, DMA wait and parallel render durations overlap in specific ways: do not simply add every column. These are software timings, not measured LCD scanout or physical contact-to-photon latency.

## Kernel laboratory and direct control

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
bench 96
kernels 31
pause 1
reset
help
```

`pipeline` accepts 1, 4, 8 or 16 rows; 1 is the blocking scanline reference. `parallel 1` enables the persistent second-core row worker; allocation failure retains serial operation and emits an error. The worker remains allocated when disabled, so compare actual heap receipts rather than assuming its reservation disappears.

`kernels 31` releases the active scene, runs numerical gates and portable reference/optimised cases using the same workspace, emits chronological samples after each case, then reconstructs the previous scene from its seed. It is an explicit laboratory operation and restarts visual history. The timer has microsecond resolution even though output values are expressed in nanoseconds. This suite includes negative alternatives; a host advantage does not imply an ESP32 advantage.

## Endurance and owner gate

After finite captures, run a varied scene rotation for at least 30 minutes, revisit the most demanding scenes and repeat a quick capture. Compare free heap, largest block, stack high-water marks, resets and touch behaviour against the first cohort. Keep source/image identity and physical conditions with the evidence.

Acceptance remains separate: target build, native numerical tests, native visual inspection, physical performance, physical appearance, touch feel and endurance. Merge requires explicit owner acceptance. No result in this guide pre-asserts a physical pass.
