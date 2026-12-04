# VOXEL-WORLDS-001 evidence

- `firmware-o2.bin` records the clean compact app-only O2 candidate for offset
  `0x10000`. Its source, toolchain, static memory report and SHA-256 are in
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
  Candidate 001 was physically installed and measured as the baseline.
  Candidate 002 is installed and booted; its repeated timing and owner camera
  review are documented in [`camera-route-002/`](camera-route-002/README.md).
  Do not infer target FPS from host render hashes.

The mission CYD is the ESP32-2432S028R at MAC `b8:bb:11:82:b2:24`. Candidate
002 was installed only at `0x10000` after MAC and partition-table checks. Its
private full-flash backup remains outside this repository. COM16 and COM27
belong to other specimens and were left untouched.
