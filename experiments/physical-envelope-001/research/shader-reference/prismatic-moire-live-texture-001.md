# PRISMATIC-MOIRE-001 — live interference texture

**Status:** standalone host-validated RGB565 kernel; not registered in the live
gallery and not physically qualified.

## Integration hook

`src/material_prismatic.h` exports one rendering entry point:

```cpp
void vl::renderPrismaticTexture(uint16_t* dst, int x0, int y0, int width,
                                int rows, uint32_t tick);
```

Pass the caller-owned contiguous tile buffer, its absolute screen origin,
dimensions, and a nominal 30 Hz presentation tick. The function renders
native 320x240 pixels, accepts exact full-frame crops and strips, and allocates
no framebuffer or persistent state. A caller can dispatch it directly for an
effect ID; it needs no `prepare` call.

## Visual construction

This is an original local prismatic interference texture, not a line-for-line
port of a CyberSand material branch. The oil reference informed the subdued
substrate and spatially connected hue shifts. Three unequal fixed-point phase
carriers cross in a slowly moving, smooth 48-pixel value-noise warp. Each
carrier contributes to RGB565 colour. Three correlated Boolean threshold
planes modulate the channel balance at their moving overlaps, making the
crossings act as a color-control structure rather than static glyphs or an
independent overlay. There is no scaling, text, HUD, or test pattern.

The 64-sample Q0.7 sine table uses Q8 linear phase interpolation, so the phase
can move smoothly between table entries. A hashed four-corner value-noise
sample moves by fractional pixel offsets; cubic smoothstep on the lattice
fraction avoids visible cell boundaries. All temporal state comes from `tick`,
so the same input renders the same frame and time does not advance by render
count inside the kernel.

The fixed tick-17 RGB565 hash is `3b9b58a3`. The host checker reports 770 unique
RGB565 values and 8,292 pixels changing between ticks 17 and 18. These describe
the deterministic host frame only; they are not panel measurements or a
performance claim. The unscaled 320x240 host preview is
[`prismatic-t017.png`](../../evidence/material-prismatic-host-001/prismatic-t017.png)
(the matching raw PPM is alongside it).

## Memory and qualification

The module has no mutable global arrays and performs no heap allocation. It
uses a 64-byte sine table in read-only storage and local scalar intermediates;
the caller owns the output tile. A full frame is 153,600 bytes only when the
caller chooses to render one contiguous frame. Current cost includes four
32-bit lattice hashes plus three interpolated oscillator samples per output
pixel; benchmark on the classic ESP32 before selecting it as a default effect.

`tools/material_prismatic_check.cpp` verifies the frozen hash, repeatability,
frame-to-frame motion, 13-row strips, an arbitrary crop, rich RGB565 output, and
invalid-argument guard preservation. Host O2 and O3 builds pass with
`-Wall -Wextra -Werror -fsanitize=address,undefined`. Reproduce from the
experiment root with:

```sh
g++ -std=c++11 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined \
  -fno-omit-frame-pointer src/material_prismatic.cpp \
  tools/material_prismatic_check.cpp -o /tmp/material_prismatic_check_o2
/tmp/material_prismatic_check_o2
```

Change `-O2` to `-O3` and the output name for the second host profile. The
integrated `cyd-materials-o2` and `cyd-materials-o3` target images now build
successfully. The O2/O3 packages and exact build-source snapshot are under
`evidence/material-caustics-prismatic-candidate-001/`. The live CYD render,
target cost, and sustained stability remain to be measured physically.
