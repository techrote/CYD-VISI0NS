# Stormglass v2m — Amber Shear

**Status:** isolated prototype with native host rendering and a generic classic
ESP32 compile/link-only probe. It is not registered, packaged or flashed. No
board or serial port was accessed; it has no physical FPS result.

Amber Shear is a low flight through a serpentine river gorge cut into broad,
fractured ochre shelves. The route passes under a broken rim between stepped
basalt and amber strata. Thin glass seams catch glancing light, while the
channel carries short, moving reflections. Three presets shift the warm/cool
balance and material response without changing the route geometry. The gallery
uses the Ember RGB565 palette; the scene itself expands through the active
application palette.

The factory `visions::population::makeStormglassV2m()` lives in
[`src/stormglass_v2m.cpp`](src/stormglass_v2m.cpp). A host-only comparison
factory is also kept in this directory; it uses straightforward per-row signed
division and fog calculation as a pixel oracle. The reference factory is
excluded from `ARDUINO` builds.

![Amber Shear: 12 native-resolution route views across three presets](evidence/previews/stormglass-v2m-contact-sheet.png)

## PR #27 renderer experiment

This prototype applies methods from [PR #27](https://github.com/techrote/CYD-VISI0NS/pull/27),
merged as `8a5cab55e814993361ba0aa3724746eacaa110a4`:

- `voxelVisible()` rejects samples before reciprocal division and packed
  material decode.
- `voxelDivideByDepth()` supplies the bounded reciprocal quotient with its
  single conditional correction.
- `voxelLastDepth()` conservatively stops sampling once the remaining skyline
  cannot contain visible terrain.
- `SignedQuotientStepper` replaces a repeated signed quotient in every output
  row with an exact signed quotient/remainder recurrence down each vertical
  span.
- `voxelFog()` shades a small four-color set once per span and lets the row loop
  select the precomputed result.

The host comparison keeps map generation, projection, palette, frame state and
all output pixels identical. Only the vertical span calculation changes. For
Saffron Divide at route frame 64, one captured host replay reported:

| Work in one native frame | Direct per-row reference | PR #27 span path |
| --- | ---: | ---: |
| Projected samples visited | 12,854 | 12,854 |
| Accepted vertical spans | 4,965 | 4,965 |
| Signed quotient expressions inside output-row loop | 57,884 | 0; one stepper setup per span |
| Fog evaluations | 57,884 | 19,860 |

The fog count is 66% lower in that sample. The span path precomputes four fog
variants per accepted span; it does not claim four machine instructions or a
fixed cycle cost. `optimized_host_ns` and `reference_host_ns` are also recorded
in the raw log as single host observations. They depend on the desktop build,
compiler, cache and scheduling, and are **not ESP32 frame-rate measurements**.

Every one of the 20 sampled route, control and extended-route cases passed
deterministic replay and exact comparison against the direct reference for the
full native RGB565 image and state hash. Paired horizon, pace and eye-height
endpoints each changed the image. These tests include PR #27's integer helper
paths, but they do not independently requalify PR #27's application.

The merged PR #27 image provides useful physical context only: its separate
4,608-frame O3 campaign measured a 20.74 FPS pooled median and a 55.169 ms
worst interval; no sample reached its 28 FPS stretch goal. Those measurements
belong to the exact installed image and the four tested scene families, not to
Amber Shear. See the [physical qualification](../../../../experiments/voxel-worlds-001/evidence/native-rendering-renaissance-001/final-physical-campaign-002/PHYSICAL-QUALIFICATION.md)
and [performance summary](../../../../docs/PERFORMANCE.md).

## Controls and geometry

| Input | Effect |
| --- | --- |
| Preset 0 — **Saffron Divide** | Bright amber shelves and pale glass seams |
| Preset 1 — **Copper Haze** | Darker copper walls and subdued channel glints |
| Preset 2 — **Obsidian Glass** | Brighter glass and cooler dark strata |
| `params.x` (0–1) | Flight pace; advances about 0.33–0.62 world rows/update |
| `params.y` (0–1) | Camera eye, bounded to 48–73 world-height units |
| Horizon override | Row 32–144; `-1` uses the scene's animated default near row 76 |

The output is native 320×240, unscaled and text-free. A wrapped 128×128 map
stores terrain heights and packed four-bit materials. Initialization bakes the
world once. Frame updates allocate nothing. The visual is built into a single
native-resolution indexed image, then expanded through the caller's palette.

## Memory and work bounds

| Resource | Bound |
| --- | ---: |
| Height map | 16,384 B |
| Packed materials | 8,192 B |
| Indexed 320×240 output | 76,800 B |
| **Scene arena** | **101,376 B** |
| Scene object | <4,096 B (compile-time assertion) |
| Maximum depth visits | 42 × 320 = **13,440 per frame** |

The maximum depth is 168 with a fixed step of four. Early column coverage and
`voxelLastDepth()` reduce the observed visits. Each visible terrain sample also
reads two neighbour heights for glancing-light shading. The arena assertion,
source checks and host log do not determine available application heap, stack,
or complete firmware memory.

## Reproduction

From the repository root:

```powershell
cmd /c experiments\voxel-worlds-003\prototype-stormglass-v2x\v2m\tools\run-previews.cmd
python -m platformio run -d . -c experiments/voxel-worlds-003/prototype-stormglass-v2x/v2m/platformio.v2m-probe.ini -e v2m-probe
```

The host build uses MSVC C++17 `/O2 /W4 /fp:precise`; preview generation also
requires Python 3 and Pillow. The host replay receipt and build log are
[`host-replay-001.log`](evidence/host-replay-001.log) and
[`host-build-001.log`](evidence/host-build-001.log). The generic `esp32dev`
probe compiles and links the v2m scene translation unit, constructs and deletes
the scene factory, and does not initialize or render it. It is not a production
application build or a firmware image for the CYD. Its static-RAM and flash
figures include Arduino/framework code. See
[`target-build-001.log`](evidence/target-build-001.log).

The twelve route captures, control endpoints, RGB565/state hashes and per-case
work counts are in [`evidence/previews/`](evidence/previews/). Source inputs,
toolchains, logs and output hashes are recorded in
[`evidence/source-provenance.json`](evidence/source-provenance.json).

## Limits and next qualification

- No target runtime, complete application link, flash-fit or physical FPS claim
  is made for this scene.
- The current target check is a minimal compile/link probe; it does not call
  `init()` or render a frame.
- Contact sheets are host renders, not photographs or LCD GRAM captures.
  Motion, color and vertical-band appearance remain open for owner review on
  the CYD panel.
- Host elapsed times are evidence about this desktop process only. To measure
  CYD performance, integrate the factory in a disposable application image,
  run a matched single/dual-core and DMA campaign, and keep visual detail fixed.
