# Contrast and grayscale illusion mini-pack

Four deterministic, native-resolution RGB565 scenes for the classic ESP32 CYD.
The implementation is standalone and has no display-driver, audio, network,
Arduino, heap-allocation, or floating-point dependency.

## Scenes

| Scene | Visual mechanism | `strength` at 255 | Approx. integer work / pixel |
| --- | --- | --- | ---: |
| `InvertMix` | Crossed diamond/lattice luminance field blended toward its complement | Full inversion | 24–32 |
| `ScintillatingGrid` | Canonical dark field, medium-gray rails, and white disks at rail intersections; dark spots may appear inside the stable white disks in peripheral vision | Maximum rail/node contrast | 13–17 |
| `SimultaneousContrast` | Two identical, unbordered gray targets directly on dark and light surrounds | Maximum surround difference | 14–18 |
| `CornsweetEdge` | Opposing narrow luminance ramps beside broad regions of identical luminance | Maximum edge contrast | 8–12 |

These are algorithm-level estimates, not measured LX6 instruction counts. They
include the grayscale-to-RGB565 pack and exclude loop/address overhead, LCD
transfer, and the small per-row parameter setup. Constant divisions and modulo
operations are compiler-dependent. The ESP32 target build and physical FPS must
be measured after integration in the test firmware.

At 320×240, one frame is 76,800 pixels. The output rate is 1.8432 Mpixel/s at
24 FPS and 2.304 Mpixel/s at 30 FPS. Multiplying those rates by the rough counts
above gives a compute-only planning range; it does not include SPI bandwidth or
driver overhead.

## Controls and animation

`Controls` carries `strength` (0..255), `MotionMode`, and `phase` (0..511).
`Static` uses the exact configured strength. `Augment` applies a smooth eased
triangle envelope from zero to the configured strength and back to zero.
`Cancel` reverses that envelope, moving from the configured strength to zero and
back. The envelope has zero slope at both ends, so it changes continuously
without a strobe or abrupt per-frame switch. `phase` is caller-controlled and
therefore works as an externally modulatable parameter; incrementing it once
per frame gives a full cycle in about 17.1 seconds at 30 FPS or 21.3 seconds at
24 FPS. Advance it more slowly or hold it fixed for controlled benchmarks.

For `InvertMix`, `strength` is the blend amount. The public `invertMix(Y, mix)`
implements the exact 8-bit interpolation

```text
Yout = round((Y × (255 − mix) + (255 − Y) × mix) / 255)
```

At `mix=0`, luminance is unchanged. At `mix=255`, black and white exchange
values. At `mix=128`, all input values converge to mid-gray (127 or 128 after
rounding). Intermediate values preserve a continuously decreasing amount of
contrast. Set `strength` directly with `motion=Static` for any point on the
fade, or have an external controller sweep it monotonically from 0 to 255 for a
one-way black/white exchange. The host preview set includes mix values 0, 64,
128, 192, and 255.

Each of the other three scenes uses the same strength envelope to increase or
cancel its defining contrast cue. No effect relies on changing actual display
refresh timing.

`SimultaneousContrast` uses two identical 63×63 luminance-128 square targets.
The target pixels meet their respective dark and light surround pixels
directly, so an outline does not add a second contrast cue.

### Scintillating-grid polarity

`ScintillatingGrid` intentionally uses the canonical dark-field polarity. At
full strength its source luminances are black background 0, medium-gray rails
118, and white intersection disks 255. The white disks are drawn once per frame
and remain stable: any dark spots perceived inside them come from the visual
illusion during peripheral viewing or gaze movement, not firmware flicker. The
published stimulus uses a gray-bar Hermann grid on black with luminance-increment
disks at the intersections ([Schrauf, Lingelbach & Wist, *The Scintillating Grid
Illusion*, Vision Research 37 (1997), PMID 9196721](https://pubmed.ncbi.nlm.nih.gov/9196721/)).
The refreshed preview therefore documents the actual stimulus polarity; it does
not claim that a host image can verify a viewer's perceptual response.

## Integration and memory

Include `contrast_inversion.h/.cpp` in the laboratory target and call:

```cpp
contrast_inversion::Controls controls = {220,
    contrast_inversion::MotionMode::Static, 0};
uint16_t scanline[contrast_inversion::kWidth];
contrast_inversion::renderRow(
    contrast_inversion::Effect::SimultaneousContrast,
    controls, y, scanline);
```

`renderRow` writes one 320-pixel row (640 bytes), so the normal streaming path
does not need a framebuffer. `render` is available for a caller that already
owns a 320×240 RGB565 buffer (153,600 bytes). The row renderer produces the same
pixels as the full-frame renderer; the host checker compares them row by row.
Both paths produce native 320×240 content with no scaling, overlays, or labels.

For a controlled performance comparison, hold `strength` and `phase` fixed,
measure kernel-only generation separately from the display transfer, then test
`Augment`/`Cancel` with a slow phase increment. Keep gray output and optional
blend paths as separate measured variants if integrating additional compositing.

## Reproduction and evidence

`host_check.cpp` is the host oracle/checker. It exhaustively checks all 65,536
`(Y, mix)` pairs, verifies inversion endpoints and envelope endpoints, checks
scene-specific luminance invariants, and confirms row/full-frame equivalence.
It writes PPM frames. `make_previews.py` compiles and runs that checker, then
exports 320×240 PNGs plus a 2×2 contact sheet made by tiling four native-size
frames without rescaling. Previews are generated on the host; they are not LCD
readbacks or physical screenshots.

With `g++` or `clang++` on `PATH`:

```sh
python make_previews.py
```

On Windows when LLVM is installed outside `PATH`:

```powershell
$env:CXX = 'C:\Program Files\LLVM\bin\clang++.exe'
python .\make_previews.py
```

The source is C++11-compatible. The checker requires only a host C++ compiler
and Python standard library. Output files are written under `previews/`.

### Host-generated previews

The contact sheet order is invert mix 64, scintillating grid, simultaneous
contrast, and Cornsweet edge. Individual inversion-transition images are also
included below; their full pixel dimensions remain 320×240.

![Four native-size host-rendered scenes tiled without scaling](previews/contact_sheet.png)

| Image | Parameter |
| --- | --- |
| [Invert mix 0](previews/invert_mix_000.png) | Source luminance |
| [Invert mix 64](previews/invert_mix_064.png) | Partial inversion |
| [Invert mix 128](previews/invert_mix_128.png) | Midpoint, contrast collapse |
| [Invert mix 192](previews/invert_mix_192.png) | Mostly inverted |
| [Invert mix 255](previews/invert_mix_255.png) | Full black/white exchange |
| [Scintillating grid](previews/scintillating_grid.png) | Full contrast |
| [Simultaneous contrast](previews/simultaneous_contrast.png) | Full surround difference |
| [Cornsweet edge](previews/cornsweet_edge.png) | Full edge contrast |

**Qualification status:** host-checked; the renderer translation unit also
compiled for classic ESP32/LX6 as a 6,244-byte relocatable object with
`xtensa-esp32-elf-g++` 8.4.0 (`crosstool-NG esp-2021r2-patch5`), using
`xtensa-esp32-elf-g++ -std=gnu++11 -O3 -mlongcalls -mtext-section-literals -c contrast_inversion.cpp`.
The reported size is the resulting `.o` file length in bytes. That is a compile
check only: no firmware link, flash, LCD timing, visual audition, or sustained
hardware qualification has been performed for these four scenes. The work was
added in the `lab/cyd-retro-hq32-001` working tree at base revision
`403f98dde28492f5271b814eae4fe4f34034505d`.
