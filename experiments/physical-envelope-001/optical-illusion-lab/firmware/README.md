# Optical illusion CYD audition firmware

This is a separate, native-resolution audition build for the 18 host-checked
scenes in this lab. It does not modify the shared PFX sources or PlatformIO
configuration. The LCD shows only the selected effect: no labels, UI, text,
test patterns, scaling, audio, or network code.

## Scenes

The default boot starts an automatic tour. It advances through each scene and
prints its ID/name over serial only. Geometric, motion, and shader scenes
receive an 8-second slot; contrast scenes receive 16 seconds so the
luminance/inversion cycle can complete. The default `invert_mix` scene uses the full 0–255 blend,
so black and white exchange values through the neutral-gray midpoint.
`PLAY,OFF` freezes the tour and its phase for controlled audition or
benchmarking.

| ID | Name | Source pack |
|---:|---|---|
| 0 | `cafe_wall` | geometric |
| 1 | `zollner` | geometric |
| 2 | `poggendorff` | geometric |
| 3 | `moire_bitplanes` | geometric |
| 4 | `luminance_drift` | motion |
| 5 | `radial_sequence` | motion |
| 6 | `counterphase_moire` | motion |
| 7 | `cafe_wall_shear` | motion |
| 8 | `invert_mix` | contrast-inversion |
| 9 | `scintillating_grid` | contrast-inversion |
| 10 | `simultaneous_contrast` | contrast-inversion |
| 11 | `cornsweet_edge` | contrast-inversion |
| 12 | `silk_flow` | shader flow |
| 13 | `braided_currents` | shader flow |
| 14 | `pool_caustics` | shader caustics |
| 15 | `turbulent_marble` | shader caustics |
| 16 | `liquid_crystal` | shader optics |
| 17 | `thin_film_moire` | shader optics |

All output is 320×240 RGB565. Two 16-row internal DMA tiles use 20,480 bytes
total. The transfer path generates the next tile while the previous tile's LCD
DMA is active. The firmware does not change the CPU clock; it uses the board's
normal 240 MHz runtime and the established 40 MHz ILI9341 SPI write clock.
The current optimization candidate can split each 16-row tile into two 8-row
halves and render them on the two classic ESP32 cores. `SET,CORES,1` and
`SET,CORES,2` select single- or dual-core generation for a matched A/B without
changing pixel quality or display format; `STATUS` and `BENCH` report the
active count. The second-core task is pinned to core 0 and uses a 4 KB stack.

## Build and provenance

From this directory, rebuild both profiles and write raw build logs plus a
machine-readable provenance manifest:

```powershell
python tools/build_and_manifest.py
```

The O3 environment applies `-O3` to source translation units; the final
firmware hashes, linker size, compiler/platform versions, and embedded source
digest are recorded in `results/build-manifest.json`, with compiler output in
`results/build-o2.log` and `results/build-o3.log`. `tools/identity.py` hashes
the local firmware sources and all six external kernel packs into
`ILLUSION_SOURCE_DIGEST`.

Install only the reviewed application image using the existing guarded
application-only flasher from `experiments/physical-envelope-001`:

```powershell
python tools/flash.py --profile O3 `
  --firmware experiments/physical-envelope-001/optical-illusion-lab/firmware/.pio/build/cyd-illusion-o3/firmware.bin `
  --log experiments/physical-envelope-001/optical-illusion-lab/firmware/flash.log
```

The flasher verifies COM28's mission MAC before writing the app partition at
`0x10000`. The packaged O3 image is
`experiments/physical-envelope-001/evidence/optical-illusion-lab-001/firmware-o3.bin`;
its expected hash and embedded source digest are recorded in that bundle's
`build-manifest.json`.

## External control

The line protocol is serial-only and never draws controls on the LCD. The
provided Python sender explicitly holds DTR/RTS low before opening the port to
avoid invoking the board's auto-reset circuit.

```powershell
python tools/illusion_control.py --port COM28 status
python tools/illusion_control.py --port COM28 select 8
python tools/illusion_control.py --port COM28 set mode augment
python tools/illusion_control.py --port COM28 set strength 255
python tools/illusion_control.py --port COM28 set hue 64
python tools/illusion_control.py --port COM28 set cores 2
python tools/illusion_control.py --port COM28 set phase 256
python tools/illusion_control.py --port COM28 set radial table
python tools/illusion_control.py --port COM28 play on
python tools/illusion_control.py --port COM28 bench 40
python tools/qualify_pack.py --port COM28 --samples 120 --repeats 3
```

`SET` accepts `strength` 0–255, `hue` 0–255, `mode` (`static`, `augment`, `cancel`),
`phase` 0–511, `speed` 0–8, `cancel` 0–255, and `cores` 1 or 2. `BENCH,N` renders and displays
N frames at fixed controls and returns p50/p95 kernel and complete-frame
service times, heap integrity, total free memory, and the largest DMA-capable
internal block. `fps_at_frame_p95_x100` is the frame rate implied by p95 frame
duration (a conservative rate), not a percentile computed over per-frame FPS.
The serial client waits for `BENCH_DONE` so completion tick and source digest
are retained with each run. Use `mode=static` for fixed-field comparisons.
The six shader effects are appended as IDs 12–17. The audition defaults are
strength 220, hue 0, speed 1, and quality `smooth`. Static mode forces phase and speed to zero;
cancel mode scales shader amount by `(strength × (255-cancel))/255`; augment
uses strength directly. Hue adapts to the flow pack's 0–63 range or passes
through as 0–255 to the caustics and optics packs. The adapter is visible in
`src/main.cpp`. It normalizes the optics pack's quarter-rate temporal input so
the same speed and phase settings advance each shader family by the same phase
step. At amplitude zero, individual shaders can retain a dark or color base;
`cancel` is an amplitude blend and does not promise a uniform black endpoint.

For the motion pack, `mode=static` holds its frame and `mode=cancel` uses the
zero-phase baseline; `mode=augment` or `mode=cancel` applies the selected phase
with the speed and cancel controls. `SET,PHASE` disables the automatic tour.
The motion adapter passes that phase into the kernel instead of the ever-growing
render counter, so selected phases are repeatable and `BENCH,N` holds the
motion controls fixed for all N frames. In the automatic tour, phase advances
at 32 evenly spaced steps per second. This keeps the previous full-cycle scene
period while replacing four-unit jumps every 125 ms with one-unit changes
about every 31 ms.

`SET,QUALITY,reference|smooth|fast` switches shader rendering without a flash.
`smooth` uses the exact-output full sine lookup for Silk Flow, Braided
Currents, Liquid Crystal and Thin-Film Moiré; RGB565 pixels match the reference
for a fixed scene phase. `fast` opts into visibly different approximate variants
for Silk Flow, Braided Currents, Pool Caustics, Turbulent Marble and Thin-Film
Moiré. Liquid Crystal keeps the exact smooth renderer in all modes. Fast
variants remain optional, native 320×240, with no scaling or overlays.
`STATUS` and `BENCH` report quality. The comparison image defaults to
`smooth`; choose `reference` for the original quarter-wave path or `fast` to
audition the alternate looks.

## Qualification boundary

The earlier 12-scene corrected pre-map O3 image passed the owner's visual tour
check and three 120-frame timing cohorts per scene. Eleven of 12 scenes exceeded 30 fps at the
rate implied by p95 completed-frame service time; all 12 exceeded 24 fps. The
optional radial phase-map path below has O2/O3 builds and exact host comparison,
but its physical A/B is still pending. LCD-GRAM capture checks and long-duration
endurance remain separate follow-ups.

Tile byte swapping is performed on the newly rendered, non-DMA-owned tile
before waiting for the current transfer, extending the overlap window without
changing which buffer DMA may read.

The smoothing candidate O3 image is installed on the verified mission CYD
(MAC `b8:bb:11:82:b2:24`) at application offset `0x10000`, and its runtime
source digest is confirmed. In smooth/two-core mode, all 18 scenes completed
three 120-frame fixed-control cohorts with stable heap integrity. Seventeen of
18 reached at least 30 fps by the conservative p95 frame-service bound; the
heaviest Thin-Film Moiré scene reached 26.01 fps. The five other shader scenes
were 30.29–30.59 fps. Matched shader cohorts show that smooth exact-output
lookups and dual-core row splitting improve performance substantially over
the reference quarter-wave/single-core paths. Raw data and comparison tables
are in `evidence/optical-illusion-lab-001/physical-qualification-smoothing-001-*`;
the build and install record is `evidence/optical-illusion-lab-001/SMOOTHING-001.md`.
The optional fast Thin-Film approximation is slower than smooth quality, so it
is not recommended as a performance setting. The live board has been restored
to smooth/two-core automatic-tour mode with hue 48. Long-duration endurance
and the optional radial-table hardware A/B remain separate follow-ups.

`tools/qualify_pack.py` captures a fixed-control 18-scene benchmark cohort to
raw serial bytes, timestamped JSONL events, CSV measurements, and a receipt.
It checks the running firmware's embedded source digest against the packaged
manifest, requires heap integrity for each sample set, and leaves the board in
the live automatic tour after a complete run. It does not reset or flash. Use
`--hue 0..255` to record a fixed shader palette rotation in the receipt.
`--cores 1` or `--cores 2` records the renderer configuration; the default is
dual-core when worker creation succeeds. Single-core mode remains available
inside the same image for direct comparisons.

Radial Sequence has two exact-output paths: `SET,RADIAL,reference` evaluates
the angle/radius per pixel and releases any allocated map; `SET,RADIAL,table`
builds and uses a 4-bit phase map of 38,400 bytes. The table trades internal
heap for less per-pixel work. Its host verifier compares complete RGB565 frames
across nine phases/control sets; physical timing and heap cost still need an
on-device A/B run. Use
`qualify_pack.py --ids 5 --radial-mode table` for the accelerated cohort and
the same command without `--radial-mode table` for the reference cohort.

