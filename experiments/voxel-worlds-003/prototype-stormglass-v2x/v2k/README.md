# Stormglass v2k — Blackwater Delta

**Status:** isolated, native-resolution host prototype; classic ESP32 syntax-only
compile passed. It is not registered in firmware, linked as a target image, or
physically qualified. No board or serial port was accessed, and no FPS claim is
made.

The factory `visions::population::makeStormglassV2k()` is in
[`src/stormglass_v2k.cpp`](src/stormglass_v2k.cpp). The implementation, native
renderer, scripts and evidence are all contained in this directory.

## Scene and controls

Blackwater Delta follows a winding main current through two broad distributary
channels. They meet near the route loop's junctions and separate around long,
stepped silt bars through the middle. Wet shelves and sparse, short reed-bank
silhouettes break the water edge. A low storm shelf, fast diagonal rain dashes,
broken moving water glints and short deterministic lightning pulses complete
the scene. The lightning pulse is reflected in the water and gives a restrained
ambient lift to wet banks.

The camera follows the center current and turns with its local heading. It does
not fly over a straight trough or track a single isolated landmark. The map and
route loop deterministically from the seed. Rendering is native 320×240, with
no scaling, HUD, text, or screen-space overlays.

Presets are **Slate Deluge**, **Cold Lightning**, and **Silt Glow**. They shift
the indexed scene lighting, storm brightness, rain strength and flash profile.
The selected application palette still supplies RGB565 colors; the contact
sheet uses the Tidal palette so all three rows are comparable.

The standard `x` parameter controls flight pace and `y` controls eye height.
The shared horizon override is clamped to rows 32–144; `-1` keeps this scene's
default row 82. The camera eye spans 20–38 world-height units. Endpoints were
auditioned independently to confirm each control changes the native output.

## Host audition and reproducibility

From the repository root, run:

```bat
experiments\voxel-worlds-003\prototype-stormglass-v2x\v2k\tools\build-host.cmd
experiments\voxel-worlds-003\prototype-stormglass-v2x\v2k\tools\run-previews.cmd
```

`run-previews.cmd` rebuilds the native renderer before creating the images. It
uses MSVC C++17 `/O2 /W4 /fp:precise` and Python with Pillow. The renderer
replays each deterministic sample twice, checks the full pixel vector plus
state and RGB565 hashes, and confirms exactly 101,376 scene-arena bytes were
used. The Python driver checks 12 route images, four distinct sampled frames,
three distinct preset outputs, and paired endpoints for horizon, pace and eye
height. It writes four route frames per preset plus additional control and late
route previews; all individual preview images are native 320×240.

![Twelve Blackwater Delta route views: four route frames in each of three presets](evidence/previews/stormglass-v2k-contact-sheet.png)

Individual route views:

- **Slate Deluge:** [frame 000](evidence/previews/slate-deluge-f000.png), [frame 084](evidence/previews/slate-deluge-f084.png), [frame 240](evidence/previews/slate-deluge-f240.png), [frame 324](evidence/previews/slate-deluge-f324.png)
- **Cold Lightning:** [frame 000](evidence/previews/cold-lightning-f000.png), [frame 084](evidence/previews/cold-lightning-f084.png), [frame 240](evidence/previews/cold-lightning-f240.png), [frame 324](evidence/previews/cold-lightning-f324.png)
- **Silt Glow:** [frame 000](evidence/previews/silt-glow-f000.png), [frame 084](evidence/previews/silt-glow-f084.png), [frame 240](evidence/previews/silt-glow-f240.png), [frame 324](evidence/previews/silt-glow-f324.png)

Control endpoints and extended route checks are also stored in
[`evidence/previews/`](evidence/previews/). Machine-readable frame hashes and
parameters are in [`preview-manifest.json`](evidence/previews/preview-manifest.json).
The full host replay is in [`host-replay-001.log`](evidence/host-replay-001.log).

## Resource bounds

| Resource | Bound | Representation |
| --- | ---: | --- |
| Scene-owned arena | **101,376 B** | 128×128 height field (16,384 B), packed 4-bit materials (8,192 B), native 320×240 indexed frame (76,800 B) |
| Projection visits | **15,360 / frame maximum** | 320 columns × 48 fixed depth steps; columns stop once their vertical coverage is complete |
| Outside-arena caches | **1,200 B fixed arrays** | 240 sky indices and three 320-byte cloud-band arrays |
| Update-time dynamic allocation | **none** | World is baked during init; updates rebuild sky bands and project terrain |

Source `static_assert`s enforce the arena, step count and maximum projection
bound. The fixed scene object is asserted below 4,096 bytes. These are source
and host checks, not a full target memory report. The scene is intended to fit
the Foundation's 144 KiB scene arena with 46,080 bytes of nominal arena space
remaining for future instrumentation or UI use; application stack and other
runtime memory are outside that calculation.

## Build checks and limitations

The host preview build completed with MSVC 19.38.33145.0. The classic ESP32
Xtensa GCC 8.4.0 toolchain passed `-fsyntax-only` both normally and with
`-Wall -Wextra -Wconversion -Werror=conversion`. This was not a target link or
firmware-size check. Full commands and tool versions are in
[`evidence/target-syntax-001.log`](evidence/target-syntax-001.log), and source,
preview and compiler provenance is in [`evidence/source-provenance.json`](evidence/source-provenance.json).

Visual review of the host contact sheet confirms distinct route positions,
three lighting variants and repeated water forks. The limitations are that the
heightfield's sparse reed silhouettes remain rectangular voxel columns, the
storm shelf is a narrow indexed band rather than volumetric cloud, and the
water reflections are palette-index brightness modulation rather than a full
reflection simulation. The host renderer does not measure classic ESP32 frame
time, flash fit, display transport, or physical motion quality. A target link
and CYD visual audition would be the next qualification steps.
