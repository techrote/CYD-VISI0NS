# Shader textures: caustics and marble

Two deterministic, native-resolution color fields for the classic ESP32 CYD.
They are small shader-like kernels: nested coordinate warps, interference,
nonlinear focusing, and palette lookups create broad texture with fine veins.
The LCD is not modified here; the pack contains no firmware UI, labels,
scaling, heap allocation in the render path, or floating-point math.

## Effects

### Pool caustics

Three coupled sine sheets are warped by slower transverse waves. The sum of
pairwise field products and contour differences produces luminous convergence
lobes and darker blue pools. Its regularity is intentional: it evokes a shallow
pool seen through moving surface waves while keeping its field deterministic
and cheap enough to phase-step on the LX6.

![Pool caustic interference at native 320×240 resolution](previews/pool_caustics-frame47.png)

### Turbulent marble

Two slower warps bend a broad fiber phase and a finer grain phase. A third
phase feeds back into the vein brightness. The result is a layered pigment
texture with continuous, distorted ribbons rather than a repeated tile grid.

![Turbulent marble at native 320×240 resolution](previews/turbulent_marble-frame47.png)

Both previews show frame 47 at controls `{strength=220, speed=3, hue=19,
phase=37}`. The PNGs are host renders, not LCD captures.

## Reusable API

`src/shader_textures.h` declares `shader_caustics::renderRect`. It accepts a
scene, compact controls, frame number, native-coordinate rectangle, and caller
owned RGB565 output. The phase is `(controls.phase + frame * speed) mod 256`;
speed is clamped to `0..8`, hue rotates the effect palette, and strength scales
texture amplitude. Use screen-coordinate rectangles to render 16-row DMA tiles
without reserving a full-frame buffer.

The render path uses 256-entry sine and RGB565 palette tables. Table payload is
1,280 bytes before alignment (256 sine bytes plus two 256-word palettes). Source
work estimates per pixel:

| Effect | Table reads | Main arithmetic | Target cost status |
|---|---:|---|---|
| Pool caustics | 5 sine + 1 palette | Two transverse warps, three coupled waves, three pair products, contour weighting | Not yet measured on target |
| Turbulent marble | 6 sine + 1 palette | Three nested warps, broad/fine field mixing, vein shaping | Not yet measured on target |

These are source-level operation descriptions, not instruction counts or FPS
claims. `results/xtensa-build.json` records compile-only classic ESP32 LX6 O2
and O3 object receipts. A complete application and physical display run are
still required to measure linker size, SRAM use, LCD service time, and visible
motion.

## Reproduction

Run from this directory. Python's standard library is enough for oracle checks;
Pillow is used only for PNG output.

```powershell
python tools/generate_tables.py
python -S host_oracle.py --check --output results/host-check.json
python tools/host_cpp_check.py --compiler 'C:\Program Files\LLVM\bin\clang++.exe'
python host_oracle.py --previews previews
python tools/build_xtensa.py
```

The host C++ check compares 16 full frames per effect against the independent
Python reference (32 frames, 2,457,600 pixels total). Cases include speed 9
versus 8, hue 0/255, strength 0/255, base-phase carry across 255, speed-zero
frames at zero and `UINT32_MAX`, the 255-to-256 frame step, and a maximum-frame
speed-8 case. For each effect, the native C++ harness also stitches 16-row
strips and compares a nonzero-origin `(23,29) 73×41` rectangle against a full
frame. The checker asserts clamp/freeze/wrap equivalence and strength/hue
endpoint behavior. Previews and RGB565LE references are generated at 320×240
without labels or borders.

## Provenance and limits

- `src/shader_textures.cpp` and `src/shader_textures.h`: allocation-free RGB565
  renderers.
- `src/shader_tables.h`: generated sine/palette data.
- `tools/generate_tables.py`: deterministic table generator.
- `host_oracle.py`: independent Python render/check/preview implementation.
- `tools/host_cpp_compare.cpp` and `tools/host_cpp_check.py`: complete-frame C++
  versus Python equality check.
- `tools/build_xtensa.py`: warning-clean O2/O3 compile-only LX6 receipts.
- `results/pack-manifest.json`: hashes for source and evidence files.

No CYD hardware was accessed for this pack. Visual quality, exact physical
frame rate, color reproduction, and sustained-run stability remain unqualified.
