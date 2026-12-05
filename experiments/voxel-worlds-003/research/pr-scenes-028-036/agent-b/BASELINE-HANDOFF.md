# PR32/33/34 baseline import handoff

**No required scene correctness fix found.** Exact-head native builds and27/27
dedicated CTests pass; all six reviewed scene source/header files are byte
identical in cumulative tip36 `594f8a2c6170f828c1e77f1887ea476d6157981c`.
Root can import these original scenes while previews and optional performance
adaptations proceed separately. No donor branch or shared firmware was edited.

| PR / reviewed head | Import source and header stem | Adjacent family indices / factory suffixes | IDs | Arena B / target object B |
| --- | --- | --- | --- | --- |
|32 `60cf14aea9d004315f367162cea8a3aaa0145b9f`|`kinetic_voxel`|KineticCosmos, KineticLife, KineticMachina|kinetic-cosmos, kinetic-life, kinetic-machina|101376 /1048|
|33 `da539f625b7120abe6fd1323ebb758536d8bdb67`|`aether_voxel`|AetherStorm, AetherEcology, AetherCosmos|aether-storm, aether-ecology, aether-cosmos|98560 /1380|
|34 `4a9e3046ae5a0edf4e09d3192f1298301ceb6339`|`hydro_voxel`|HydroMirror, HydroShoals, HydroRivers|hydro-mirror, hydro-shoals, hydro-rivers|93184 /1116|

For each stem, take `src/population/STEM.cpp` and
`include/visions/population/STEM.h`; factories are `makeSUFFIX()` and indices
`SUFFIXIndex`. **Keep each triplet adjacent**, since `info()` adds family to
the first enum index. Copy each three-row SceneInfo block from tip36's
`src/population/population.cpp`, retaining exact IDs, seeds and preset ordering.
[Machine-readable inventory](baseline-import-001.json) includes those metadata,
palettes, source hashes and object/static-stack receipts.

PR32 and33 additionally use inline `volumeBand`, `volumeFirstBit` and
`volumeRunEnd` helpers from `include/visions/population/volume_voxel.h` (PR31).
They do not call the Volume renderer. All three use existing common sine/mix/
colour helpers and `voxel_projection.h`. No new external library is needed.

`supportsParallelUpdate()` is truthful for all three: projection dispatches the
supplied synchronous ComputeExecutor over work indices that map bijectively to
disjoint native columns. World/particle/wave preparation finishes before that
dispatch; the call joins before update returns. The ordinary compute pointer
may therefore be supplied unconditionally. The flag is not itself a dispatch
gate. Render spans are read-only.

**Do not import the cumulative donor App, Scene, main, PlatformIO, evaluator or
registry wholesale.** Donor App reserves144KiB; these scenes individually fit
the existing resident101376-byte arena. Keep resident OTA/first-frame hooks,
touch controls, serial protocol, native320×240, CPU240/LCD40 and no PSRAM.
Register only these gated families and rebuild every TU against the current
Scene API. Old object files are compile evidence, not ABI-compatible artifacts
to link into the newer resident build.

The original classes have no updateBatch override. The resident fallback is
correct and retains every context, but it reprojects each step; an optional
exact final-projection-only adaptation can follow separately. Do not skip the
intermediate kinetic occupancy, particle or water updates: camera clearance
uses them. No batching or quality-cut patch is bundled into this baseline.

Native qualification covers110592 simulation steps and5184 complete
serial/parallel frame/state comparisons across27 presets, with scalar coverage/
depth/reflection oracles, arena guards, route seams and temporal variety. These
are exact extracted-source archive builds labelled unversioned/dirty, not clean
target-package qualification. Classic GCC8.4 O3 ET_REL compilation passes:
scene text columns35319/21005/15170 B; projection static frames192/368/496 B.
Those are not linked firmware sizes, whole call-chain stack peaks or physical
HWM/FPS. Root must perform final shared-native/firmware/source/package gates.

Known rendering tradeoffs are preserved: PR32 has8-unit vertical occupancy and
one dynamic material per map column; PR33 has512 finite stylized particles,
quantized depth and dithered coverage; PR34 has sampled approximate reflection
with120-row per-column scratch. **Final output remains native320×240**; the
reflection scratch is an internal approximation, not a scaled framebuffer.
No code writes text/HUD or controls clocks, SPI, audio, networking or ports.

Practical physical risks are CPU cost, owner/worker stack margin and ordinary
catch-up multiplication. Projection has a worst bound of320×167=53440 depth
visits per frame, before occupancy/particle/reflection work. The logical smaller
arena of33/34 does not free part of a still-allocated101376-byte resident arena.
Measure new-image actual allocator resources, complete intervals/tails and
motion before claiming any FPS floor or memory saving.
