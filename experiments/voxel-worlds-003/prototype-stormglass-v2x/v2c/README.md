# Stormglass v2c — Tidecrown Catenary

**State:** isolated native-resolution prototype. It is not registered in the firmware, has not been flashed, and has no physical FPS qualification.

`../src/stormglass_v2c.cpp` contains the scene implementation. Its unique factory is `makeStormglassV2c()`; it deliberately does not alter the shared scene registry or firmware sources.

**Source provenance:** prototype work began from repository `HEAD` `49538dc1270301e1679c9b5d112a0bc6036b5837`, using the v2b projection approach and the shared `Scene`, sine-table and common helper contracts. The new route, reef gates, terrain waves, palette indices, metadata and depth budget are local to v2c. Current source SHA-256: `4a2a6cade9730fe68e9fe9e1d504c0f9190c044fc8e4bd56f1370e89ddca20f8`.

## Scene design

Tidecrown is a low forward flight along a bright, broken current between two stepped basalt reef walls. The walls open at different points along a gently bending route, alternating broad ocean views with close headlands. The view stays HUD-free and uses the native 320×240 output.

The three scene presets adjust the tide palette indices, reef strata and gate phase. `FLIGHT PACE` changes forward travel speed. `TIDE CLEARANCE` raises the camera within a small bounded range. `setHorizonRow` remains available to the lightweight shared horizon control.

The terrain's broad wave components repeat exactly across the wrapped 128×128 map. Wall gates use a 32-row period, which also tiles exactly. A few one-level hashed surface details are intentionally less regular.

## Memory and work budget

| Resource | Prototype use |
| --- | ---: |
| Arena height field | 16,384 B |
| Arena packed 4-bit material field | 8,192 B |
| Arena native-resolution indexed image | 76,800 B |
| **Arena state** | **101,376 B** |
| Scene object, clean build | 1,272 B |
| Scene state plus object | 102,648 B |
| Projection bound | 256 depth / 4 step = 64 samples per column |
| Projection samples observed in instrumented host run | 20,480 per frame (320 columns × 64) |

The figures exclude caller-owned display buffers, worker stacks and the palette. The prototype uses no PSRAM. The host counter is compiled out of a clean build; it adds a 320-byte per-column array and is not part of the 1,272-byte production scene-object figure.

The projection reached the full 64 samples for every column in all measured host frames, so the current image does not benefit from early depth termination. This is a useful predictable upper bound, but it leaves optimization headroom. The bound is 20% below v2b's 25,600 samples, which does not imply a 20% FPS gain: image writes, compiler output, SPI transfers and contention still need matched hardware measurements.

## Host audition

The host renderer compiles the isolated scene with MSVC 14.38 at O2 and writes nine native-resolution PNG previews, three route times for each preset. It uses the production Tidal palette anchors. Run from the repository root:

```powershell
cmd.exe /c experiments\voxel-worlds-003\prototype-stormglass-v2x\v2c\build_host_preview.cmd
python experiments\voxel-worlds-003\prototype-stormglass-v2x\v2c\preview.py
python experiments\voxel-worlds-003\prototype-stormglass-v2x\v2c\make_contact_sheet.py
cmd.exe /c experiments\voxel-worlds-003\prototype-stormglass-v2x\v2c\build_host_size_probe.cmd
experiments\voxel-worlds-003\prototype-stormglass-v2x\v2c\build-size\stormglass_v2c_size.exe
```

The host harness checks successful arena initialization at exactly 101,376 bytes, checks that 96 updates change the state hash, records the projection count, and saves frames 0, 48 and 96. The size probe builds the scene without instrumentation and reports `production scene object bytes=1272`.

![Preset 0 at frame 0](../v2c/previews/stormglass-v2c-preset-0-frame-000.png)

![Preset 0 at frame 48](../v2c/previews/stormglass-v2c-preset-0-frame-048.png)

![Preset 0 at frame 96](../v2c/previews/stormglass-v2c-preset-0-frame-096.png)

The labelled sheet below places presets in columns and route time in rows. The PNG panels above it remain untouched native-resolution captures.

![Three presets across three route times](previews/stormglass-v2c-contact-sheet.png)

## ESP32 compile-only probe

`target_src/probe.cpp` includes the prototype implementation and common sine table in a private build-only sketch. The custom PlatformIO configuration writes all output beneath this folder. From the repository root:

```powershell
python -m platformio run -d . -c experiments/voxel-worlds-003/prototype-stormglass-v2x/v2c/platformio.v2c-probe.ini -e v2c-probe
```

The compile used the repository's Espressif 32 7.1.3 / Arduino ESP32 2.0.17 / Xtensa GCC 8.4 toolchain settings, O2, 240 MHz CPU and 40 MHz flash. It completed successfully. The final minimal linked probe reported 245,601 B flash and 21,032 B static RAM, including its Arduino startup/framework. Its `firmware.bin` SHA-256 is `1d2bd956e0393446dcece239ca27c32c76bf4f23544eed3334502320d36a5aa1`. This is compile evidence only; it is not a production firmware size, runtime heap result or board test.

## Pending qualification

- Integrate only after the active voxel PR merge and review the scene against v2a/v2b on the same CYD.
- Measure actual frame time with single- and dual-core paths at matched palette, depth and display settings.
- Check gate visibility and camera coherence across the full 128-row route, especially at the wrap seam.
- Compare a shorter optional far depth for image quality and frame-time headroom.
- Confirm owner-approved flash procedure and physical framebuffer appearance before any performance claim.
