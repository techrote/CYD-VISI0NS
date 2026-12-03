# CYD cable and charged-wire study

**Retrieval tags:** CyberSand wires, colour-coded cables, cable bundle, charged
metal, jacketed wire, RGB565, cable core pulse, procedural CYD material.

## Donor provenance and interpretation

This is an independent 320x240 RGB565 interpretation of the cable palette in
CyberSand's `godot/shaders/material_palette.gdshader`. The reviewed read-only
snapshot is `5ae183cf2bce98fe667801a7b609a586bfc274be`; source SHA-256 is
`f686ca416b5b011751ddd5d38a24824742d01cb8d489b46710ee1f1fbb2a09c1`.
Related donor treatments are flair 24 (cable bundle, shader around line 1297)
and flair 41 (charged metal, around line 1596), assigned through
`material_appearance_lut.gd`. Its `LICENSE_STATUS.md` records no selected
public license. This port re-creates the broad ideas of coded jackets and
crawling current with new geometry and integer colour math; it copies no donor
shader source and does not change the donor repository.

## CYD visual model

Six independently coloured, soft-laid strands cross a deep blue-black field.
Each strand has a bent centreline, round radial shading, parallel jacket
filaments, a low halo, and a narrow metal collar near either end. Short bright
packets advance along the cores at different phases. This makes the wires read
as insulated cylindrical objects with flowing current rather than stationary
flat PCB stripes. The animation uses deterministic 30 Hz tick units.

`src/material_wires.cpp` caches six 320-entry centreline arrays for one frame.
The cache and its timestamp use 3,845 bytes of mutable memory on the current
host ABI (3,840 bytes of geometry, a 32-bit tick and one boolean). RGB565 is
written directly; there is no full-colour framebuffer, heap allocation or
secondary display buffer inside the effect. Rendering is single-owner because
the centreline cache is shared. Call `prepareWireFx(tick)` once, then render
any tiles for that tick; the render call also prepares on a cache miss.

This specimen is decorative rather than an electrical simulation. It omits
scene-dependent cable routing, conductivity/temperature state, true specular
reflection and any claim that packet motion solves a physical circuit.

## Reproduce the native check

From `experiments/physical-envelope-001`:

```powershell
wsl g++ -std=c++11 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined `
  src/material_wires.cpp tools/material_wires_check.cpp -o /tmp/material_wires_check
wsl /tmp/material_wires_check
```

The check freezes a frame hash, checks deterministic replay and time variation,
compares full-frame output with three 80-row strips and a 117x73 crop, and
checks guards and invalid-input behavior. Physical appearance, cadence and
target timing require the pinned CYD run; host results do not substitute for
those measurements.
