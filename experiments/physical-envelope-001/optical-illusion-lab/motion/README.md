# Optical illusion motion pack

Four native-resolution monochrome specimens for testing slow peripheral-motion
and spatial-interference illusions on the classic CYD. Each frame is generated
directly as RGB565. The code contains no drawing library, heap allocation,
scaling, overlays, text, or display/UI code.

## Specimens

| ID | Pattern | Illusion mechanism | Approximate work per output pixel* |
|---|---|---|---|
| `kLuminanceDrift` | Curved diagonal four-level ramp | Asymmetric dark → gray → white → light-gray luminance cycle; slow phase travel augments peripheral drift | ~12–16 scalar integer operations, one 4-entry level lookup; one row curve is shared by 320 pixels |
| `kRadialSequence` | Four-level angular sequence across octagonal rings | A corrected octant LUT maps all four quadrants continuously; ring-to-ring phase offsets make a Rotating-Snakes/Fraser–Wilcox style peripheral rotation field | ~26–36 scalar integer operations, reciprocal + angle + level table lookups; no per-pixel divide |
| `kCounterphaseMoire` | Two close-frequency diagonal sine carriers | Opposed phase travel generates a slowly shifting broad envelope over fine diagonal structure | ~14–20 scalar integer operations, two 256-entry sine lookups |
| `kCafeWall` | Staggered monochrome tiles with narrow mortar | Half-tile row offsets and mortar lines create false slant; quarter-pixel stepping makes the apparent shear move slowly | ~20–30 scalar integer operations plus two samples and one interpolation; row values can be shared |

\*These are source-level estimates, not measured Xtensa instruction counts or
frame-time claims. RGB565 packing and loop/control overhead are included only
approximately. Measure every candidate on the board before assigning an FPS
target.

The two first scenes use four luminance levels `[24, 72, 232, 184]` around
neutral 128. Their ordering is intentionally asymmetric. `kCounterphaseMoire`
uses two periodic carriers with a slowly advancing phase and a low-frequency
beat. `kCafeWall` uses a gray mortar plus alternating tiles. Its pattern repeats
every 40 pixels, so slow translation wraps at 640 Q4 steps and uses interpolation
between adjacent native samples to avoid a phase seam.

## Controls

`Controls` is small enough to update from serial, touch, or an existing
parameter rig without adding a new control protocol here:

- `strength` (`0..255`): scales luminance contrast. Default audition value:
  220.
- `cancel` (`0..255`): scales contrast and phase activity by
  `(255-cancel)/255`. At 255, every effect converges to neutral RGB565 gray.
- `speed` (`0..8`): phase rate multiplier. Default: 1; zero freezes the frame.
  Values above 8 are clamped. At speed 1 and 30 displayed frames/s, the angular
  and temporal phase is about one cycle per 8.5 s. The Café-wall horizontal
  translation is about 1.9 pixels/s. These rates are based on the integer
  phase formula, not on measured panel cadence.

The phase formula is `phase = (frame * speed * (255-cancel)) >> 8` with a
32-bit wrap. It is computed once per rectangle. The rendered texture is
deterministic for effect, controls, and frame number. Increase `strength` or
reduce `cancel` gradually to augment the pattern; increase `cancel` gradually
to suppress it. Avoid abrupt parameter jumps when auditioning motion.

## Integration and memory

The API is in [`motion_illusions.h`](motion_illusions.h). Use
`renderRect(effect, controls, frame, x, y, width, height, dst)` to render native
screen coordinates into a compact contiguous RGB565 tile. Rectangles must lie
inside the 320×240 output. This allows one 320×8 tile (5,120 bytes) or two such
buffers (10,240 bytes) to be rendered and transferred without reserving a full
framebuffer. `renderFrame` is provided for host previews or a system that has
already budgeted a full 153,600-byte frame. Neither function allocates memory.

The static lookup tables occupy 611 bytes (`256` sine bytes, `161` 16-bit
reciprocal entries, and `33` angle entries), excluding alignment and small
level tables. The reciprocal estimate is corrected by a bounded integer test
before selecting the angle LUT, so the radial field advances through the axes
instead of mirroring every octant. All tiles use absolute screen coordinates,
so strip boundaries produce the same pixels as a full frame. SPI/DMA costs,
panel orientation and output-buffer lifetime remain the caller's responsibility.

### Optional exact radial phase map

`buildRadialPhaseMap` prepares a one-nibble-per-pixel representation of the
radial base band and angle fine bits. `renderRadialMapRect` uses it to preserve
exact RGB565 output while avoiding per-pixel reciprocal and angle work. The
map is 38,400 bytes and belongs to the caller; it is a time/memory tradeoff,
not the default kernel path. The audition firmware exposes the comparison as
`SET,RADIAL,reference` versus `SET,RADIAL,table`. A native host comparison
checks nine phases/control combinations (691,200 equal RGB565 pixels):

```powershell
& 'C:\Program Files\LLVM\bin\clang++.exe' -std=c++17 -O2 -Wall -Wextra -Werror `
  verify_radial_phase_map.cpp motion_illusions.cpp -o .build\verify_radial_phase_map.exe
& .build\verify_radial_phase_map.exe
```

The target application has O2/O3 builds, but the table's on-device speed,
startup-build time, and 38,400-byte heap cost require a matched physical A/B
before recommending it.

`renderRect` is the efficient integration API: it computes frame state once
per tile and writes a contiguous RGB565 rectangle. `renderFrame` is its full
surface wrapper. `renderPixel` is a probe-only convenience for host samples; it
rebuilds frame state per call and should not be used as the inner pixel loop.

## Host previews and checks

Run from this directory. The Python oracle has no third-party dependency;
Pillow is used only to write PNG previews. The C++ comparison also needs a
native host C++11 compiler (Clang or GCC):

```powershell
python -S host_oracle.py --check
python -S host_cpp_check.py --compiler 'C:\Program Files\LLVM\bin\clang++.exe'
python host_oracle.py --previews previews
```

The Python oracle checks fixed-frame determinism, neutral cancellation, stopped
animation, speed clamping, sampled pixels, full-frame/strip equivalence, and
visible frame changes. It checks radial axes and fourfold symmetry, and proves
the Café-wall 40px period by verifying that a half-period differs while a full
period wraps exactly. The host C++ check compiles the actual renderer and
compares 31 complete RGB565 frames (2,380,800 pixels) plus 20 `renderPixel`
probes against the Python oracle. Pillow is required only for `--previews`,
which writes exact 320×240 PNGs, a 640×480 1:1 contact sheet, and a 1280×240
four-state radial cancellation strip. No text is composited onto effect pixels.

The C++ translation unit was also cross-compiled with the installed classic
ESP32 Xtensa toolchain using `-std=gnu++11 -Wall -Wextra -Werror` at `-O2` and
`-O3`. The unlinked object file sizes were 2,888 bytes (`-O2`) and 4,168 bytes
(`-O3`); those figures include code and read-only tables in the object, but are
not final application or flash sizes. No full firmware build, board timing,
physical display audition, FPS qualification, or human-subject perception test
has been performed by this isolated pack.

## Files

- `motion_illusions.h/.cpp` — firmware-side integer kernels.
- `host_oracle.py` — independent Python renderer, checker, and optional preview generator.
- `host_cpp_compare.cpp` / `host_cpp_check.py` — native C++ renderer versus Python oracle comparison.
- `previews/` — native-size sample images and contact sheets.
- `results/` — reproducible checker and cross-compile receipts.
- `.build/` — ignored local Xtensa object files.
