# Exact Radiance hot-path experiment

This experiment compares exact integer-preserving optimizations for the three
Radiance voxel families. It is opt-in; normal builds keep the frozen code path.
The workspace is isolated on `lab/radiance-exact-hotpath-20261208-001`, based on
firmware input source commit `244194ff`.

## Candidate switches

- `VISIONS_RADIANCE_EXACT_HOTPATH=1` caches the per-column prepare ray and
  stores `prefixCount(z)` when a visible surface is written. Each visible depth
  is classified once; untouched sky pixels store four, exactly equal to
  `prefixCount(255)`. The two ray arrays cost 256 arena bytes (99,584 total,
  still below the 101,376-byte scene arena).
- `VISIONS_RADIANCE_EXACT_RECONSTRUCT_MAP=1` hoists x mapping per column and
  uses an exact 240-entry packed y-coordinate table. The low three bits hold
  `fy` (0..5); the row base is aligned to 64. This is 480 bytes of target
  read-only data and uses no additional scene arena.
- The combined flag has both exact changes. Neither switch changes camera,
  field generation, palettes, depth rules, or native output format.

The reconstruction-map proof compares all 320 x 240 positions over three
nonconstant cache fields plus the existing constant-value oracle. Full scene
comparisons compile the frozen source from `reference/radiance_voxel_244194ff.cpp`
and compare every RGB565 pixel, state hash, audit fields, and arena guards.

## Exactness evidence

`compare.cpp` covers 9 family/preset combinations, 2 seeds, serial and parallel
execution, 48 varied update contexts, batch counts 1 through 4, and horizons
32, 144, and default. The final combined candidate passed 2,016 full
RGB565/state/audit comparisons. Hot-path-only and reconstruction-map-only
variants also passed all 2,016 comparisons. The native CMake targets are
opt-in through `VISIONS_RADIANCE_HOTPATH_COMPARE=ON`.

## Native timing evidence

`benchmark_native.ps1` uses the frozen native baseline executable and candidate
executable for all 9 family/preset combinations, compute 0 and 1, three varied
parameter pairs, and the corresponding cycling palette. It takes 12 warmups
and 60 timed samples per executable/case. Raw CSVs and the summary are kept in
the ignored `out/radiance-exact-hotpath-001` evidence directory. These are
native host measurements and do not predict target frame rate.

An initial host comparison found the reconstruction map consistently faster
in all 18 compute/family/preset cells; the hot-path-only variant had small gains
with one small regression. Their separate measurements are retained to show
that the combined candidate is not justified by a source-level operation
count. A fresh combined comparison is captured with the fingerprinted native
executable after the final source commit.

## Target compiler evidence

`target_object_probe.py` compiles the frozen and exact sources with the classic
ESP32 Xtensa GCC 8.4 toolchain at O2 and O3, then records object hashes, method
sizes, text/rodata totals, disassembly, and stack-usage files. Results are
translation-unit object evidence only; the linked PlatformIO application and
map provide the actual image/IRAM budget check. O3 method sizes (baseline to
combined) are prepare 1,958 to 1,987 bytes and columns 1,542 to 1,506 bytes;
the combined object adds 480 bytes of read-only lookup data. Stack use is
prepare 112 to 96 bytes and columns remains 352 bytes.

## Build and package commands

Run from the isolated worktree. These commands build only and do not open a
serial port:

```powershell
cmake -S . -B out/radiance-exact-hotpath-001/native-final-fingerprint -A x64 `
  -DCMAKE_BUILD_TYPE=Release `
  -DVISIONS_PR_SCENES_028_036=ON `
  -DVISIONS_NATIVE_SOURCE_FINGERPRINT=ON `
  -DVISIONS_RADIANCE_EXACT_HOTPATH=ON `
  -DVISIONS_RADIANCE_EXACT_RECONSTRUCT_MAP=ON
cmake --build out/radiance-exact-hotpath-001/native-final-fingerprint --config Release --target visions

platformio run -e cyd-serial-ota-pr-scenes-028-036
platformio run -e cyd-serial-ota-pr-scenes-radexact-combined
python experiments/voxel-worlds-003/research/radiance-exact-hotpath-001/package_app_only.py `
  --environment cyd-serial-ota-pr-scenes-028-036 `
  --target-mac b4:a6:4a:7a:fd:a8 `
  --output out/radiance-exact-hotpath-001/package-baseline
python experiments/voxel-worlds-003/research/radiance-exact-hotpath-001/package_app_only.py `
  --environment cyd-serial-ota-pr-scenes-radexact-combined `
  --target-mac b4:a6:4a:7a:fd:a8 `
  --output out/radiance-exact-hotpath-001/package-combined
```

The app-only packages are held for a later physical A/B. The packaging script
checks the source/tree marker and uploader manifest contract without opening a
serial port. It does not grant physical qualification.
