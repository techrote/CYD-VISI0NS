# VOXEL-WORLDS-001 evidence

- `firmware-o2.bin` is the app-only O2 build for offset `0x10000`. Its source,
  toolchain, static memory report and SHA-256 are recorded in
  [`build-manifest.json`](build-manifest.json).
- [`native-render.json`](native-render.json) records exact-size 320×240 host
  renders, their frame/state hashes and preview PNG hashes.
- These are build and host-render artifacts. The mission CYD was absent from
  COM28 at final enumeration, so this image has not been flashed and no target
  runtime, SRAM largest-block, FPS, visual-motion or endurance result is claimed.

The firmware must be matched against the mission CYD MAC before installation.
If the board appears on another live COM port, preserve its current flash and
verify the MAC before writing the app-only image. Do not use COM16 or COM27;
those were separate connected specimens at the final port check.
