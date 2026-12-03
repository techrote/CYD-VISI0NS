# Shader-texture flow pair

Two compact, native-resolution RGB565 shader-style textures for the classic
ESP32 CYD. The output contains only effect pixels: no labels, UI, text, scaling,
display driver, or framebuffer allocation is required by the kernel.

## Effects

| ID | Effect | Visual structure | Work per pixel (source estimate) |
|---:|---|---|---:|
| 0 | `kSilkFlow` | Two-stage domain warping bends broad silk ribbons; three carriers and a chroma warp create nested color bands. | 8 quarter-wave sine lookups plus integer color/gain work. |
| 1 | `kBraidedCurrents` | Two warped diagonal current families interfere into bright crossing ridges and dark channels, with a separate harmonic steering hue. | 6 quarter-wave sine lookups plus integer crossing/color work. |

The estimates count the visible source-level operations only. They are not
Xtensa instruction counts or frame-rate claims. Both kernels are deterministic
from effect, controls, and frame number and use no floating point,
variable-divisor division, allocation, or mutable global state. Divisions in
the pixel formulas use compile-time constants; the Xtensa O2/O3 builds pass.

## Controls and integration

`shader_flow.h` provides `renderRect(effect, controls, frame, x, y, width,
height, dst)` and `renderFrame(...)`. The rectangle uses absolute native
coordinates and writes a compact contiguous RGB565 tile. Rectangles outside
320×240 or invalid output pointers are ignored.

- `strength` scales output gain from black (0) to the palette's full level
  (255).
- `hue` rotates the 64-entry gradient by 0–63 positions.
- `speed` sets phase steps per displayed frame; values are clamped to 0–8.
- `frame` is caller-owned. Phase is `(frame × clamped_speed) mod 256`; speed 0
  freezes the texture.

The static sine and RGB565 tables occupy 193 bytes of read-only data. The
render functions allocate no memory and require no full-frame buffer. A pair
of 16-row transfer tiles would still use 20,480 bytes of caller-owned DMA RAM.

## Reproduce checks and previews

Run in this directory:

```powershell
python -S host_oracle.py --check
python host_cpp_check.py --compiler 'C:\Program Files\LLVM\bin\clang++.exe'
python host_oracle.py --previews previews
```

The Python oracle checks deterministic phase wrap, motion, hue and strength
controls, speed clamping, full-frame versus irregular row strips, a native ROI,
color variety, and effect distinction. The C++ checker compiles the actual
kernel and compares eight entire 320×240 RGB565 frames against the independent
Python oracle. Pillow is only needed for PNG generation. The four previews are
native 320×240 renders with no captions or scale changes.

`BUILD-CHECK.md` records the exact O2/O3 Xtensa compile commands, object sizes,
compiler version, source hashes, oracle results, and C++/Python frame hashes.
These are compile and host-equivalence results only. The effects have not been
integrated into the audition firmware, measured on the CYD, or visually
qualified on its LCD. Physical frame time and 24/30 FPS eligibility remain
open.
