# Geometric kernel compile receipt

## LX6 syntax/optimization check

`compile_check.cpp` instantiates all four public row renderers and both motion
modes through `renderRows()`. It compiled with the workstation's installed
classic ESP32 Xtensa compiler, without touching a serial port or the board:

- Compiler: `xtensa-esp32-elf-g++ (crosstool-NG esp-2021r2-patch5) 8.4.0`
- Language: GNU C++17
- Diagnostics: `-Wall -Wextra -Werror`
- O2 object: 4,124 bytes, SHA-256 `89ed4f71e4d20da48137f4f19aba32bed5c57b7694338fc3bca606ae6a0b1852`
- O3 object: 4,432 bytes, SHA-256 `d49e30a5d3d9914cd8d43936d5a756a66550664aca0f72dce8b4262efbad40ca`

Recreate from the repository root, adjusting the PlatformIO package path for
the local Windows account:

```powershell
$xtensaCompiler = 'C:\Users\_\.platformio\packages\toolchain-xtensa-esp32\bin\xtensa-esp32-elf-g++.exe'
& $xtensaCompiler -std=gnu++17 -O2 -Wall -Wextra -Werror -c experiments/physical-envelope-001/optical-illusion-lab/geometric/compile_check.cpp -o experiments/physical-envelope-001/optical-illusion-lab/geometric/build/illusion_geometry-o2.o
& $xtensaCompiler -std=gnu++17 -O3 -Wall -Wextra -Werror -c experiments/physical-envelope-001/optical-illusion-lab/geometric/compile_check.cpp -o experiments/physical-envelope-001/optical-illusion-lab/geometric/build/illusion_geometry-o3.o
```

This is an object compile, not a linked firmware build and not a performance
result. No CYD execution or LCD readback has occurred. O2/O3 code size in this
receipt is for this standalone compile-check translation unit only, not the
final integrated effect pack.

## Host oracle

`python host_preview.py` passes deterministic output, row-strip assembly,
RGB565 range, phase independence, monotonic slow augment/cancel envelopes,
exact cancel/augment endpoints, Moiré rendered-frame equality at phase 0/255 in
both motion modes, and native PNG dimension checks. It creates a separate 1:1
contact sheet and individual 320×240 host previews. All image outputs are marked
as host renders, not LCD readbacks. The raw RGB565 reference hashes and rendered
preview hashes are recorded in `previews/manifest.json`.
