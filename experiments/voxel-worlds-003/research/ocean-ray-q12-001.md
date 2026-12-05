# OCEAN-RAY-Q12-001: quantized ray directions

## Result

The approximate Q12 projection is retained as an opt-in experiment behind
`VISIONS_OCEAN_Q12_RAY=1`; it is disabled by default. Each screen-column ray is
rounded from Q15 to Q12 once, then Q8 distance projection uses a signed 32-bit
multiply and a power-of-two divide. The registered distance bound keeps the
maximum displacement below 8/256 world units. This is a small visual
approximation: captured 320x240 galleries changed 162, 149 and 189 pixels out
of 76,800 (0.21%, 0.19% and 0.25%) across the three presets, with a mean
absolute channel delta of about 0.01.

The host timing signal was small and inconsistent across scene presets and
execution order. It is not enough to justify making the approximation the
default, and it has not been measured on the CYD. Keep it separate from the
exact renderer unless future physical data shows a useful gain.

## Measurement

The Release native benchmark used the host memory-sink path, 120 measured
samples and 20 warmups per preset. Two cohorts were run in different order.
Simulation medians in microseconds were:

| Preset | Cohort A: Q15 → Q12 | Cohort B: Q15 → Q12 | Gallery pixels changed |
|---:|---:|---:|---:|
| 0 | 895.5 → 888.0 | 888.0 → 876.5 | 162 |
| 1 | 871.5 → 867.0 | 905.5 → 863.0 | 149 |
| 2 | 876.0 → 909.5 | 876.0 → 864.0 | 189 |

Across these runs Q12 was marginally faster in five of six median comparisons,
but the difference is small relative to observed sample spread and reverses for
preset 2 in cohort A. These are CPU-side host measurements, not LCD or ESP32
results. Every Q12 run passed the registered displacement bound tests. Frame
hashes differ by design because the approximation changes ray coordinates.

Raw CSVs, JSON summaries, exact source snapshot, tests and the image difference
sheet are retained in
[`ocean-ray-q12-campaign-001`](ocean-ray-q12-campaign-001/).

## Reproduction

On Windows with Visual Studio 2022 and CMake:

```powershell
cmake -S . -B out/ocean-q12-reference -G "Visual Studio 17 2022" -A x64 -DVISIONS_BUILD_TESTS=ON -DCMAKE_CXX_FLAGS="/DVISIONS_OCEAN_Q12_RAY=0 /DVISIONS_OCEAN_SPLIT_Q15_RAY=0"
cmake -S . -B out/ocean-q12-fast -G "Visual Studio 17 2022" -A x64 -DVISIONS_BUILD_TESTS=ON -DCMAKE_CXX_FLAGS="/DVISIONS_OCEAN_Q12_RAY=1 /DVISIONS_OCEAN_SPLIT_Q15_RAY=0"
cmake --build out/ocean-q12-reference --config Release --target display_scene_benchmark population_tests
cmake --build out/ocean-q12-fast --config Release --target display_scene_benchmark population_tests
& out/ocean-q12-reference/Release/display_scene_benchmark.exe --scene squallglass --frames 120 --warmup 20 > out/ocean-q12-reference.csv
& out/ocean-q12-fast/Release/display_scene_benchmark.exe --scene squallglass --frames 120 --warmup 20 > out/ocean-q12-fast.csv
```

`tools/compare_ocean_q12.py` compares timing summaries and deterministic
gallery output. This experiment passed target compilation previously, but it
has no physical CYD timing qualification. No firmware was flashed for this
study.
