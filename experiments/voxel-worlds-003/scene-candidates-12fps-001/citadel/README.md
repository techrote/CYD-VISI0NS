# Citadel Pass: voxel scene candidate

**Status: standalone host prototype retained; a separate registered target scene
`citadelpass` has been physically measured as part of the corrected trio O2 image.**

Citadel Pass is a native 320×240, low-camera flight through a stepped city canyon. The revised height field uses separated 12×32-cell block lots, low courtyards and occasional plazas, stepped podiums, selected upper towers, broken rampart bands and a few watchtowers. The avenue remains broad and readable: a four-cell half-width road, raised curbs at six cells and a low promenade extending to thirteen cells. Three palettes provide brass dusk, cyan moonlight and verdigris stone. The route bends gently as the camera advances. The renderer draws no HUD, text, scaling or diagnostic pattern.

The host preview, control and timing evidence below belongs to `citadel_scene.cpp`;
that standalone prototype itself was not flashed. The registered firmware scene
uses the separate target implementation `src/population/citadel_voxel.cpp`.
Keep the prototype evidence distinct from the target image and physical result.

## Registered target and physical qualification

The corrected trio app registered `citadelpass` alongside Stormglass and
Verdant Sink. This exact O2 application was installed on the mission CYD and
measured with the display active at native 320×240 RGB565. The image records
its full source-tree fingerprint below. The shared firmware worktree has since
changed in other inputs; at this documentation audit (2026-12-04), its
fingerprint is
`0ce3c10c0b5e04fa670dfd4504b71fa00b45d4f6a7b8e73fd951768e31bd7a51`, so the
current tree is not the installed image's source tree.

| Item | Physically measured target |
|---|---|
| Registered scene ID | `citadelpass` |
| Target source | `src/population/citadel_voxel.cpp`, SHA-256 `86aa96f74afcae55ffc62a6b51dbb494826647cddd04ed2b23acc2aef1f22bd8` |
| Target header | `src/population/citadel_voxel.h`, SHA-256 `f6144504e9512c3b5d7e042c259354f672091f861279390e50e64a855a2c100d` |
| Standalone host prototype | `citadel_scene.cpp/.h`; SHA-256 `4b14b1826bf3d0af5c8f7a58915c5f7ec6e7c3f7d713539d139487613006401b` / `002b8885d53e52cfc68b536bae60e138c10476e6bee3685359365a98de3a5ca0` |
| Source commit + source-tree SHA-256 | `1671aa12eabf3c48362a38bd02579a01575ad5e7` + `375f40b016d68a6b8d29dc678a981af4c82e43d144b4c187c0e6abff053d92b1` |
| Installed app | 647,440 bytes; SHA-256 `cf365ff510855d192faa80e6621fcf589336c07c26123d485b7e1551ff33b16c` |
| Board / operating point | ESP32-2432S028R, MAC `b8:bb:11:82:b2:24`; O2, 240 MHz CPU, 40 MHz LCD SPI; 16-row windows, dual-core raster and compute worker |
| Stress run | 9 cohorts / 864 complete samples for this scene across its three presets; normalized route pace and eye height 1.0, horizon row 32 |
| Measured interval | Median 50,984 µs; p95 51,222 µs; max 51,398 µs; slowest observed 19.46 FPS |
| Minimum resources | Free heap 127,672 B; largest block 86,004 B |

The corrected trio's [physical results](../../evidence/voxel-scene-29fps-001/scene-trio-stress-spatial-fix-001/analysis/PHYSICAL-RESULTS-001.md)
and [image provenance](../../evidence/voxel-scene-29fps-001/scene-trio-stress-spatial-fix-001/image-provenance-001/IMAGE-PROVENANCE.md)
are authoritative for the target measurement. All 864 Citadel samples passed
the 12 FPS complete-frame limit. The run records firmware-rendered software
frame hashes and accepted pixel counts; the CYD has no LCD GRAM readback. It
does not establish physical panel pixel identity, optical visual acceptance,
or multi-day thermal and power-cycle endurance. The target physical run also
does not qualify the host prototype's optional depth-56 or depth-48 variants.

## Native previews

The previews below are generated at native 320×240 and stored as lossless PNG viewing copies of the RGB565-derived host captures.

![Citadel Pass: Brass Sepulchre, default camera](gallery/brass-default.png)

![Citadel Pass: steeper horizon and raised camera](gallery/brass-steeper-high-eye.png)

![Citadel Pass: Cyan Ossuary palette](gallery/cyan-default.png)

The full gallery includes all three palettes, camera and horizon comparisons, depth variants, boundary controls and adjacent motion frames. `gallery/visual-differences.json` records reproducible per-pixel comparisons and image hashes. The previous visual revision, images, README and provenance are retained in `evidence/refinement-001/`.

## Standalone host prototype: controls and visual evidence

| Control | Implementation | Host exercised values |
| --- | --- | --- |
| Horizon row | Frame control, clamped to 32–144; default 76 | 32, 54, 76, 96, 144 |
| Camera height (`params.y`) | Maps 0.0–1.0 to eye height 27–55 map units | 0.0, 0.5, 1.0 |
| Route pace (`params.x`) | Maps 0.0–1.0 to 0.25–1.5 map units/update | 0.0, 0.55, 1.0 |
| Maximum depth | Compile-time experiment switch; default 84, even values 24–84 | 84, 56, 48 |

In the current refined gallery, changing the horizon from 76 to 54 changes 40,481/76,800 pixels (52.7096%). Raising the camera from `y=0.5` to `y=1.0` at row 54 changes 30,639/76,800 pixels (39.8945%). One route update at `x=0.55` changes 23,656/76,800 pixels (30.8021%). These are host image comparisons, not LCD readbacks.

The standalone host prototype's matched depth-56 to depth-48 comparison changes 33,149/76,800 pixels (43.1628%). The archived pre-refinement comparison changed 41,915/76,800 pixels (54.5768%); its archived pair showed depth 48 removing most of the distant avenue. The current preview likewise makes depth 56 the stronger optional performance trade; depth 48 is a more severe quality reduction. Keep 56 and 48 optional. Neither reduced-depth mode has physical acceptance. The corrected trio result below measures the separate registered target source at its standard build settings; it does not qualify these prototype depth variants.

The host control verifier checks repeated deterministic output, native dimensions, horizon/camera/pace clamping, palette wrapping and visible output changes. Its 10 checks passed over 20 temporary native-size captures; the exact image digests and executable/source hashes are recorded in `evidence/host-checks/replay-control-qualification.json`. These checks establish host repeatability and the tested control behavior only.

## Standalone host prototype: memory and bounded work

| Resource or work | Bound |
| --- | ---: |
| Height field | 128×128 8-bit cells = 16,384 bytes |
| Indexed output plane | 320×240 8-bit cells = 76,800 bytes |
| Scene arena use | 93,184 bytes; 8,192 bytes below the 101,376-byte arena profile |
| RGB565 color table | 512 bytes in the scene object, outside the arena allocation |
| Projection samples/frame, depth 84 | 13,440 |
| Projection samples/frame, depth 56 | 8,960 |
| Projection samples/frame, depth 48 | 7,680 |
| Silhouette span writes | At most 76,800 pixels/frame across all columns |
| Background writes | Exactly 76,800 pixels/frame |
| Ground-plane checks | At most 66,240/frame at minimum horizon row 32 |
| Ground-plane writes | No more than the check bound; limited to low cells in the avenue |

These resource and work bounds describe `citadel_scene.cpp`, the standalone host prototype. The registered target declares a 93,184-byte arena in scene metadata, but its implementation is a separate source file. Each host-prototype projected sample performs bounded integer height, shade and material work. The one-time height-field setup uses deterministic integer hashing. The per-frame passes allocate no heap memory and use no trigonometry. The output remains 8-bit indexed until `renderSpan()` expands it through the local RGB565 table.

The 12 FPS goal allows 83,333 µs/frame, including generation, conversion, presentation and transfer. The host harness times this standalone prototype's `update()` plus RGB565 `renderSpan()` conversion, but not the LCD bus, firmware scheduling or board-specific integration. It cannot prove target performance. The separate corrected-trio run linked above measured all 864 samples of the registered `citadelpass` target below the deadline at its stated settings; those results do not apply to the host prototype's depth variants or its previews.

## Host timing evidence

The harness was built Release/O2 using Visual Studio 2022 x64, MSVC 19.38.33145.0, and ran 3,000 consecutive native-size update/render iterations for each depth. Current retained host measurements:

| Max depth | Samples/frame | Average host µs | Median host µs | P95 host µs | Maximum host µs |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 84 | 13,440 | 215 | 188 | 318 | 537 |
| 56 | 8,960 | 133 | 124 | 206 | 493 |
| 48 | 7,680 | 116 | 103 | 173 | 416 |

These numbers show the expected bounded-work trend on this x64 machine, not ESP32 throughput or FPS. The per-frame host timer includes scene update and span expansion; Windows scheduling can produce occasional outliers. `qualification-logs/host-qualification.log` contains the full build and run output.

## Reproduce

From the repository root with CMake, Visual Studio 2022 C++ tools, Python 3 and Pillow installed:

```powershell
& 'experiments/voxel-worlds-003/scene-candidates-12fps-001/citadel/qualify_host.ps1'
python experiments/voxel-worlds-003/scene-candidates-12fps-001/citadel/verify_host.py
python experiments/voxel-worlds-003/scene-candidates-12fps-001/citadel/record_provenance.py
```

The qualification script builds depth 84/56/48 host executables, regenerates the native gallery and pairwise image analysis. The verifier repeats identical frames and checks parameter boundaries. The provenance tool hashes source, build executables, gallery and qualification evidence.

To make one depth alternative without changing firmware build files:

```powershell
$src = 'experiments/voxel-worlds-003/scene-candidates-12fps-001/citadel'
cmake -S $src -B "$src/build-depth-56" -G 'Visual Studio 17 2022' -A x64 -DVISIONS_CITADEL_MAX_DEPTH=56
cmake --build "$src/build-depth-56" --config Release
& "$src/build-depth-56/Release/citadel_capture.exe" --preset 0 --horizon 54 --eye 1 --frames 160 --output "$src/gallery/depth-56-steeper-high-eye.ppm"
```

`capture.cpp` accepts `--preset 0..2`, `--horizon N`, `--eye 0..1`, `--speed 0..1`, `--frames N`, `--bench N` and `--output path.ppm`. Scene-side controls clamp horizon to 32–144 and camera/pace to 0–1. The capture contains no diagnostics or overlays.

## Exact host and target source identity

- Standalone host prototype source/header: `citadel_scene.cpp/.h`; SHA-256 `4b14b1826bf3d0af5c8f7a58915c5f7ec6e7c3f7d713539d139487613006401b` / `002b8885d53e52cfc68b536bae60e138c10476e6bee3685359365a98de3a5ca0`.
- Registered target source: `src/population/citadel_voxel.cpp`; SHA-256 `86aa96f74afcae55ffc62a6b51dbb494826647cddd04ed2b23acc2aef1f22bd8`.
- Registered target header: `src/population/citadel_voxel.h`; SHA-256 `f6144504e9512c3b5d7e042c259354f672091f861279390e50e64a855a2c100d`.
- Corrected trio source commit/tree: `1671aa12eabf3c48362a38bd02579a01575ad5e7` / SHA-256 `375f40b016d68a6b8d29dc678a981af4c82e43d144b4c187c0e6abff053d92b1`.
- Installed corrected trio app: 647,440 bytes; SHA-256 `cf365ff510855d192faa80e6621fcf589336c07c26123d485b7e1551ff33b16c`.
- Physical report: [corrected three-scene results](../../evidence/voxel-scene-29fps-001/scene-trio-stress-spatial-fix-001/analysis/PHYSICAL-RESULTS-001.md) and [image provenance](../../evidence/voxel-scene-29fps-001/scene-trio-stress-spatial-fix-001/image-provenance-001/IMAGE-PROVENANCE.md).
- Host prototype build and image hashes: `provenance.json`; repeat/control evidence: `evidence/host-checks/replay-control-qualification.json`.
- Host-only RGB565 capture harness: `capture.cpp`; isolated CMake target: `CMakeLists.txt`.
- Gallery generation and host cohort: `generate_gallery.ps1`, `qualify_host.ps1`.
- Image comparison and checks: `analyze_gallery.py`, `verify_host.py`.
- Old appearance and depth comparison: `evidence/refinement-001/`.
- The renderer is deterministic for a fixed seed, preset, route, camera, horizon and depth build. The host verifier confirms repeated output matches byte-for-byte.
- Current registered firmware timings do not mean the panel was read back. The physical report's scope is UART frame timing/software hashes; LCD GRAM readback, optical review and multi-day endurance were not performed.

## Current target disposition

The standalone host prototype remains useful for design and bounded-work
experiments. The registered `citadelpass` target passed the corrected trio's
12 FPS complete-frame limit: 9 cohorts / 864 samples, median 50,984 µs, p95
51,222 µs, maximum 51,398 µs (19.46 FPS slowest observed), with minimum free
heap 127,672 B and largest block 86,004 B. The result is tied to the exact
corrected trio image and source-tree fingerprint above. It does not establish
LCD pixel identity or visual acceptance, and it does not qualify any change to
the target source or the host prototype's optional depth-56/48 variants. Rebuild
and physically requalify a changed target image before carrying forward these
results.
