# CYD optical and shader-effects audition package

**Current image: 18-scene O3 flashed and verified on the mission CYD.** The
guarded installer confirmed MAC `b8:bb:11:82:b2:24`, wrote only the application
partition at `0x10000`, and esptool verified the write. Runtime status returned
the expected source digest. COM16 and COM27 were left untouched.

## Current combined candidate

| Profile | Binary | SHA-256 | Flash used | Static RAM used |
|---|---|---|---:|---:|
| O2 | [`firmware-o2.bin`](firmware-o2.bin) | `53bc0586d4b90abbdfac43777c9e220cbc743cbdbeb6c24e56782b988fa7671c` | 379,941 B | 24,448 B |
| O3 | [`firmware-o3.bin`](firmware-o3.bin) | `28ff17597718c9ac78e65131a267cb833b7e272e56ef35d18a023bad5c5b524a` | 380,617 B | 24,448 B |

Both binaries embed source digest
`82df11d9753926accbb6796075e69ea8e7a1080e552bea4e008ec82488705b0e`.
The manifest records the build environment, ordered source inputs, script
hashes, base commit/branch, image hashes and unlinked/static sizes. Compiler
logs are `build-o2.log` and `build-o3.log`. The target is `espressif32 @ 7.1.3`,
Arduino ESP32 2.0.17 / ESP-IDF 4.4.7 family, Xtensa GCC 8.4.0,
`-Wall -Wextra -Werror`; O3 applies `-O3` to source translation units.

The firmware contains the visually reviewed 12 optical-illusion scenes plus
six shader-inspired scenes: Silk Flow, Braided Currents, Pool Caustics,
Turbulent Marble, Liquid Crystal, and Thin-Film Moiré. All render native
320×240 RGB565 without scaling, overlays, audio or network code. Normal
operating clocks are 240 MHz CPU and 40 MHz ILI9341 SPI writes. Two 16-row
DMA buffers reserve 20,480 bytes of internal DMA-capable SRAM. The optional
radial phase map allocates 38,400 additional internal bytes only when explicitly
enabled over serial.

Shader host previews are collated in
[`shader-textures-contact-sheet.png`](../../optical-illusion-lab/shader-textures/previews/shader-textures-contact-sheet.png).
They are host renders, not LCD captures. All three shader packs have
independent host oracle checks, exact C++/Python pixel comparisons, and classic
ESP32 O2/O3 translation-unit builds. The combined image has completed three
120-frame fixed-control timing cohorts per scene for both the original 12 and
the six shader additions. Heap and largest DMA block stayed flat across all
cohorts. The shader timing report is
[`physical-qualification-20261203T001443Z/REPORT.md`](physical-qualification-20261203T001443Z/REPORT.md);
the original-scene comparison is
[`physical-qualification-20261203T001148Z/REPORT.md`](physical-qualification-20261203T001148Z/REPORT.md).

At strength 220, hue 0, phase 64 and speed 1, Pool Caustics reached 25.09 fps
and Turbulent Marble 24.30 fps at the conservative rate implied by frame p95.
Silk Flow, Braided Currents, Liquid Crystal and Thin-Film Moiré measured
9.33–14.13 fps. These four are below the 24 fps target. Exact-output performance
optimization work is underway; no quality-reducing approximation is enabled.
LCD appearance review and sustained endurance remain open.

## Smooth shader candidate 001 — built, not flashed

The current package O3 has SHA-256
`14cfb858dda9e1054123c0254e598feaca4a1a5be2f0067563653500542e76e9` and
embeds source digest
`58ab9978c1bd96f0cacd3279283bf86a78d3b1aeffd654ca9cfd1d2be0d405c8`.
O2 SHA-256 is
`bc644fc782858a21fbdb9bce8a91597497b61cd87f0806a8101d674bfc2c812a`.
Both warning-clean builds passed; static RAM is 24,480 B and the O3 image is
398,128 B. **The board still runs the previous O3 image above; this candidate
has not been flashed.**

The candidate enables a core-0 worker by default, adds
`QUALITY=reference|smooth|fast`, and changes auto-tour phase stepping from
four phase units every 125 ms to one unit about every 31 ms at the same average
animation speed. `smooth` selects byte-identical full sine lookup renderers
for the flow and optics shaders. `fast` is an explicit visual tradeoff; it
selects reduced-work variants for Flow, Caustics, and Thin-Film Moiré. The
native-size previews and source checks are retained under each shader pack's
`optimization` directories.

Host 8+8 row-split coherence passed 51,840 cases across all 18 scenes and all
three quality modes for shader scenes. Flow full-LUT outputs matched the
independent oracle byte-for-byte in eight frames per effect. The approximate
Flow and Caustics packs passed their independent output checks. These host
results are not a CYD FPS claim. The matched hardware campaign remains to be
run on COM28 before changing any physical performance figures.

## Install and audition

The current image is already installed. To reinstall or reproduce the physical
run later, enter downloader mode and use the guarded command below.

Run the guarded tool from `experiments/physical-envelope-001`:

```powershell
python tools/flash.py --profile O3 `
  --firmware evidence/optical-illusion-lab-001/firmware-o3.bin `
  --log evidence/optical-illusion-lab-001/flash-o3-shader-audition-001.log
```

The guard checks the mission MAC before writing the app partition only. After
boot, verify the `source_digest` in `STATUS` equals the digest above. IDs 12–17
are the six new effects; the default no-overlay tour includes all 18 scenes.
The measured campaign and current performance summary are in
[`SHADER-CAMPAIGN-001.md`](SHADER-CAMPAIGN-001.md).
The line-protocol sender keeps DTR/RTS low to avoid reset:

```powershell
python optical-illusion-lab/firmware/tools/illusion_control.py --port COM28 status
python optical-illusion-lab/firmware/tools/illusion_control.py --port COM28 select 12
python optical-illusion-lab/firmware/tools/illusion_control.py --port COM28 set hue 48
python optical-illusion-lab/firmware/tools/illusion_control.py --port COM28 play on
```

After a visual check, capture all 18 fixed-control cohorts with three repeats
of 120 displayed frames each:

```powershell
python optical-illusion-lab/firmware/tools/qualify_pack.py --port COM28 `
  --samples 120 --repeats 3 --hue 0
```

For a separate shader-only palette audition, use `--ids 12 13 14 15 16 17
--hue 48`. Qualification records exact received serial bytes, timestamped
commands and responses, one CSV row per cohort, heap integrity, controls, image
hash and source digest. It never resets or flashes. Reports must label FPS from
p95 frame service as a conservative reciprocal, not as an FPS percentile.

## Earlier images and physical evidence

The earlier 12-scene physical run completed three 120-frame repeats per scene;
all heap checks passed, all scenes exceeded 24 fps and 11 exceeded 30 fps at the
rate implied by p95 completed-frame service time. The owner reviewed the tour
and reported the scenes looked fine. Evidence is in
[`physical-qualification-20261202T233008Z/`](physical-qualification-20261202T233008Z/).

The exact app readback for that physically tested O3 image is
[`firmware-o3-pre-radial-001.bin`](firmware-o3-pre-radial-001.bin), SHA-256
`5b2751f068a3ab5d955818375fefe5767f7877aacad52e473e26d409176afce7`; its flash
readback hash passed before any candidate replacement was attempted. That
readback remains the preservation copy.

The intervening, unflashed radial-map-only O2/O3 images and manifest are retained
as `firmware-o2-radial-map-unflashed-001.bin`,
`firmware-o3-radial-map-unflashed-001.bin`, and
`build-manifest-radial-map-unflashed-001.json`. The guarded attempt to install
that candidate stopped in normal application boot mode before writing. The
current 18-scene image supersedes those unflashed candidates for the next
physical audition; all previous physical measurements remain attributable only
to the preserved 12-scene binary.
