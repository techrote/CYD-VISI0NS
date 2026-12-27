> Historical supporting note restored for context. Workstation and board identifiers are omitted. This is not a new hardware run.

# Worlds river and sand phase-table cross-review

This review predates the physical run. Its “not measured” statements describe
the state at review time; the compact/phase candidate has since completed the
[guarded B/C/C/B CYD comparison](../../evidence/worlds-compact-phase-target-physical-001/README.md).

**The arithmetic and patch pass independent review. A focused physical comparison on Spectral Dunes is justified after the projection-batching campaign.** Crystal Floodlands is the second test and Lumenopolis is an unchanged control. No phase-table candidate was installed or timed on the CYD in this review. [Reviewed implementation](../worlds-route-depth-review-001/README.md) · Review receipt (original evidence not included in this branch)

## Arithmetic

The frozen native sine uses 256 signed Q15 knots and integer interpolation that divides the signed increment toward zero. We reconstructed every one of its 65,536 outputs directly from the frozen source. For all 32,768 half-turn pairs the second sample is exactly the negative of the first, including descending slopes. Quantizing by positive 2,048 or 5,000 with C++ truncation therefore preserves odd symmetry. Either sign of an input near zero returns zero.

The positive-half sand bins contain 512 phases each, with 34 flat, 15 rising and 15 falling bins. The river bins contain 1,024 phases, with 20 flat, six rising and six falling bins. Each nonflat bin contains two adjacent integer levels and a single threshold. Independently counting the upper-valued samples and checking the orientation regenerated all 96 sixteen-bit descriptor words. Both decoded maps matched the scalar expressions across all phases. An additional compiled C++ check compared the actual archived header with the original interpolator over five 32-bit high-word patterns, including `0xffff0000`, totaling 655,360 divisor calls. The sand outputs span −15…15 and the river outputs −6…6. Independent arithmetic (original evidence not included in this branch) · Compiled check (original evidence not included in this branch) · C++ verifier (original evidence not included in this branch)

## Scope and route coverage

The target patch applies to the compact final-projection source after the original two-arm material-LUT study. The sand substitution is confined to material Sand in internal preset 8, Spectral Dunes. The river substitution is confined to the enhanced focal-64 specialization. Crystal Floodlands is the only current preset in that specialization that generates River. Cloudfall Gorge uses focal 100, and Amber Rift uses focal 40. The sand and river phase accumulators, signed output, palettes, camera steps, raster and worker boundaries remain identical. An integrator needs both the source patch and its sidecar header in `src/population/`. Reviewed patch (original evidence not included in this branch) · Required header (original evidence not included in this branch)

With final-only projection enabled and the material-base LUT disabled, the archived scalar module and the phase candidate matched all arena bytes, state hashes and full 320×240 RGB565 output at 5,436 native checkpoints. This covered all nine presets, two seeds, both serial and two-worker projection, abrupt horizon changes and scene reinitialization. The candidate matched the 19 unique hardware frame/state endpoints retained from 72 earlier cohorts through the normal batched App entry point. These hash comparisons exercise a new native binary against existing device captures. Native checks (original evidence not included in this branch) · Historical endpoints (original evidence not included in this branch)

## Xtensa resources

The original object study used the material-base LUT with eager projection. The compact batching image used in the current physical campaign disables that LUT. We verified that the historical object baseline reproduces all 48 allocated sections and 2,683 relocation records from the archived physical firmware build. We then applied both patches to the pinned source, kept scalar materials in both arms, and recompiled the Worlds translation units with the original Xtensa GCC 8.4.0 O3 options. The compact baseline reproduces all 44 allocated sections and 1,956 relocation records from the campaign build, including their contents, alignments, flags, normalized relocation symbols and addends.

| Allocated Worlds object bytes | Original material LUT, eager projection | Compact final projection, scalar material |
| --- | ---: | ---: |
| Baseline → phase candidate | 46,982 → 47,247 | 32,507 → 32,674 |
| Executable text change | +37 | −41 |
| Literal change | +36 | +16 |
| Read-only table change | +192 | +192 |
| Writable data / BSS change | 0 / 0 | 0 / 0 |
| Total change | **+265** | **+167** |

On the compact pair the only changed compiler-listed stack size is `riftTangent`, which rises from 64 to 80 bytes. Linker relaxation and section placement can change final flash use. Neither object measurement establishes a linked image size, physical stack high-water mark, cache cost or frame time. Object and relocation audit (original evidence not included in this branch) · Recompiled compact objects and stack reports (original evidence not included in this branch)

## Physical comparison

The strongest workload is **Spectral Dunes**, `expedition` preset 2, seed `0x45585045`, palette 5. Its original host two-worker median update improved 4.72% across six repeats, with six update wins. Full CPU update and raster improved 1.50% with five wins. Crystal Floodlands showed a 2.84% update and 0.82% full-step improvement. Unmodified Lumenopolis still moved by −3.05% for update and −1.27% for the full step, and Basalt Cathedral regressed. Host timing alone cannot establish a display-speed gain of this size. Independent timing aggregation (original evidence not included in this branch) · Recorded host timing pairs (original evidence not included in this branch)

1. Freeze the selected batching, material, clock and strip settings in both arms. Carry the compact source and sidecar into a fresh matched build, with the phase table as the only treatment.
2. Start with the fixed four-step workload, 30 warmup presents and 96 timed presents at native resolution, dual compute, 16-row strips, centered controls, AUTO horizon and HUD off. Under compact batching, the scene advances four logical steps and projects once per present. Both arms arrive at step 504. This gives directly paired camera positions and phase samples. On the current eager A1 fixture, Dunes missed the hard floor in 96/96 fixed-four samples and Crystal in 63/96. Those observations establish the stress fixture's repeatable workload. A1 fixed-four capture (original evidence not included in this branch)
3. Run Dunes, Crystal and Lumenopolis across A/B/B/A install order. Include Basalt if time permits. Compare matched simulation times first, then raster, software-present distributions and task high-water. Follow with ordinary catch-up playback, validating each arm at its own final logical step. This separates a kernel win from display effects or image-layout drift. Preserve negative outcomes if the controls move comparably.
4. Report the count over **100,000 µs per present** as the 10 FPS hard-floor test, and separately whether each cohort median is **at most 83,333 µs** for the 12 FPS aim. Neither criterion has been measured for phase-table firmware.

## Reproduce

Run in this folder. The first script checks the frozen donor, applies the compact and phase diffs in a private scratch worktree, tests the signed domain and independently compares Xtensa objects and relocations. It can additionally verify the compact baseline against the original private build object when that checkout is present. The CMake step builds the portable checks against the exact combined source.

```powershell
python -B check.py
cmake -S . -B .work/native -G "Visual Studio 17 2022" -A x64
cmake --build .work/native --config Release --parallel 3
./.work/native/Release/phase_check.exe > compiled-phase.json
./.work/native/Release/route_check.exe parity native-parity.csv
./.work/native/Release/route_check.exe endpoint ../../evidence/worlds-skyline-clear-001/recorded-endpoints.txt native-endpoints.csv
python -B verify.py
```

Reviewed file hashes (original evidence not included in this branch)
