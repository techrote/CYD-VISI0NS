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

Develop competing rendering architectures and independent specimens before imposing a common graphics engine. Prefer compelling working visual results to infrastructure for its own sake.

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

VISIONS-FOUNDATION-001 implements a standalone graphical instrument with **18 independent specimens and 54 presets**, eight palettes, fullscreen interaction, a native Windows preview and deterministic headless rendering. The same portable C++ scene code builds for the classic CYD. The implementation remains **Draft/HOLD** pending owner physical evaluation; native execution and successful compilation do not establish physical display quality or frame rate.

## Run and evaluate

- [Windows and physical CYD evaluation](docs/PHYSICAL-EVALUATION.md): preview, controls, explicit application installation, finite capture plans and analysis.
- [Architecture and resource admission](docs/ARCHITECTURE.md): one active scene, independent representations, immutable rendering and simulation/presentation clocks.
- [Specimen catalogue](docs/SPECIMENS.md), [mathematical kernels](docs/KERNELS.md) and [competing display paths](docs/DISPLAY.md).
- [Source and dependency provenance](docs/PROVENANCE.md) and [license status](LICENSE_STATUS.md).
- [Mission findings](docs/MISSION-FINDINGS.md): implemented results, resource budgets, retained negative experiments and evidence-based follow-up work.
- [CI artifacts](https://github.com/techrote/CYD-VISI0NS/actions/workflows/qualification.yml): Windows executable, firmware images, source archive, gallery and timing receipts.

The opening collection covers PLASMA, INTERFERENCE, WARP, SPECTRAL, FRACTAL, GATE, ASHFIRE, KALEIDO, GLYPHFALL, ATTRACTOR, FLOWFIELD, MORPHOGEN, EXCITABLE, ORGANISM, FEEDBACK, VOXEL, RETICULUM and FLUID. Their state ranges from direct mathematical generation to packed cellular grids, particles, colour-preserving history and heightfield projection. These are distinct algorithms rather than palette variants.

### Native build

```sh
python -m pip install cmake==3.31.6 ninja==1.11.1.4 Pillow==11.1.0
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
build/visions list
build/visions render --scene gate --preset 0 --frames 240 --out gate.ppm
python tools/gallery.py --exe build/visions --out artifacts/gallery
```

On Windows use the packaged `Open-Visions.cmd`, or build with Visual Studio 2022 and run `build/Release/visions.exe window`. Left/right selects scenes, **P** changes preset, **C** changes palette, **Space** pauses, **R** resets, **H** toggles controls, and dragging changes the scene's two named parameters. **M** switches MORPHOGEN's Q15/FP32 or FLUID's dye models, **F11** toggles fullscreen and **S** saves an exact BMP. The console renderer works on Linux, macOS and Windows; the dependency-free interactive window currently uses Win32 GDI.

### Classic CYD build

```sh
python -m pip install platformio==6.1.18
PLATFORMIO_SETTING_ENABLE_TELEMETRY=no python -m platformio run -e cyd -j 2
```

PowerShell uses `$env:PLATFORMIO_SETTING_ENABLE_TELEMETRY = 'no'` before `python -m platformio run -e cyd -j 2`. PlatformIO, framework, toolchain and display/touch dependencies are pinned in `platformio.ini`. Building creates images; it does not flash a device.
