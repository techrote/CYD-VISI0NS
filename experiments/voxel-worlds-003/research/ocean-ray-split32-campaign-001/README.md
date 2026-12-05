# Split-Q15 campaign evidence

This folder contains the raw host cohorts, comparison JSON, native test
outputs, byte-identical galleries, source snapshots and target O2 application
binary for OCEAN-RAY-SPLIT32-001.

## Provenance

- Date: 2026-12-04
- Source branch: `lab/voxel-worlds-001`
- Native reference flags: `VISIONS_OCEAN_Q12_RAY=0`,
  `VISIONS_OCEAN_SPLIT_Q15_RAY=0`
- Native candidate flags: `VISIONS_OCEAN_Q12_RAY=0`,
  `VISIONS_OCEAN_SPLIT_Q15_RAY=1`
- Host executable: Release `display_scene_benchmark`, 120 samples and 20
  warmups, scene `squallglass`, three presets; cohort A and B were captured in
  opposite orders.
- Target command: `pio run -e cyd`, using PlatformIO espressif32 7.1.3,
  Arduino-ESP32 2.0.17, Xtensa GCC 8.4.0, GNU C++17, `-O2`, CPU 240 MHz and
  display SPI 40 MHz.
- Target size: 40,732 bytes static RAM, 554,845 bytes flash; app binary
  555,216 bytes.
- App binary SHA-256:
  `1DB19D415BE2C6FA5E2A77ADE12EE757010329BFBA3B42DE081398B0DE4B5F8E`
- ELF SHA-256:
  `7E747170146B8781F4763AD8A52D6CDC9D868ED01F0B7857419B696EC0FDDEB7`
- Exact-reference target recipe: root-level
  `platformio-ray-reference.ini`, selected with
  `pio run -c platformio-ray-reference.ini -e cyd-ray-reference`.
- Compiler inspection: both target `Ocean::project` listings are retained as
  `target-reference-project.txt` and `target-split32-project.txt`.

The application was built, not flashed. No physical FPS or LCD claim is
attached to these files. `SHA256SUMS.txt` covers every file in this folder
except the checksum list itself.
