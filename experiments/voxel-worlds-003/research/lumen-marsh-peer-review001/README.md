# Independent Lumen Marsh review 001

**PASS, no source/lifetime/bounds blocker.** This review leaves the
[126-file frozen specimen](../../prototype-lumen-marsh001/README.md) unchanged,
including its source, previews, helpers and retained objects. No ports,
PlatformIO, shared source or firmware installation were used.

[Machine receipt](evidence/results.json), [commands](evidence/commands.jsonl),
[native replay](evidence/native.log), [geometry/coverage checks](evidence/geometry.log)
and [fresh target sizes](evidence/target-size.txt) retain the proof. The frozen
tree remains `7fe08282c7f02aaf1bf376efb0d560279f5f6e0e315e60300d66856932f1bf48`.

## Replayed and additional checks

- Fresh separate MSVC build reproduces 7,862,436 arithmetic checks, 288 groups,
  1,782 state comparisons, 918 full RGB565 pairs, 720 persistent-worker and
  288 reverse-partition callbacks, arena guards, wrap and nonfinite controls.
- All 24 exact workload output records reproduce, including final state/image
  hashes and operation counters. These remain source operations, not timing.
- A separate harness compiles the actual module directly, rather than copying
  its route/projection algorithm. All 32,768 Q8 y positions for each of three
  presets retain water height 12 under the fractional camera, for 98,304 checks.
  Route x stays within 56..72 cells and repeats at the 128-cell torus period.
- Eighteen direct/fast/preset/control reprojections restore every cache byte
  after XOR255 poisoning, with exactly 76,800 counted writes. Together with
  monotonic skyline intervals, this confirms full once-per-pixel coverage.
- Eighteen concurrent pure RGB565 renders match serial output with canaries
  and unchanged scene state, after the projection workers have joined.
- Fresh real GCC8.4 O3 ET_REL scene, sine and ABI objects are **byte-identical**
  to the retained target002 objects. All virtual/callback roots remain present.
  This independent probe also records the compiler binary and **155 actual
  local/toolchain/system-header dependencies** using `-MD`.

The original standalone target script has no depfile inventory; its resource
receipt hashes the compiler and objects. This review supplies the extra
transitive header binding without changing or relabeling that earlier scope.
The result remains object/ABI evidence, not a full app link or target execution.

## Source reasoning and budgets

The route and baked water corridor use the same periodic function. Fractional
camera positions stay inside the minimum 10-cell half-width; even the minimum
eye 26 remains 14 height units above water 12, or 3.5 horizontal-cell units.
Seed-dependent noise/reeds occur outside that guaranteed corridor. Yaw is a
bounded periodic tangent approximation; horizon is a projection offset, not a
true pitched camera rotation.

Projection numerators are bounded by 255×64=16,320 in magnitude, inside the
one-correction reciprocal helper's domain. Depths 3..108 are positive multiples
of 3 and valid table indices. The visibility inequality correctly handles
C++ signed truncation, including a skyline at/above the horizon. Last-depth
termination uses the highest baked height after clamp, so it cannot discard a
potentially visible sample. Both compared paths preserve depth step, shading,
map, palette, native dimensions and final pixels.

Skyline decreases strictly for each accepted span. Terrain writes
`[top,old_ceiling)`, the next span starts below its previous top, and final sky
fills `[0,ceiling)`. Row/column and material indices therefore stay bounded;
the largest semantic output band 7 plus shade 31 is index 255. Map/noise, ray and
elevation products fit signed/unsigned32-bit domains. Negative ray positions
wrap through defined unsigned masks.

Every supplied batch context advances the route/frame in order; simulation
does not read the derived image, so only final projection may be omitted.
Sky/maps/camera/shader state are immutable while joined workers write disjoint
columns. The stack job is one pointer and cannot survive synchronous
`forRows`. Counter instances force serial projection and truthfully report
parallel unsupported; target compilation excludes those counters.

Target arena 101,376 B, object 300 B including sky 240 B, job 4 B, readonly
reciprocal 218 B and sine 512 B reproduce. Scene text-column 13,817 B includes
readonly data; it is not final linked flash use or an IRAM placement claim.
Caller palette 512 B, allocator overhead, App, DMA strips, tasks and drivers
remain additional. Static function frames are not call-chain peaks or live
stack HWM. No FPS or bus/worker-contention result follows from these numbers.

## Nonblocking documentation / adoption notes

At source line 144, horizontal rays use `(2*x-319)/256`. Thus the parameter
named horizontal focal 256 gives an **effective focal 128 pixels**. The vertical
height numerator uses 64; with quarter-cell heights that is 256 pixels in
physical horizontal-cell units. This is a wide/anamorphic projection
convention, rather than an isotropic 256-pixel lens. The accepted picture need
not change. Clarify this when documenting/reimplementing the camera so an
adopter does not halve its field width or change apparent height accidentally.

The supplied eight-band semantic palette is a required visual input; the
ordinary generic App palette is not equivalent. Build/select the intended
palette outside update/render and keep it immutable during a frame. Controls
normally take effect at the next context; immediate eye/horizon refresh uses
the real Scene setter, respecting the App unchanged-row shortcut.

Map repetition, square heightfield reed columns, discrete depth 75 haze and
water modulation are documented artistic limits. Motion/tearing/cadence,
extreme-view readability, memory admission and actual 20+ FPS require later
gated native-resolution firmware and hardware tests. No draw-distance or
quality reduction is hidden in the exact optimization comparison.

## Reproduce this review

`review.py` refuses an existing evidence/build directory. Preserve this run
and use a fresh copied review folder if repeating it. It builds the untouched
specimen and the separate geometry harness into this review's own build paths,
recompiles target objects here with no PIO, and verifies every original hash
before and after. No candidate file is edited.

The separate [next matched-control proposal](MATCHED-CONTROL-NEXT.md) concerns
the already frozen finite async actor, not this new scene. It is a design only
and should wait until the first hardware overlap gate passes.
