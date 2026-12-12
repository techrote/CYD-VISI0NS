# Paired host diagnostic, Vault #39 and #40

Exact siblings 568928220fb6e5c83f11a304de3603baded0ca57 and b5271a652c80dd8f44f04100ce1e496241a8c3b3. Diagnostic mirrors the application test's fixed seed, 90+90 steps, four render passes and interrupted-span comparisons on four retained scenes; it does not replace the complete app gate. Builds finished before timing. Same GCC 14.2.0, RelWithDebInfo core, ASan/UBSan/float-cast-overflow, no fast math. LeakSanitizer's ptrace restriction stopped the first try; repeat used ASAN_OPTIONS=detect_leaks=0, not a leak pass. No board was accessed. All endpoint hashes matched.

#40 was 7–22% faster in three tested static/expedition workloads and 29% slower in kinetic Machina. Simulation stepping dominated total time; renderSpan hashing was insignificant here. This is a narrow serial host discriminator, not physical FPS or evidence that either sibling uniquely caused the full gate failure.

To reproduce, build visions_core at each exact ref with the original qualification CMake options, then link cohort.cpp with that build's libvisions_core.a, -pthread -O2 -g -fsanitize=address,undefined,float-cast-overflow -fno-omit-frame-pointer, and include that ref's include and generated directories. Run in 39/40/40/39 order after both builds exit. Keep original unmodified 120 s app gate on hold where it fails.

```text
# 39
vault-depths select_ms=26.03 step_ms=1503.68 render_ms=17.62 total_ms=1549.12 endpoint=d6f1f8fda9b42a9d
vault-relics select_ms=28.00 step_ms=1782.97 render_ms=16.43 total_ms=1829.25 endpoint=b00127c5ce6f0695
vault-expeditions select_ms=30.42 step_ms=1983.35 render_ms=17.30 total_ms=2032.83 endpoint=c3f0ab83cff3aa3b
vault-kinetic-machina select_ms=40.39 step_ms=2112.79 render_ms=16.55 total_ms=2171.62 endpoint=42ddf9c556c33c3d
# 40
vault-depths select_ms=33.92 step_ms=1331.43 render_ms=16.59 total_ms=1383.70 endpoint=d6f1f8fda9b42a9d
vault-relics select_ms=23.10 step_ms=1426.84 render_ms=15.74 total_ms=1467.06 endpoint=b00127c5ce6f0695
vault-expeditions select_ms=36.43 step_ms=1501.51 render_ms=18.98 total_ms=1558.45 endpoint=c3f0ab83cff3aa3b
vault-kinetic-machina select_ms=39.92 step_ms=2754.00 render_ms=16.33 total_ms=2811.77 endpoint=42ddf9c556c33c3d
# 40
vault-depths select_ms=42.33 step_ms=1287.94 render_ms=16.31 total_ms=1348.34 endpoint=d6f1f8fda9b42a9d
vault-relics select_ms=28.80 step_ms=1441.42 render_ms=16.04 total_ms=1487.96 endpoint=b00127c5ce6f0695
vault-expeditions select_ms=34.56 step_ms=1535.72 render_ms=16.58 total_ms=1588.63 endpoint=c3f0ab83cff3aa3b
vault-kinetic-machina select_ms=43.92 step_ms=2657.87 render_ms=17.80 total_ms=2721.16 endpoint=42ddf9c556c33c3d
# 39
vault-depths select_ms=26.00 step_ms=1443.71 render_ms=16.04 total_ms=1487.20 endpoint=d6f1f8fda9b42a9d
vault-relics select_ms=26.18 step_ms=1764.29 render_ms=16.00 total_ms=1807.98 endpoint=b00127c5ce6f0695
vault-expeditions select_ms=28.91 step_ms=1934.06 render_ms=16.88 total_ms=1981.21 endpoint=c3f0ab83cff3aa3b
vault-kinetic-machina select_ms=37.76 step_ms=2066.73 render_ms=17.76 total_ms=2123.90 endpoint=42ddf9c556c33c3d
```
