# Build and reference check

## Target compilation

Compiler: `xtensa-esp32-elf-g++ (crosstool-NG esp-2021r2-patch5) 8.4.0`.

```powershell
xtensa-esp32-elf-g++ -std=gnu++11 -Wall -Wextra -Werror -O2 -c shader_flow.cpp -o shader_flow_o2.o
xtensa-esp32-elf-g++ -std=gnu++11 -Wall -Wextra -Werror -O3 -c shader_flow.cpp -o shader_flow_o3.o
```

Both compile cleanly with warnings treated as errors. Relocatable object sizes:

| Profile | Object bytes |
|---|---:|
| O2 | 7,712 |
| O3 | 12,796 |

Object size includes code and read-only tables. It is not a linked firmware
flash-size or runtime-memory measurement.

## Independent output checks

`python -S host_oracle.py --check` passes: both effects are deterministic,
wrap frame 0 and 256 exactly, change with frame and hue, go black at zero
strength, clamp speed to 8, match full-frame output when tiled, and produce
more than 200 distinct RGB565 colors. At frame 37 / strength 220 / hue 7 /
speed 1, the little-endian full-frame SHA-256 values are:

| Effect | Unique RGB565 colors | Changed pixels at next frame | SHA-256 |
|---|---:|---:|---|
| Silk Flow | 366 | 55,583 / 76,800 | `8ac331ec12f2600fdf57221fefdc1d42fca35ff951fbd23edd84ff863adeeae6` |
| Braided Currents | 1,230 | 48,985 / 76,800 | `7ccda41c9ad1ff27df4a4b77a54726325f267627d7350d92e13de89fd4002407` |

`python host_cpp_check.py --compiler 'C:\Program Files\LLVM\bin\clang++.exe'`
passes eight complete native-resolution frames (614,400 pixels total) against
the Python oracle, with byte-identical RGB565 output. Cases cover phase wrap,
multiple frames, hue changes, strength changes, and maximum speed. Native
compiler: Clang from `C:\Program Files\LLVM\bin\clang++.exe`, `-std=c++11
-O3 -Wall -Wextra -Werror`.

## Source provenance

| File | SHA-256 |
|---|---|
| `shader_flow.cpp` | `bcb4f0acd77c5ccbe2fafef370e692b04a701060a760ede5e71ef4062b51fe74` |
| `shader_flow.h` | `e75db3e0aad6310afb45540013f20a9083a48062d57869da109414e7dac0b8e5` |
| `host_oracle.py` | `63e27c6bc30b7165fa06c6db6ee5789fa19f5ace63a4c929840e2e4fca208c2a` |
| `host_cpp_compare.cpp` | `ba7c11c1149f5df2076eb4c384b0760f55141e9838c5395a5786543360ab7ade` |
| `host_cpp_check.py` | `5b8ba3343604eae3b602d47839334456c9c265ec458cc6db21c33e0d52d35d07` |

Implementation source bundle digest over the five listed C++/Python source
files (ordered paths with NUL separators):
`8515139c5a6f8918e2de1c38c571eae23eca5346310c12dca2166ef80a9606c8`.

Previews are individually hashed in `previews/previews.json`. Their pixel
dimensions are 320×240; they are Python-oracle renders, not LCD captures.
