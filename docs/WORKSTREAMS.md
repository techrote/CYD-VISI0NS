# VISIONS-FOUNDATION-001 integration contract

All work is on `mission/visions-foundation-001` in one shared checkout. No subagent creates or switches a branch, commits another owner's files, modifies donors, publishes a release, merges, or flashes hardware. Principal owns git commits and integration.

| Owner | Exclusive paths | Responsibilities |
|---|---|---|
| Principal | `include/visions/scene.h`, `src/app/`, `src/platform/`, `tools/`, root build files, CI, other docs | Application, palettes, native/Windows host, target glue, build, evaluator, review |
| Display agent | `include/visions/display/`, `src/display/`, `tests/display/`, `tests/firmware/`, `docs/DISPLAY.md` | Portable competing pipelines, safe ownership, target DMA/parallel adapters, source-level firmware doubles and benchmarks |
| Kernels agent | `include/visions/kernels/`, `src/kernels/`, `src/kernel_scenes/`, `tests/kernels/`, `tests/compute_integration.cpp`, `docs/KERNELS.md` | Optimised/reference kernels, graphical demos, numerical and shared-worker integration comparisons |
| Population agent | `include/visions/population/`, `src/population/`, `tests/population/`, `docs/SPECIMENS.md` | Substantial independent specimen population, presets, memory, previews |

`include/visions/scene.h` is the shared C++17 contract. No SDL/Arduino dependencies in portable sources. Every scene allocates its persistent arrays through Arena on init; update and render do not allocate. Small object factories use nothrow new. At most one live scene on the embedded target. Scene rendering is const and must not mutate simulation, PRNG, palette, caches or timing state. This permits independent cores to render disjoint spans after update has completed. Shared contract changes go through the principal.

All scenes output host-endian RGB565 spans; the display adapter owns transfer byte order and DMA buffer lifetime. Three presets per scene, bounded x/y parameters [0,1], stable deterministic seeds. Update uses a fixed timestep supplied by the application. Render and simulation frequencies are independent. Resource figures distinguish arena allocation, object size, strip buffers and driver/OS overhead. Do not claim physical ESP32 speed from native timings.

Read charter, roadmap, qualification and canonical issue #1 before implementing. Inspect donor licenses and record exact refs. Original implementations are preferred where source licensing is absent or ambiguous. Source review is permitted; copying unlicensed source/assets is not.
