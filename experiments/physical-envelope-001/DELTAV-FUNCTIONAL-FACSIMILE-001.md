# Delta-V inspired playable CYD prototype

## Intent

Build a small, playable clean-room tribute for the classic ESP32 CYD. This is
not a port of the original DOS program and uses no game assets or code. The
reference site describes Delta V as a 1994 first-person sci-fi/flight game with
a fixed virtual trench route, obstacles such as helixes and narrow gates, and
collision damage: [game information](https://www.bestoldgames.net/delta-v).
The attached screenshots are visual direction only. Develop the 3D game world
and cockpit as separate scenes, not a cockpit overlay on top of the world. Give
the world scene and playable route priority: depth, perspective, parallax, and
approaching geometry come first. A standalone cockpit scene follows after.

## User constraints

- Render directly to the CYD's native 320×240 RGB565 canvas. No reduced-size
  framebuffer and no scaling.
- Do not draw text, HUD labels, reticles, or test-pattern overlays.
- Use low-depth packed layers (1bpp masks, RGB222/RGB2222 or 2-bit indexed
  color) to compose richer geometry, expanding only the final output pixel to
  RGB565. Avoid multiple full-frame RGB565 buffers.
- Keep the existing materials gallery and shader scenes intact. The playable
  mode is separate and should not replace the baseline `rocket` effect.
- No audio or network features. Keep CPU at 240 MHz and LCD writes at 40 MHz.

## Scene order

1. **World-first trench scene and playable route.** The default gameplay view
   contains only the world: deep perspective, moving trench walls, gates,
   helixes, obstacles, targets, projectiles, and collision feedback. No cockpit
   console or HUD overlay is composited onto it.
2. **Standalone cockpit scene.** Build as a separate gallery effect. It may
   show native low-bit structural cockpit forms inspired by the references,
   but no text, labels, reticle, or test pattern. It is not combined with the
   game world unless the owner later requests that composition.

## First playable slice

Implement one endless short trench run at native resolution:

- Touch drag steers the craft laterally; a tap fires. Confirm the specific CYD
  touch controller and calibration before depending on it. Serial left/right/
  fire commands may remain as a development fallback, not as the only way to
  play on the panel.
- A deterministic forward-progress state drives perspective depth, corridor
  motion, and a small set of procedural obstacles (broad gate, broken gate,
  helix). The course repeats with a changing seed after a completed segment.
- Collision moves the craft back briefly and triggers a bounded damage flash;
  leaving the trench also penalizes progress/armor. Firing projectiles can
  break a target or obstacle and produce a short low-depth particle burst.
- Provide state through image changes in the scene itself. Keep text, score
  labels, crosshair, and patterned overlays out of the image.
- The gameplay loop uses a separate command/mode from `DEMO materials` and
  returns cleanly to the normal gallery.

## Performance and validation

Treat p95 completed-frame interval ≤41,667 µs as the 24 Hz target, measured on
the real COM28 panel at fixed clocks. This is a command/display-completion
measurement, not proof of optical scanout. Preserve the high-quality material
scenes; any lower-quality option must stay separately named and opt-in. If the
full-quality goal proves unattainable after the exact-output and tile/pipeline
work plus one optional low-cost variant, record the best result and move on.

Validate the pure game-state transitions and packed composition with a host
oracle: steering bounds, gate timing, collision/damage, firing, deterministic
replay, native 320×240 output, row-tile equality, and no input cross-talk with
serial lab commands. Then build both O2/O3 images, inspect RAM and flash, and
physically qualify input, play feel, frame intervals, collisions, and recovery
on the verified CYD. Keep the image and source hash with the raw sample data.

## Implementation status

Early firmware implementation is present. The world-only trench renderer and
standalone cockpit renderer have independent `DEMO` and `SNAP` entry points.
`PLAY deltav` adds touch drag steering, tap-to-fire, a brief target removal on a
successful hit, and a backward progress jolt on collision. `FLIGHTFRAMES`
measures raster and LCD completion timing for both standalone scenes. The CYD's
XPT2046 touch controller uses VSPI pins CS 33, SCLK 25, MOSI 32, and MISO 39;
`TOUCHCHECK` is provided for on-board calibration.

Native O2/O3 target builds pass and are packaged in
`evidence/deltav-scenes-target-candidate-001/`. These are build results only:
the candidate has not been flashed, touch coordinates have not been confirmed
on this image, and the frame rate and play feel remain unmeasured. The world
scene is the priority; its current far/mid/near previews and render API are in
`evidence/material-trench-flight-candidate-001/`. The cockpit remains an
independent, simpler companion scene. Sonic stage concepts are summarized in
[SONIC-GENESIS-SPECIAL-STAGES-RESEARCH-001.md](SONIC-GENESIS-SPECIAL-STAGES-RESEARCH-001.md)
as a separate future direction.

The standalone cockpit preview is at
`evidence/material-cockpit-candidate-001/cockpit-t017.png`; the separate
world-only far/mid/near set is at
`evidence/material-trench-flight-candidate-001/`. They are independent host
renders and have not been captured from the mission LCD.
