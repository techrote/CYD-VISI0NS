# Source and dependency provenance

The foundation is a new standalone implementation. Donor repositories were read only. Mathematical models and hardware facts informed the work; there is no runtime dependency on Diviner, USBaudio, Xenovection, Xenocean, CyberSand or VIBEWARE.

## Donor evidence and adopted ideas

| Source snapshot | What was inspected and transferred |
|---|---|
| [Diviner main `7b1b37ee`](https://github.com/techrote/cyd-diviner/tree/7b1b37eec6ac126f334a0b008d91135071ea60fa) | MIT license, `src/hal_cyd.cpp`, Visions algorithms, display/touch pins, landscape mapping; new independent scene and driver-wrapper implementations |
| [Diviner PR #7 head `771064d4`](https://github.com/techrote/cyd-diviner/tree/771064d419c4391f8252a31107606f4a801e8186) | Full baseline, colour and classic/S3 comparison findings; DMA strips, polar geometry and packed-state opportunities; historical timings are comparators only |
| [USBaudio DSP snapshot `12741dfa`](https://github.com/techrote/USBaudio-ESP32S3/tree/12741dfa614b7adc75fc99dfcdf9fa002698ad8e) | DSP-03 and DSP-PHY-001 methodology, oscillator/interpolation, numerical choices and matched-workload discipline; portable algorithms independently written because no applicable root license was found |
| [CYD SYNTH VIBEWARE `bf08fb5a`](https://github.com/techrote/cyd-SYNTH-VIBEWARE/tree/bf08fb5a38a7fa692026af3bfb08943fb72506ef) | Specimen-led ownership, bounded portable cores, separate physical qualification and optional hybrid lanes; no code imported |
| [Xenovection `a2ef7781`](https://github.com/techrote/xenovection/tree/a2ef77814e857b1a9e08680e3d1ab43e1eba3de0) | Flow/field visual identity, vortex and membrane inspiration; independently implemented on bounded classic-CYD grids |
| [Xenocean `3f3f004f`](https://github.com/techrote/xenocean/tree/3f3f004fae46531e0566cec6fd6111bcaf650e57) | Emergent growth, particle/field organization and ecology as creative references; no source or assets imported |
| [CyberSand `2e8d81dd`](https://github.com/techrote/cybersand/tree/2e8d81dd9510657e537e52a6e9e493e9576bf89c) | Material-laboratory/exhibition approach, deterministic recipes, independent acceptance stages and license status; no engine, material or art code imported |

Diviner's full-screen 32.28 ms transfer, 25.00 FPS Gate, 22.33 FPS Gate+Trails and larger cellular/feedback kernel measurements belong to their named historical cohorts. They are not measurements of this repository. The S3 DSP campaign and classic Diviner kernels do not support a blanket rule that fixed point is faster: workload and numerical method matter. This mission retains direct sin, LUT, recurrence, float/fixed and layout alternatives for that reason.

No S3 SIMD instructions, PSRAM, wireless offload, auxiliary MCU or hardware overclock is required by this firmware. Glyphs and UI font patterns are generated/drawn within this project; Diviner's external font asset was not imported.

## Build inputs

| Input | Pin |
|---|---|
| PlatformIO Core | 6.1.18 |
| PlatformIO Espressif32 platform | 7.1.3 |
| Arduino ESP32 framework package | 4.20017.260907+sha.dcc1105b (Arduino 2.0.17 lineage) |
| Classic Xtensa GCC toolchain | 8.4.0+2021r2-patch5 |
| esptool package | 2.41100.260830, executable version 4.11.0 |
| SCons package | 4.40801.0 |
| LovyanGFX | 1.2.32 |
| XPT2046_Touchscreen | `d57f64c8b5f2bc5b8d10d121550806eeff7b06d9` (v1.4) |
| Native CMake / Ninja setup | 3.31.6 / 1.11.1.4 |
| Gallery Pillow | 11.1.0 in CI |
| Offline gallery browser check | [Playwright 1.62.0](https://pypi.org/project/playwright/1.62.0/) and its pinned Chromium headless shell; CI-only Apache-2.0 tooling, not a firmware/viewer dependency |
| Owner capture pyserial / esptool | 3.5 / 4.11.0 |

PlatformIO telemetry is disabled in supplied build/CI commands. The target receipt records the source commit, hardware configuration and artifact hashes. Native compiler/OS and physical board conditions remain separate evidence dimensions. A compiler change can affect floating-point frame hashes; replay assertions are within the selected build, with independent numeric tolerances for approximations.

The exact source archive, firmware ELF/bin, partition image, bootloader image, dependency pins, resource sections and SHA-256 file map are included in the firmware evaluator. The package records a dirty-source flag; final CI packages require clean committed sources. A source label or self-consistent manifest is not a claim of physical execution.
