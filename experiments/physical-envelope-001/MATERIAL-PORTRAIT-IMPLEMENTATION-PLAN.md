# Materials portrait-orientation implementation plan

**Status:** portrait-native software path and host validation implemented; target build, flashing and physical qualification remain pending.

## Decision

Portrait rendering can be selected per material scene while leaving the rest of the gallery in its current landscape orientation. Keep landscape rotation 5 as the default for the lab, and make the material frame path choose its viewport and LCD rotation from the selected effect. Initially select `fire`, `smoke`, and `steam` for portrait; leave the other 21 effects at 320×240 landscape.

Use the LCD controller's MADCTL rotation and render directly into 240-pixel-wide RGB565 tiles. Do not rotate a 320×240 finished frame in software: that would turn upright plumes sideways and would require an extra full-frame buffer or an expensive per-pixel transpose.

## Panel dimensions and rotations

The configured `Panel_ILI9341_2` inherits 240×320 panel and memory dimensions from LovyanGFX's `Panel_ILI9341_Base`. In the pinned LovyanGFX 1.2.32 source, `Panel_LCD::setRotation` masks the value to 0–7, swaps the logical width and height for odd internal rotations, then writes MADCTL. With the current zero `offset_rotation`:

| LovyanGFX rotation | Logical width × height | Intended use |
| ---: | ---: | --- |
| 5 | 320×240 | Existing landscape default |
| 0 | 240×320 | Portrait, upright |
| 2 | 240×320 | Portrait rotated 180° (“portrait-flipped”) |

The current `runHardwareScroll` diagnostic already calls `setRotation(6)` and labels it `portrait-6`. Rotation 6 is a separate mirrored mapping from rotation 2; keep it as an optional hardware audition if “flipped” is intended to mean a mirror rather than a 180° inversion. The initial implementation should use 0 and 2, and record the chosen meaning in the serial context. Do not change the rotation used by `runHardwareScroll`.

Rotation changes should occur only after draining DMA and ending the previous write transaction. Call `lcd.setRotation()` only when the selected material's rotation changes. LovyanGFX then updates `lcd.width()`/`lcd.height()` and the ILI9341 MADCTL mapping; the SPI pins, 40 MHz write clock, RGB565 format, and panel remain the same.

## Coordinate and render model

Keep the existing 320×240 renderer as the immutable landscape reference path. The material viewport type is `MaterialViewport { width, height }`; the viewport-aware render entry point dispatches the three eligible effects. Existing APIs remain wrappers for 320×240 so current hashes and non-material experiments stay unchanged.

Portrait uses top-left logical coordinates at the panel's native 240×320 dimensions. It does not map the finished 320×240 image or normalized landscape geometry into portrait. Fire, smoke and steam generate their scalar fields directly from portrait-native x/y coordinates and use portrait-native plume envelopes. Finished RGB565 pixels are written directly into each 240-pixel DMA tile. The scalar field remains an internal effect optimization sampled while writing each destination pixel; no low-resolution color frame, transposed finished image or portrait framebuffer is allocated.

The thermal fire grid contains 4,941 samples; portrait stores them as 61×81 samples at 4-pixel spacing. The vapour grid contains 19,481 samples; portrait stores them as 121×161 samples at 2-pixel spacing. Both portrait layouts have the same point count as landscape, so they reuse the same scalar-field arrays and add no static SRAM. Their prepared-cache keys include whether the portrait field layout is active; switching view rebuilds the appropriate orientation's scalar data. Portrait noise fields are generated directly at native portrait sample coordinates.

The existing double DMA buffers remain sufficient: each is allocated for 320×16 RGB565 pixels (10,240 bytes), while a portrait 240×16 tile uses 7,680 bytes. Portrait height 320 is divisible by the current 8- and 16-row settings, so the last tile is full-sized. Keep `kTileRows=16`, internal/DMA/8-bit allocation caps, and buffer count unchanged for the initial trial. With 16 rows, portrait requires 20 tile submissions instead of 15; the 8-row mode uses 40. No framebuffer, extra per-frame copy, or new large allocation is needed.

## Firmware changes by file and function

| File | Functions / changes |
| --- | --- |
| `src/main.cpp` | Add material-only viewport/rotation selection. `renderMaterialFrame` submits the chosen viewport's direct RGB565 tiles without allocating or scaling a full frame. Leave general `renderFrame`, composite, mask, oil, and diagnostics at 320×240. `DEMO materials` selects portrait rotation 0 for fire/smoke/steam and landscape rotation 5 for all other materials. Single-scene `DEMO` defaults to landscape; portrait is explicit. |
| `src/material_dispatch.h/.cpp` | Add an explicit viewport-aware render API for the three portrait candidates. Preserve `prepareMaterialFx(tick,effect)` and current public wrappers as 320×240 landscape calls. Dispatch portrait only for `kMaterialFire`, `kMaterialSmoke`, and `kMaterialSteam`; all other effects continue using the existing landscape path. |
| `src/material_thermal.h/.cpp` | Add a portrait fire field builder with native 240×320 silhouette geometry and a 61×81 scalar grid. Reuse the current scalar planes by switching their layout key. Leave landscape fire and lava arithmetic unchanged. |
| `src/material_vapour.h/.cpp` | Add portrait smoke/steam generation on native 240×320 coordinates with a 121×161 scalar grid and portrait plume envelopes. Reuse the existing field storage by switching its layout key. Preserve landscape arithmetic and hashes. |
| `src/main.cpp` material lifecycle | `DEMO materials` uses portrait for effects 0–2 and landscape 5 for effects 3–23. Track active LCD rotation so a `setRotation` command is not sent every frame. Switching to any other scene restores landscape 5. |

Do not use one global 240×320 canvas constant in `main.cpp`; that would silently alter every unrelated lab mode. Keep width and height attached to the material viewport only.

## Snapshot and hash contracts

Retain the current `MATERIALCHECK` landscape hashes for all 24 scenes as regression evidence. Add separate portrait reference outputs and a portrait validation command for `fire`, `smoke`, and `steam` at both portrait rotations. The RGB565 pixel sequence for rotation 0 and 2 should be identical in logical coordinates; the rotation field and the LCD GRAM corner checks distinguish the controller mapping.

Update the following tools without replacing the existing landscape artifacts:

| File | Required changes |
| --- | --- |
| `tools/material_portrait_check.cpp` | Validate portrait full frames, 4/8/16-row and irregular tiles, crops, corners, bounds, replay, animation, and restoration of frozen landscape hashes. |
| `tools/material_gallery.cpp` | Keep the 24-effect landscape contract. Add `--portrait` to generate three 240×320-native effect sequences, an orientation-tagged manifest and RGB565 references in an independent directory. |
| `tools/material_gallery.py` | Read manifest dimensions/orientation; decode native portrait RGB565. Produce 240×320 GIFs and portrait-shaped contact sheets without resizing to landscape cells. |
| `src/main.cpp` `hashMaterialFrame` / `runMaterialPortraitCheck` | Keep the existing 24-scene landscape `MATERIALCHECK` unchanged; add a distinct portrait check with tick-17, replay, next-tick and rotation-0/2 logical hash equality. |
| `src/main.cpp` `runSnapshot` | Set the requested material rotation before the RGB565 readback probe, then render and read portrait material snapshots as 320 rows of 240 pixels. Hash the row-major RGB565 sequence and verify all four logical corners against `readPixel`. Include `width=240,height=320,orientation=portrait,rotation=0|2` in `BEGIN,SNAP`. Keep non-material snapshots at 320×240. The existing 1,281-byte row buffer is already large enough for the 961-byte portrait row plus terminator. |
| `tools/capture.py` `validate_snapshot_records` | Derive expected width/height from the requested material orientation/context; require 320 rows with 240 RGB565 pixels each for portrait (hex payload 960 characters), and retain 240 rows with 320 pixels (1,280 hex characters) for landscape. Validate `rows`, total `pixels=76800`, FNV, material name, and orientation/rotation together. |
| `tools/screenshots.py` `decode` | Parse row count and row payload length from snapshot context; build the PNG and `.rgb565le` at the captured logical dimensions. Preserve the existing GRAM-readback provenance. |
| `tools/compare_screenshots.py` | Select portrait native references by `(effect, orientation, tick)` and compare `width*height` pixels. Create separate portrait contact sheets or dimension-aware cells. Keep existing landscape comparisons unchanged. |
| `MATERIALS-001.md`, `HANDOVER.md`, gallery manifests and reference cards | Document the three portrait variants separately, record host/target hashes, viewport transform, logical rotation, and physical GRAM result. Do not overwrite the current frame-17 landscape hashes. |

## Recommended initial scene/rotation matrix

| Material | Default gallery view | Optional audition |
| --- | --- | --- |
| Fire | 240×320, rotation 0 | 240×320, rotation 2 |
| Smoke | 240×320, rotation 0 | 240×320, rotation 2 |
| Steam | 240×320, rotation 0 | 240×320, rotation 2 |
| Acid, water, mercury, lava, wires, signal, and nature scenes | Existing 320×240, rotation 5 | None initially |

Keep test selection explicit, for example `DEMO fire portrait` / `DEMO fire portrait-flipped`, and add matching `SNAP` syntax or an explicit orientation argument. Preserve the current no-argument `DEMO fire` and `SNAP fire 17` landscape behavior for compatibility; use the explicit orientation form for portrait reference captures. `DEMO materials` uses the table above; starting any non-selected scene forces landscape 5. The portrait-flipped form means a 180° panel rotation (rotation 2), not a mirrored image. If a mirrored portrait is desired, audition rotation 6 separately; the existing scroll diagnostic's use of rotation 6 is not a visual qualification of the material image.

## Qualification sequence

1. Add the viewport API with landscape wrappers and prove every existing host check, target `MATERIALCHECK`, and landscape screenshot remains byte-for-byte unchanged.
2. Generate independent 240×320 host references for fire/smoke/steam at frame 17 and adjacent ticks. Validate full frame, 8/16-row tile assembly, random crops, and edge pixels under O2/O3 plus sanitizers.
3. Run portrait target checks and hash comparisons at rotations 0 and 2. Verify the controller reports 240×320 logical dimensions and its four corner readbacks agree with the rendered top-left-origin buffer.
4. Capture LCD GRAM snapshots for all six `(scene, rotation)` cases and compare them with the portrait host references. Record readback limitations as controller GRAM evidence, not camera/scanout evidence.
5. Run `DEMO materials` through one complete 120-second loop: fire/smoke/steam portrait; all remaining effects landscape. Then select a landscape material and confirm it returns to rotation 5 without stale bands or clipped pixels.
6. Run the existing sustained material stress while recording rotation changes, heap integrity, largest free block, and hashes. Keep the dynamic target at 240 MHz and the LCD bus at 40 MHz.

## Scope answer

Yes: this is implementable per scene without changing the rest of the gallery's aspect ratio or renderer selection. The isolation boundary is the materials frame/dispatch path. The current global 320×240 constants, all other effect modules, and their stored landscape references stay as they are; only the three selected material views choose a 240×320 viewport and matching LCD rotation.

## Software implementation status

The portrait path is implemented in `src/material_dispatch.*`, `src/material_thermal.*`, `src/material_vapour.*`, and `src/main.cpp`. `DEMO materials` selects `rotation=0,width=240,height=320` for fire/smoke/steam and rotation 5 for all 21 remaining materials. `DEMO fire` and `SNAP fire 17` remain landscape by default; explicit view forms are `DEMO fire portrait`, `DEMO fire portrait-flipped`, `SNAP fire 17 portrait`, and `SNAP fire 17 portrait-flipped`. Rotation 2 is a 180-degree portrait view; its logical row-major RGB565 reference is the same as rotation 0.

Independent host RGB565 references are in `evidence/material-native-portrait-001/`; labelled previews are in `evidence/material-gallery-portrait-001/`. Tick-17 portrait FNV-1a references are `fire=185a2e02`, `smoke=ab05705a`, and `steam=e10308e5`. The manifest and `index.json` contain each raw frame's byte count, FNV and SHA-256. The landscape frame-17 hashes remain fire `4d7cb600`, smoke `ffda810b`, and steam `42308b82`.

`tools/material_portrait_check.cpp` passes C++11 O2 and O3 builds with warnings-as-errors and ASan/UBSan. It checks frames at ticks 0, 17, 18, 255 and `UINT32_MAX`; full-frame replay; 4/8/16-row and irregular tile composition; four corners and an interior crop; invalid bounds; animation; and portrait-to-landscape cache restoration. `tools/test_material_portrait_validation.py` checks rotation-0/rotation-2 row widths and hashes, malformed coverage, the frozen portrait target-oracle record, dynamic PNG decoding, legacy landscape snapshot parsing, and exact comparison against the checked-in portrait RGB565 reference. All 25 repository Python host tests pass. These are host checks; the firmware has not been target-built, installed, or physically qualified in this checkpoint.
