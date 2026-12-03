# CYD-VISI0NS

**An embedded demoscene, generative graphics laboratory and visual instrument for the classic ESP32 CYD.**

The sole primary objective is to push graphical generation on the inexpensive ESP32-2432S028R as far as practical: more visual complexity, richer simulation, better temporal coherence, better image quality and more efficient use of computation and memory. The constraints of the original board are part of the creative medium.

## Primary platform

- Original dual-core ESP32, configured at 240 MHz in the reference measurements; 320×240 ILI9341 RGB565 LCD and resistive touchscreen.
- Standalone operation on an ordinary CYD, with no additional processor, PSRAM or network required.
- Minimal interaction shell: scene selection, fullscreen presentation, parameter adjustment and benchmarking.
- Native desktop simulation and repeatable physical evaluation are complementary targets, not substitutes for the board.

## Programme

See [roadmap](docs/ROADMAP.md), [evidence and qualification contract](docs/QUALIFICATION.md), [contributor instructions](AGENTS.md) and [mission issues](https://github.com/techrote/CYD-VISI0NS/issues).

For independent shader ports, start with the compact
[shader reference cards](experiments/physical-envelope-001/research/shader-reference/INDEX.md).
They retain the CyberSand oil equations, coordinate/time units, fixed-point
implementation, source identifiers, and the separately preserved original
iridescent-band specimen. Target results are in
[oil flow qualification](experiments/physical-envelope-001/OIL-FLOW-QUALIFICATION.md).
The current continuation adds the independent [CyberSand inspired material
gallery](experiments/physical-envelope-001/MATERIALS-001.md), a 24-scene suite
covering liquids, fire and vapour, electrical/industrial finishes, and organic
surfaces while retaining the finished oil specimens.

Develop competing rendering architectures and independent specimens before imposing a common graphics engine. Prefer compelling working visual results to infrastructure for its own sake.

The independent [richer-effects comparison laboratory](experiments/physical-envelope-001/RICHER-EFFECTS-001.md)
adds 36 native demonstrations alongside 72 preserved Claude HQ scenes, runtime
PFX kernel comparisons, exact FLASH/SRAM polar lookup alternatives and raw
frame-service smoothness captures. Its evidence distinguishes design targets,
host references and physically measured results.

Research directions include plasma and interference, tunnel and polar mappings, cellular fields, reaction-diffusion, particles and attractors, temporal feedback, fluid-like advection, voxel landscapes, software 3D, spectral synthesis and layered visual instruments.

## Empirical starting point

The [Diviner physical campaign](https://github.com/techrote/cyd-diviner/pull/7) measured a classic CYD at 240 MHz, 40 MHz LCD SPI and no initialized PSRAM. Full 320×240 RGB565 transfer took about 32.28 ms; native Gate and Gate+Trails ran at 25.00 and 22.33 FPS in the separate colour campaign. Generic packed intermediates were substantially slower and did not reduce wire bytes or backing reservation. These are historical measurements of donor firmware, not VISI0NS performance claims.

- [Pinned baseline findings](https://github.com/techrote/cyd-diviner/blob/771064d419c4391f8252a31107606f4a801e8186/evidence/BASELINE-FINDINGS.md)
- [Pinned colour experiments](https://github.com/techrote/cyd-diviner/blob/771064d419c4391f8252a31107606f4a801e8186/evidence/COLOR-FINDINGS.md)
- [Pinned CYD/S3 kernel comparison](https://github.com/techrote/cyd-diviner/blob/771064d419c4391f8252a31107606f4a801e8186/evidence/S3-COMPARISON.md)
- [USBaudio S3 DSP benchmark](https://github.com/techrote/USBaudio-ESP32S3/blob/12741dfa614b7adc75fc99dfcdf9fa002698ad8e/specimens/dsp/DSP-PHY-001/README.md)

## Related projects

- [cyd-diviner](https://github.com/techrote/cyd-diviner): graphical heritage, display HAL, touchscreen, physical research.
- [USBaudio-ESP32S3](https://github.com/techrote/USBaudio-ESP32S3): numerical kernels, optimisation, memory and measurement methodology.
- [cyd-SYNTH-VIBEWARE](https://github.com/techrote/cyd-SYNTH-VIBEWARE): specimen-led development and optional auxiliary compute research.

No mandatory dependency on these repositories is intended. Inspect licensing and retain exact source provenance before importing any code or assets.

## Status

Independent graphics laboratory specimens now include pinned firmware,
physical measurements, preserved visual checkpoints and owner-reviewed oil
auditions. Follow each specimen's source/image receipts and qualification
limits. Integration candidates remain Draft/HOLD; no mainline merge is implied.
