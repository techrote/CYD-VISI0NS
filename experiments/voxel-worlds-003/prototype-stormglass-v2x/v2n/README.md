# Stormglass v2n — Breakwater Switchback

**Status:** isolated native-resolution prototype. It is not registered in the
Foundation application, and this experiment has not been flashed or physically
qualified. The host schedule comparison is not a classic ESP32 FPS result.

The scene factory is [`makeStormglassV2n()`](src/stormglass_v2n.cpp). Its
source, preview harness, toolchain probe and evidence are kept in this folder.

## Scene

Breakwater Switchback is a low flight along a dark coastal inlet. The camera
tracks the inlet's broad turn as two side channels open around low islands and
rejoin the main route. Stepped reef shelves, long basalt breakwaters, sparse
needle stacks and short glass seams divide the water without closing the
flight path. Moving current glints and changing sky bands provide scene motion.

Three presets alter the landscape and selected palette together:

| Preset | Look |
|---|---|
| **Blue Current** | Deep teal channels against pale cyan shelves |
| **Low Sun** | Cool silver water with warm-toned strata from the selected palette |
| **Viridian Squall** | Dark green water beneath bright lime breakwater faces |

`params.x` controls travel pace. `params.y` moves the camera eye through a
bounded low-flight range. The shared horizon control accepts rows 32–144; `-1`
uses the scene's animated default near row 84. All output remains native
320×240 RGB565: no scaling, text, HUD, or screen overlay.

![Breakwater Switchback: four route positions across three presets](evidence/previews/stormglass-v2n-contact-sheet.png)

The sheet is a navigation image made from 160×120 nearest-neighbour
thumbnails. Each individual [Blue Current](evidence/previews/blue-current-f000.png),
[Low Sun](evidence/previews/low-sun-f000.png) and
[Viridian Squall](evidence/previews/viridian-squall-f000.png) capture is native
320×240. Their frame and hash records are in
[`evidence/previews/preview-manifest.json`](evidence/previews/preview-manifest.json).

## PR #27 technique under test

This scene uses and directly exercises the exact column mapping helper added
by [PR #27](https://github.com/techrote/CYD-VISI0NS/pull/27), merged at
`8a5cab55e814993361ba0aa3724746eacaa110a4`. In
[`voxel_projection.h`](../../../../include/visions/population/voxel_projection.h),
`voxelColumn(work, interleave, grouped)` maps work indices to disjoint output
columns as serial, alternating two-lane, or grouped-four schedules. The scene
uses that helper for its three host schedule variants. Its projection also
uses PR #27's pre-division visibility rejection, conservative `voxelLastDepth`
bound, and one-correction reciprocal division. The projection's far depth is
capped at 168, matching the reciprocal helper's documented and tested range.

The schedule audit checked every two-range split from 0 through 320, plus
several partial-range partitions. At route frames 0, 48, 144 and 288 in all
three presets, serial, interleaved and grouped-four variants produced exactly
matching state hashes, RGB565 hashes and full pixel vectors. The log records
all 12 frame comparisons. This proves schedule ownership and output parity in
the host harness; it does not show that any schedule is faster on ESP32.

The PR #27 physical context remains separate: its integrated O3 image completed
48 cohorts / 4,608 frames with a pooled median of 20.74 FPS and a worst interval
of 55.169 ms. All samples passed its 12 FPS floor; none met its 28 FPS stretch.
Those results belong only to that exact integrated image and do not apply to
v2n.

## Bounds and storage

| Item | Bound |
|---|---:|
| Height map | 128×128 bytes = 16,384 B |
| Packed 4-bit material map | 8,192 B |
| Native indexed image | 320×240 bytes = 76,800 B |
| **Scene arena total** | **101,376 B** |
| Maximum terrain projection visits | **320 columns × 42 depth samples = 13,440 / update** |
| Update-time allocation | None after initialization |

Compile-time assertions enforce the arena, 42 depth samples, the helper's
168-depth ceiling and the projection-work bound. The scene rejects a
one-byte-short arena. The host replay records that
check and verifies arena usage remains exactly 101,376 B through the sampled
frames. Height/material generation occurs in `init()`; frame updates clear and
reproject the indexed image into the existing arena. Palette expansion takes
place in `renderSpan()`.

The serial route is the visual and pixel oracle. The interleaved and
grouped-four schedules use the synchronous two-range `NativeRows` host
executor, which writes disjoint columns and returns before the frame is
captured. `NativeRows` uses host threads; its timings, if collected elsewhere,
are not classic ESP32 estimates.

## Reproduction

From the repository root, in a Visual Studio 2022 Build Tools environment:

```bat
experiments\voxel-worlds-003\prototype-stormglass-v2x\v2n\tools\run-previews.cmd
```

This builds the MSVC C++17 harness, verifies PR #27 column ownership and exact
schedule parity, exercises parameter endpoints and arena refusal, writes 12
native PPM references, then converts them to PNG and a contact sheet using
Python 3 with Pillow. Build and replay output are retained in
[`evidence/host-build-001.log`](evidence/host-build-001.log) and
[`evidence/host-replay-001.log`](evidence/host-replay-001.log).

A minimal classic ESP32 compile/link probe can be run with:

```bat
experiments\voxel-worlds-003\prototype-stormglass-v2x\v2n\tools\compile-target.cmd
```

The probe includes the scene translation unit and shared sine table, constructs
the scene, then deletes it. It does not call `init()`, render a frame, or touch a
board. The Xtensa 8.4.0 / Arduino 2.0.17 probe linked successfully and reported
21,032 B static RAM and 246,337 B flash use; the generated BIN is 246,704 B.
Those sizes include the probe and Arduino framework and do not measure the
complete app or runtime arena. No complete application image, firmware package,
upload or physical test is implied.

## Limits and provenance

The rendering uses a wrapped 128×128 height field, so the landscape repeats
after one map circuit. Banks and tall stacks are intentionally rectilinear;
the channel branches read most clearly in the route views rather than as a
top-down map. Host previews are references, not LCD GRAM screenshots or optical
panel captures. This prototype has no measured frame rate or sustained hardware
result.

The complete input-tree, shared PR #27 helper hashes, host binary and preview
hashes are recorded in
[`evidence/source-provenance.json`](evidence/source-provenance.json). The
source lineage is PR #27 head `67c1aa1503be06db2ad32af1e926a64a63bef644`,
merged by `8a5cab55e814993361ba0aa3724746eacaa110a4`.
