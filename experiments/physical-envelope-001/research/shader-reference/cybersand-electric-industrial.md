# CyberSand electric and industrial finishes

**Retrieval tags:** neon shader, LED matrix, sparks, charged metal arcs,
Cloner circuitry, firework rocket, metal pipe, chainlink fence, classic ESP32,
RGB565, procedural shader port.

## Source and adaptation boundary

This independent CYD portfolio interprets the Neon (`flair == 27`), LED
(`28`), Spark (`32`), Charged Metal (`41`), Cloner (`42`), Rocket (`50`), Pipe
(`20`), and Chainlink (`19`) appearances in CyberSand's
`godot/shaders/material_palette.gdshader`. Material selection is assigned in
`godot/scripts/material_appearance_lut.gd`.

The pinned read-only donor snapshot is `5ae183cf2bce98fe667801a7b609a586bfc274be`;
the local shader SHA-256 is
`f686ca416b5b011751ddd5d38a24824742d01cb8d489b46710ee1f1fbb2a09c1`. The
donor's `LICENSE_STATUS.md` says no public license has been selected for the
original work. These are owner-directed, independent appearance adaptations;
the donor repository remains untouched and no shader source was copied into
the firmware.

CyberSand evaluates these finishes over individual simulation cells and
mixes them with incoming colour, alpha, condition, and world lighting. This
CYD portfolio instead writes complete opaque RGB565 images. It does not
recreate the scene graph, transparency, material condition, or physical
electrical/firework state.

## Material cues and CYD model

| ID / command | Donor cue | Standalone interpretation |
|---|---|---|
| 0 `DEMO neon` | Pulsing tube, traveling brightness, rare ballast faults | Three intertwined cyan, magenta and amber glass tubes on a nearly black field; their curved paths pulse, with a slim moving highlight. |
| 1 `DEMO led` | Three-pixel panel separators and slow scan/refresh bands | A dark micro-dot display with a wide, moving multicolour waveform and a quieter scan sweep. Individual diode dots remain legible at 320×240. |
| 2 `DEMO spark` | Grain twinkle, diagonal streak, occasional white points, crackle | Four deterministic embers per 8-pixel x lane rise through a navy field, with narrow warm tails, white-hot cores, and a few crackle streaks. |
| 3 `DEMO charged-metal` | Machined plate seams, brushed highlights, crawling blue arcs | Repeating gunmetal plates carry sparse cyan paths that move at an independent phase; seams and rivet glints remain anchored. |
| 4 `DEMO circuitry` | Orthogonal traces, corner nodes and a scan pulse | Teal PCB tracks and active junctions route bright data pulses around offset cells. |
| 5 `DEMO rocket` | Striped casing and white-gold activated firework | A small red-white rocket climbs from the lower edge, then opens into a multicolour, eight-direction starburst. One ascent and burst cycle lasts 150 ticks (5 seconds), fitting the gallery audition slot. |
| 6 `DEMO pipe` | Rounded horizontal highlight and repeated couplings | Three steel cylinders have shaded cross-sections, cool rim light, collar rings and moving specular glints. |
| 7 `DEMO chainlink` | Paired diagonal distance fields make diamonds | A silver woven fence reveals deep blue backlight through screen-anchored diamond apertures; small highlights travel along strands. |

These are separate geometric/material signatures, not one noise image with
eight colour swaps. In the current host previews, Rocket's later ticks show
the full burst rather than only its ignition frame. See
`evidence/material-signal-preview/tick17-contact.png` and
`tick90-contact.png` for two deterministic samples; they are host previews,
not panel captures.

## Kernel and time model

`src/material_signal.{h,cpp}` exposes effects in the table order. It samples
two cubic-smoothed integer-hash FBM fields on an 81×61 grid (four-pixel
spacing), interpolates their scalar values, and directly produces caller-owned
RGB565 strips. The two `uint8_t` fields occupy 9,882 bytes. Cache metadata is
9 bytes, for `signalFxStateBytes() == 9,891`. There is no heap allocation or
full-frame RGB buffer. The cache is single-owner; `prepareSignalFx` and
`renderSignalFx` must not overlap between tasks. Valid absolute crops and
strips reproduce the same pixels as a full frame.

Time is supplied as a nominal 30 Hz integer tick. The procedural phase uses
its low 16 bits, so the complete phase repeats every 65,536 ticks, about 36.4
minutes at 30 Hz. Arithmetic is bounded and tested at `UINT32_MAX` as well.
There is no floating-point operation in these kernels. Geometry uses fixed
point interpolation, modular screen coordinates, an integer sine table and
deterministic unsigned lattice hashing. This makes host O2/O3 RGB565 frames
bit-identical. The use of integer hash/noise deliberately changes the donor's
floating-point realization.

## Native reproduction

From `experiments/physical-envelope-001` under WSL Ubuntu 24.04:

```sh
g++ -std=c++11 -O2 -Wall -Wextra -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer \
  src/material_signal.cpp tools/material_signal_check.cpp \
  -o /tmp/material_signal_check
/tmp/material_signal_check
```

The equivalent `-O3` run also passes. The checker freezes low-byte-first
RGB565 FNV-1a hashes at tick 17, verifies replay, one-tick changes, distinct
effect frames, a 13-row strip assembly, a 119×87 crop, guard words and invalid
input no-ops, and hashes at `UINT32_MAX` without overflow. Current tick-17
hashes are:

| Scene | FNV-1a |
|---|---:|
| Neon | `31319bdb` |
| LED | `7caa5717` |
| Spark | `e77dd9fb` |
| Charged Metal | `1311fdf5` |
| Circuitry | `4257661c` |
| Rocket | `6eee1a57` |
| Pipe | `f8c3d1d8` |
| Chainlink | `0079c2ec` |

These results establish deterministic host correctness only. Target build
memory, ESP32 timing, LCD-GRAM equality, and sustained physical appearance
must be reported by the parent materials campaign; this card makes no target
or physical performance claim.
