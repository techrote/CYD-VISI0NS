# Shader-style optical textures

Two native-resolution RGB565 effects intended for the classic ESP32 CYD:

1. **Liquid Crystal** layers two high-frequency wave fields with a signed
   domain warp and a broad macro wave. The hue drifts with the fields, while
   interference energy modulates luminance. It aims for birefringent plates,
   liquid-crystal domains, and gem-like color boundaries.
2. **Thin-Film Moiré** crosses close-slope carriers, low-frequency detuning,
   turbulence, and a slower macro wave. The result forms woven iridescent bands
   with broad interference regions under the fine carrier.

The renderer has no floating point, heap allocation, display calls, scaling,
labels, or overlays. Each effect writes caller-owned row strips, so a full
153,600-byte framebuffer is not required. The renderer uses a 64-byte
quarter-wave sine table and computes saturated RGB565 color directly.

## Controls and interface

Include the header and implementation, reserve a native-width strip, then
render it:

    uint16_t strip[shader_textures::kWidth * 16];
    shader_textures::Controls controls = {220, 72, 4};
    shader_textures::renderRows(
        shader_textures::Effect::LiquidCrystal,
        strip, first_row, 16, controls, frame);

The amount control sets luminous amplitude from 0–255; zero retains the dark
base value. Hue shifts the cyclic palette. Speed is clamped to 0–8 and advances
the 8-bit temporal phase as floor(frame × min(speed, 8) / 4), modulo 256.
At speed 1 a full phase cycle takes 1,024 frames (34.1 seconds at 30 fps); at
speed 4 it takes 256 frames (8.5 seconds at 30 fps). Speed 0 freezes the
texture. An application should advance frame from its own monotonic clock and
hold it fixed during a benchmark.

## Work and performance limits

| Effect | Wave-table reads per pixel | Distinct fields | Main cost |
|---|---:|---|---|
| Liquid Crystal | 4 | 2 carriers, one nonlinear warp, one macro envelope | Signed arithmetic, hue wheel and RGB565 conversion |
| Thin-Film Moiré | 7 | Detuned carriers, turbulence, beat, ripple, macro envelope | Additional sine lookups and hue wheel conversion |

These source counts are a rough guide, not LX6 instruction counts. A 320×240
frame has 76,800 pixels and the LCD still receives a full RGB565 frame. The
O2/O3 object sizes below are unlinked translation-unit sizes, not final
firmware size. No CYD FPS claim is made; integrate into the standalone audition
firmware and measure kernel time separately from completed-frame service time.
Both effects are deliberately rich enough that physical p95 timing is required
before selecting a default speed or promising 30 fps.

The buffer cost is set by the caller. For example, one 16-row RGB565 strip is
10,240 bytes; the shader kernels have no writable global memory.

## Host reference and previews

The Python host oracle is an independent integer reference. It explicitly
checks speed-zero freeze, speed clamping at 8, a full temporal phase wrap,
amount-zero dark base, and the smooth hue 0/255 endpoint. It also checks
deterministic animation, color variety, and 13-row strip/full-frame equality.
The C++ checker renders six full 320×240 RGB565 frames through strips and
checks sampled renderPixel probes. The preview builder compiles that C++
renderer with warnings as errors and compares all 460,800 output bytes against
Python. Pillow is imported only for PNG conversion.

With LLVM installed at the default Windows path:

    $env:CXX = 'C:/Program Files/LLVM/bin/clang++.exe'
    python make_previews.py

To run the oracle, C++ comparison and raw-reference generation without Pillow:

    python -S make_previews.py --check-only

The host run passed all explicit control checks and six exact C++/Python RGB565
comparisons. Previews are generated from the oracle, not read from the CYD:

| Effect | Native-sized host preview |
|---|---|
| Liquid Crystal, phase 96 | ![Liquid Crystal](previews/liquid_crystal_096.png) |
| Thin-Film Moiré, phase 96 | ![Thin-Film Moiré](previews/thin_film_moire_096.png) |

All six host output hashes and source hashes are in
previews/manifest.json. Raw native RGB565 files are under references/.

## Classic ESP32 compile check

Run the target-only O2/O3 translation-unit checks with Xtensa GCC:

    python target_build.py

The current builds pass with -Wall -Wextra -Werror. O2 object size is
13,192 bytes; O3 is 13,288 bytes. Compiler logs, object hashes, source hashes,
and explicit limits are in results/target-build-manifest.json. These checks do
not link the integrated application and do not measure the physical display.
