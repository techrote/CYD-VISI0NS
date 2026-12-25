# Lumen Marsh 001

**A standalone native 320×240 voxel-world specimen, physically unqualified.**
The marsh is a new baked landscape and material shader: broad flooded channels,
terraced mineral/moss banks, broken luminous seep veins, grouped dark reed
columns and muted distant landforms. Three presets vary channel width, terrain
and lighting. It is independent of the Amber map, palette and factory. The pack
does not change the shared scene registry, installed firmware or serial loader.

![Route, native frames](evidence/previews-002/route-contact-sheet.png)

Individual PNGs are native 320×240 without text, overlays or scaling. Contact
sheet captions occupy separate margins. Four poses per preset span most of the
periodic route; these are native software renders, not CYD LCD readbacks.

## Visual construction

The 128×128 world holds one byte of height and a packed four-bit material.
Geometry is baked once using periodic smooth coarse fields, terraced distance
from the flight channel, narrow side creeks and sparse clustered reed columns.
The lower three material bits select water, silt, mineral, moss, reed or seep;
the fourth selects a second world-locked detail phase. Material shading combines
cheap periodic bands and Boolean intersections of world x/y/elevation. It
modulates underlying colour rather than drawing symbols or screen-space masks.

Every projected native pixel is written once: visible near-to-far spans consume
the remaining skyline, then the unfilled upper interval receives sky. There is
no full-screen clear followed by another terrain fill. The native indexed image
expands directly through the caller's RGB565 palette during `renderSpan`.
Water's two broad periodic phases move in simulation time; mineral strata and
near reed silhouettes stay world aligned. Distant samples enter a reduced
contrast haze band. There are no S3 instructions, textures, per-frame allocation,
hidden lower-resolution surfaces or pixel scaling.

This is a single heightfield: reeds and terraces are vertical solid columns.
It does not supply overhangs, free-standing branches, underpasses or volumetric
vegetation. The dark columns are deliberate voxel silhouettes.

## Route, units and live controls

One horizontal map cell is one world unit; one height byte unit is one quarter
of a horizontal cell. The projection uses horizontal focal 256 and vertical
height focal 64, keeping these units consistent. Two periodic low-frequency
waves define a continuous centreline. Camera x follows it; yaw follows its
local tangent and remains bounded. Y wraps in Q8 at the 128-cell period.

The central water surface is height 12. Channel half-width is 11/13/10 cells
for presets 0/1/2; the camera remains on its centreline with positive clearance.
The route and world fields wrap together; no camera is moved into a bank to
simulate stronger perspective.

| Control | Meaning and range |
| --- | --- |
| `params.x` | Pace 30–98 Q8 units per supplied simulation context, about 0.117–0.383 cells/context. Default is 64 Q8. |
| `params.y` | Eye height 26–52; default 39, or 6.75 horizontal-cell units above the water. |
| `horizon_row` | Rows 32–144 are explicit vertical projection offsets; anything else uses 94. This is a lightweight horizon shift, not a full 3D pitch rotation. |
| `setHorizonRow(row,params)` | Rebuild the view without advancing route/frame; applies the current eye parameter. |
| Palette | Build `lumenMarshPalette(preset)` once and provide it in `RenderContext`. Eight semantic 32-shade bands are required for this intended colour design. |

Nonfinite x/y use the same safe 0.5 control default as the project helper.
Changing pace/eye normally takes effect on the next supplied context. The
standalone pack has no UI or external serial protocol; a later small adapter
can expose these existing scene inputs without changing the world.

![Native control comparisons](evidence/previews-002/controls-contact-sheet.png)

## Exact competing projection paths

`makeLumenMarsh(true)` is the direct comparison: ordinary signed `n/z`, no
visibility predicate and no tightened far-depth bound. The default factory
uses the already proven exact integer visibility inequality, one-correction
Q16 reciprocal division and the highest-map-cell conservative remaining-depth
bound. Geometry, palette, shading, sampling intervals and native pixels agree.

The shared-code comparison covers both cache state and complete RGB565 output;
it does not independently certify the artistic geometry. Route clearance,
short-arena/canary tests, control ranges and wrap tests provide separate checks.

Normal instances accept the existing synchronous `ComputeExecutor`: the caller
and one joined worker write disjoint native columns. All source state and job
data stay immutable until that call returns. `updateBatch` advances **every**
supplied context in order, while projecting only its final derived image; the
simulation never reads that image. Zero-count batches are no-ops. Rendering is
pure and does not move the camera or mutate state.

Optional host work counters force serial projection, with truthful
`supportsParallelUpdate()==false`, avoiding shared counter races. Target builds
exclude those observational counters. Production-style native tests use real
persistent worker execution plus skewed and reversed disjoint partitions.

## Native and object qualification

[CTest](evidence/ctest-001.log) and [native tests](evidence/native-tests-003.log)
pass:

- 7,862,436 reciprocal/visibility arithmetic cases.
- 288 varying batches of 1–4 contexts over three presets and three seeds;
  1,782 state-pair comparisons and 918 complete native RGB565-pair comparisons.
- 720 persistent-worker callbacks and 288 reversed partition callbacks; pure
  partial-span rendering and live horizon changes without advancing the route.
- Four short-arena failures with intact canaries, three guarded worlds,
  384 baked route-cell clearance checks, 300 grouped route-wrap checks and
  nonfinite-control fallback. Arena allocation is exactly 101,376 bytes.

[Workload evidence](evidence/workload-001.csv) adds 24 exact final-image/state
comparisons at route and control poses. Optimized sample visits range
8,471–10,123 against the direct path's 8,584–11,520. Visibility rejects avoid
45.18–63.67% of quotient calculations; conservative depth termination avoids
1.15–17.10% of sample visits. Every counter instance observes 76,800 actual
pixel writes per projection. These are **host operation counts**, not target
cycles, speedups or FPS. Branch costs, memory traffic and index expansion remain.

[Classic target object compile](evidence/target-compile-002.log) passes with
Xtensa ESP32 GCC 8.4.0, O3, no RTTI/exceptions. It retains the actual virtual
update/batch/render/init/state methods and worker callback. It is an ET_REL
compile/ABI proof, **not a firmware link, image, install or hardware test**.

| Resource | Bound / object evidence |
| --- | --- |
| Height / packed material / native index | 16,384 + 8,192 + 76,800 = **101,376 B**, one fixed arena |
| Scene object | **300 B target**, 328 B x64 host; target object includes the 240 B sky-row cache |
| Projection job | One pointer, **4 B target**, valid only until synchronous executor return |
| Reciprocal / sine constants | 218 / 512 B readonly object data; final linker placement remains unqualified |
| Palette | Caller-provided 256×RGB565 = 512 B; generated once, outside update/render |
| Sampling | 320 columns × at most 36 depths = **11,520 visits**; max forward depth 108, step 3 |
| Target `size` text column | 13,817 B scene + 512 B sine; includes readonly data, not just instructions; zero data/BSS in those two objects |
| Compiler static frames | Update 160 B, batch 144 B, worker callback 128 B, renderSpan 32 B; not whole-call-chain or live stack high-water claims |

[Resource JSON](evidence/resources-001.json) retains exact object/compiler hashes
and static stack metadata. ABI probe arrays are never linked or allocated.
Scene heap allocator overhead, App/renderer objects, DMA strips, task stacks,
touch, UART and driver budgets are outside the module's 101,376+300 B figures.

## Reproduce

Use a fresh isolated build folder; no root CMake/PlatformIO changes are required.
On this Windows host the bundled CMake is under Visual Studio BuildTools:

```powershell
$lumen = 'experiments/voxel-worlds-003/prototype-lumen-marsh001'
$lumenCmake = 'C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
& $lumenCmake -S $lumen -B "$lumen/build" -G 'Visual Studio 17 2022' -A x64
& $lumenCmake --build "$lumen/build" --config Release --parallel 2
& (Join-Path (Split-Path $lumenCmake) 'ctest.exe') --test-dir "$lumen/build" -C Release --output-on-failure -V
python "$lumen/tools/previews.py" --output "$lumen/evidence/NEW-PREVIEWS"
& "$lumen/build/Release/lumen_workload.exe"
& "$lumen/tools/compile-target.ps1" -RunId 003
python "$lumen/tools/freeze.py" --check
```

On a GCC/Clang host, configure with `-DLUMEN_SANITIZERS=ON` for address/undefined
sanitizers. That lane is provided but **not run by this Windows qualification**.
Do not flash an object, ABI probe or native executable. Root owns any future
gated firmware integration, build/package, first-frame/VALID installation and
physical testing on the identified board.

## Limits and next physical experiment

The ambition is 20+ FPS with room for detail; no target runtime rate has been
measured. A full native RGB565 frame is still 153,600 payload bytes: the ideal
40 MHz SPI payload alone is 30.72 ms. A 20 FPS deadline is 50 ms, leaving
19.28 ms for non-overlapped computation and other work in a strictly serial
schedule. Actual transfer/setup, shared memory, service and overlap need a
matched instrumented firmware run; operation-count savings cannot supply FPS.

After root's visual review, a minimal gated adapter should choose the supplied
palette, reuse the existing arena/pipeline/executor, and test fixed N1/N4 plus
ordinary playback with batching on/off. Keep native frame/state oracles for
all three presets and the lowest eye, both horizon extremes and route wrap.
Measure complete intervals/tails, heap/largest block, remaining task stacks,
dropped/clamped simulation time and input responsiveness. The current scene
uses the synchronous renderer; it does not demand a generalized async engine.

Known design tradeoffs and unresolved observations:

- A 128-cell torus repeats. At oblique rays the map can wrap within the far
  view; the shader/world remain periodic, but repeated silhouettes may be visible.
- The haze band begins at depth 75, a discrete scene-design choice that needs
  motion audition for objectionable transition lines. Native stills do not
  qualify its optical smoothness.
- Heightfield reed columns are square. Full silhouettes look intentional in
  the native stills; whether they read as vegetation in motion remains for review.
- Very low eye or high horizon emphasizes large near water cells. Those are
  real native samples, with no scaling; compare the supplied control frames.
- Water modulation is a pair of periodic world fields, not a fluid simulation.
  Animation quality and complete displayed cadence remain unmeasured.

The first target compile's misleading-indentation warning is retained in
`target-compile-001.log`; formatting is corrected in warning-free 002. Final
native work-counter changes preserve all 18 earlier state/frame/PNG hashes.
Earlier previews/logs remain evidence, while `previews-002` is the final source
checkpoint. No visual quality reduction was introduced as an optimization.

Frozen project APIs/helpers and sine data come byte-for-byte from the project's
clean 3c source; [snapshot origins](frozen/origins.json) and
[provenance](evidence/provenance-001.json) retain exact lineage. No external art
or donor implementation was imported. The repository's
[licensing status](../../../LICENSE_STATUS.md) still applies; this specimen
asserts no new blanket license.
