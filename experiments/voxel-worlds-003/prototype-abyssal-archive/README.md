# Abyssal Archive — target-oriented voxel interior

![Three native-resolution palette auditions](evidence-native-001/contact.png)

A low forward camera glides down a flooded archive nave. A dark central water
channel, stepped blue tile shoulders, receding voxel piers, broken vault ribs,
and a warm transverse gate make the scene read as an interior rather than an
open canyon. The world advances in world coordinates; the gate, supports, and
floor relief stay fixed as the camera moves.

The three palettes are **Blue Archive**, **Silted Gallery**, and **Coral
Reliquary**. The images are direct 320×240 host renders from the C++ scene; no
image scaling or HUD is applied.

## Current status

The self-contained C++ prototype and host harness are under `target-prototype/`.
They intentionally live outside `include/` and `src/` while the current
firmware candidate is being prepared. The scene is not registered in the
application, not packaged into firmware, and has not been run on the CYD.
**More than 28 FPS is the owner's current target, not a measured result.**

## Native checks and reproduction

The Windows Release harness creates a 101,376-byte arena, initializes all
three palettes, advances each scene through 128 updates (two camera wraps),
captures a 48-update audition frame, and checks the paused horizon callback:
row 32 changes the projected image, and returning to `auto` restores the
exact pre-callback scene hash and pixels.

```powershell
cmake -S experiments/voxel-worlds-003/prototype-abyssal-archive/target-prototype `
  -B experiments/voxel-worlds-003/prototype-abyssal-archive/target-prototype/build `
  -G "Visual Studio 17 2022" -A x64
cmake --build experiments/voxel-worlds-003/prototype-abyssal-archive/target-prototype/build --config Release
experiments/voxel-worlds-003/prototype-abyssal-archive/target-prototype/build/Release/abyssal_archive_capture.exe `
  experiments/voxel-worlds-003/prototype-abyssal-archive/evidence-native-001/preview
```

The last command writes `preview-preset0.ppm` through `preview-preset2.ppm`.
`native-capture.txt` records the run that produced the included contact sheet.
Run `python experiments/voxel-worlds-003/prototype-abyssal-archive/make_contact.py`
to regenerate the PNG captures and contact sheet from those PPM files.
The separate `CMakeLists.txt` builds only this prototype and does not change
the repository's main build.

## Projection and work bounds

- Fixed 128×128 world map: 16,384 height bytes and 8,192 packed-material
  bytes.
- Native indexed frame: 76,800 bytes. Total arena use is exactly 101,376
  bytes, equal to the existing voxel-world arena allowance. The scene object
  adds about 1.3 KiB of small cached projection and sky tables; no frame-time
  allocation occurs.
- A column ray visits depths 2–88 and exits at the first blocking side wall.
  The 128-update, three-preset native sample averaged 14,944 depth samples per
  projection and peaked at 15,764. The corresponding average writes were
  76,800 frame clears, 30,369 floor-span pixels, 35,975 wall/post pixels, and
  9,019 roof/rib pixels. These are deterministic host work counters, not CPU
  cycles.
- Q16 depth reciprocals, camera ray slopes, and horizon reciprocals avoid
  division in steady projection and live view updates. A bounded one-step
  correction makes each Q16 result equal to the corresponding integer
  quotient; compile-time bounds keep the product error below one. Target
  Xtensa GCC 8.4.0 `-Os`, `-O2`, and `-O3` object checks all passed with
  `-Wconversion -Werror=conversion`. `objdump` found zero `quos`/`quou`
  instructions in each object file. The relocatable object files were 13,796
  bytes at `-Os`, 21,992 at `-O2`, and 23,132 at `-O3`; these are not linked
  firmware flash-size measurements.
- Host update timing in `native-capture.txt` is desktop-only and excludes RGB
expansion and LCD transfer. It cannot substantiate the 28 FPS target.

At a 40 MHz serial LCD, a raw 320×240 RGB565 transfer is 30.72 ms before
software overhead. A 28 FPS complete-frame target allows 35.71 ms, leaving
about 4.99 ms if render and transfer are fully serial. Therefore the target
must be measured with the actual strip/DMA pipeline; the current work counts
only make the candidate worth testing.

## Target compile check

With the PlatformIO Xtensa compiler on PATH, compile the standalone scene
source like this:

```powershell
xtensa-esp32-elf-g++ -std=gnu++17 -O2 -fno-exceptions -fno-rtti `
  -Wall -Wextra -Wconversion -Werror=conversion `
  -Iinclude -Iexperiments/voxel-worlds-003/prototype-abyssal-archive/target-prototype `
  -c experiments/voxel-worlds-003/prototype-abyssal-archive/target-prototype/abyssal_archive_voxel.cpp `
  -o experiments/voxel-worlds-003/prototype-abyssal-archive/target-prototype/build/abyssal_archive_voxel_O2.o
```

Repeat at `-O3` or `-Os` for the compiler comparison. The scene itself is a
normal `visions::Scene` implementation and includes the same lightweight
`setHorizonRow` callback as the current branch work.

## Minimal integration patch

When the horizon firmware candidate is stable and the owner is ready to qualify
another image:

1. Copy `target-prototype/abyssal_archive_voxel.h/.cpp` into
   `src/population/`.
2. Append a scene index and factory declaration in
   `include/visions/population/common.h`.
3. Include the new header, append its matching `SceneInfo` row, and append the
   factory case in `src/population/population.cpp`.
4. Add exact arena/state tests and a timed physical audition. Run preset 0
   first, with HUD off, and record per-frame `update`, `renderSpan`, and LCD
   present timing. Only claim the target if the full displayed-frame maximum
   stays below 34.48 ms across a complete route loop and repeated runs.

No registry, production headers, firmware, or hardware were changed during
this prototype task.
