# VOXEL-WORLDS-001 evidence

- `firmware-o2.bin` is the clean compact app-only O2 candidate for offset
  `0x10000`. Its source, toolchain, static memory report and SHA-256 are recorded in
  [`build-manifest.json`](build-manifest.json).
- `firmware-o2-precompact-allocation-failure.bin` preserves the first image
  that was physically installed. That 125,952-byte arena failed to allocate;
  its recorded heap and largest-block observation explain the compaction.
- [`firmware-reproducibility.json`](firmware-reproducibility.json) confirms
  exact independent rebuilds of the app, ELF, partition table, bootloader and
  boot-app image from the recorded clean source.
- [`native-render.json`](native-render.json) records exact-size 320×240 host
  renders, their frame/state hashes and preview PNG hashes.
- The native host renders are reproducible build artifacts, not LCD captures.
  The compact candidate still requires a physical startup check for boot,
  display-buffer and Arena allocation, then target frame timing. Do not infer
  target FPS from host render hashes.

The mission CYD is the ESP32-2432S028R at MAC `b8:bb:11:82:b2:24`. Install only
the app at `0x10000`, after checking that MAC and the existing partition table.
Keep the private full-flash backup outside this repository. COM16 and COM27
belong to other specimens and must remain untouched.
