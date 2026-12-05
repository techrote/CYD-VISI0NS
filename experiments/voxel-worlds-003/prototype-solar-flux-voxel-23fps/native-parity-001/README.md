# Solar Flux native parity evidence

This standalone native harness compares a frozen pre-optimization C++ scene with the current isolated candidate. The baseline file is the source snapshot captured before per-row active-path selection, x clipping and horizon control; its only source edit is the exported factory rename required to link both implementations in one process.

From this directory, configure and run with CMake and the Visual Studio 2022 generator:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Release
.\build\Release\solar_flux_path_clip_parity.exe
```

The checked run used Visual Studio/MSBuild 17.14.60 and C++17. `native-parity-check-001.txt` preserves the build and executable output. `xtensa-syntax-only.txt` records a separate syntax-only compile using Xtensa GCC 8.4.0; it is not a firmware build. `path-work-counts.json` records a separate integer model of path scan work; none of these host checks establishes target timing or physical FPS.

The harness checks three presets over 192 updates each with complete rows and irregular widths `{37,53,11,89,7,61,62}`. Candidate default state hashes and RGB565 pixel hashes must equal the frozen baseline. For each preset it then checks every accepted explicit horizon row (32..144) against the exact `row - 88` whole-pixel translation, exercises the immediate `setHorizonRow` hook, and verifies that `-1` restores baseline output and state without advancing animation. It separately checks `FrameContext` and `RenderContext` overrides. The candidate runs in an arena whose capacity is exactly `SceneInfo.state_bytes` (5,248 B); arena consumption is 5,232 B for the frozen baseline and 5,248 B for the candidate.
