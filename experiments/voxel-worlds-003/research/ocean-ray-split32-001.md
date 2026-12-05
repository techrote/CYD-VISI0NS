# OCEAN-RAY-SPLIT32-001: exact split-multiply projection

## Result

Squallglass now has an exact signed Q15-to-Q8 projection helper in
[`ocean_ray.h`](../../../include/visions/population/ocean_ray.h). It splits
the absolute Q15 ray into `128*high + low`, forms bounded 32-bit products,
then reconstructs the same truncated quotient as the previous 64-bit
multiply/divide. The change is byte-identical in native output and compiles
for the classic ESP32 LX6. It does not depend on S3 SIMD instructions.

The exact helper is selected by default when
`VISIONS_OCEAN_Q12_RAY=0`; `VISIONS_OCEAN_SPLIT_Q15_RAY=0` selects the old
64-bit reference, and `VISIONS_OCEAN_Q12_RAY=1` selects the separate
approximate experiment documented in
[`OCEAN-RAY-Q12-001`](ocean-ray-q12-001.md). All intermediate product and
distance bounds are asserted in the implementation.

## Correctness and performance

The native projection check covered 1,877,182 split-exact / Q12-bound input
cases. Full population qualification passed for both exact-reference and
split builds. The three Squallglass presets each retained identical hashes
for all 120 measured frames in each cohort; the generated reference and
split gallery images are pixel-identical (0 of 76,800 pixels changed).

Host simulation timing was unstable across the two ordered cohorts. Medians
are microseconds; these measurements use a host memory sink and must not be
read as CYD timings:

| Preset | Cohort A: reference → split32 | Cohort B: reference → split32 | Output |
|---:|---:|---:|---|
| 0 | 1266.0 → 905.5 | 879.0 → 903.0 | exact |
| 1 | 1264.5 → 910.5 | 871.5 → 1047.0 | exact |
| 2 | 1241.5 → 898.0 | 869.0 → 975.0 | exact |

The baseline itself moved by roughly 30% between cohorts, and the candidate
changes direction with it. Host timing therefore provides no reliable speed
claim. The candidate is a viable exact kernel, but its ESP32 performance still
needs a matched physical A/B at the same clock, scene state and display path.

## ESP32 build evidence

`pio run -e cyd` succeeded with the repository CYD configuration: classic
ESP32, 240 MHz CPU, 40 MHz LCD SPI, GNU C++17 and `-O2`. The build reports
40,732 bytes static RAM and 554,845 bytes flash usage; the generated app
binary is 555,216 bytes. The exact split firmware SHA-256 is
`1DB19D415BE2C6FA5E2A77ADE12EE757010329BFBA3B42DE081398B0DE4B5F8E` and the
ELF SHA-256 is
`7E747170146B8781F4763AD8A52D6CDC9D868ED01F0B7857419B696EC0FDDEB7`.
The exact-reference target build also succeeded at 40,732 bytes RAM and
554,801 bytes flash usage. This is build evidence only; neither image was
flashed during this experiment.

Xtensa GCC 8.4 disassembly of `Ocean::project` also tempers expectations: the
reference routine is 0x692 bytes and the split32 routine is 0x69e bytes, with
622 decoded instructions in each. The split version emits 9 `muluh` versus 11
in the reference, while both emit 25 `mull` and 5 `mulsh`. This is a small
instruction-mix change, not a smaller routine or proof of lower cycle cost.
The demangled function listings are retained beside the raw cohort evidence.

The exact-reference target build can be reproduced from the repository root
with `pio run -c platformio-ray-reference.ini -e cyd-ray-reference`; the
default candidate is built with `pio run -e cyd`. The reference configuration
changes only the projection macros and retains the same CYD clock, LCD rate,
framework and optimization level.

## Reproduction

From the repository root on Windows with Visual Studio 2022 and CMake:

```powershell
cmake -S . -B out/ocean-split-reference -G "Visual Studio 17 2022" -A x64 -DVISIONS_BUILD_TESTS=ON -DCMAKE_CXX_FLAGS="/DVISIONS_OCEAN_Q12_RAY=0 /DVISIONS_OCEAN_SPLIT_Q15_RAY=0"
cmake -S . -B out/ocean-split-fast -G "Visual Studio 17 2022" -A x64 -DVISIONS_BUILD_TESTS=ON -DCMAKE_CXX_FLAGS="/DVISIONS_OCEAN_Q12_RAY=0 /DVISIONS_OCEAN_SPLIT_Q15_RAY=1"
cmake --build out/ocean-split-reference --config Release --target display_scene_benchmark population_tests
cmake --build out/ocean-split-fast --config Release --target display_scene_benchmark population_tests
& out/ocean-split-reference/Release/display_scene_benchmark.exe --scene squallglass --frames 120 --warmup 20 > out/ocean-split-reference.csv
& out/ocean-split-fast/Release/display_scene_benchmark.exe --scene squallglass --frames 120 --warmup 20 > out/ocean-split-fast.csv
```

To repeat the cohort with order variation, run the pair again after the same
warmup interval and preserve both raw CSVs. The measurements summarized here
were acquired as two separately ordered cohorts from the same Release
executables. Use `population_tests.exe --gallery <existing-directory>` to run
qualification and emit the deterministic image gallery. The comparison tool
is `research/compare_ocean_q12.py` (its input accepts any two Squallglass CSV
variants).

The preserved raw CSVs, result JSON, native test output, galleries, source
snapshots and target binary are in
[`ocean-ray-split32-campaign-001`](ocean-ray-split32-campaign-001/). Source
hashes: `ocean.cpp` `668DAE74F61E3289FE7E03E80D1B6D1F88EF196418603AD7D35609C4E3BC84C3`,
`ocean_ray.h` `9218B2810B66F94236A4ADD251EC4A2C0DF4F49D223ECE818CEC15FB34CEC418`,
and `test_population.cpp`
`E7BDAF096AAF19432C465D2C43ABFED29B48FDB5739DBDE4E9AD3ED320396A8A`.
