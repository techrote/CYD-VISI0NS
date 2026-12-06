# PR35/36 detached review triage

Review worktree: `C:/cyd-diviner/CYD-VISI0NS-pr-review-c`, detached at PR36 head.
No root checkout/source, port or remote PR branch is changed by this reviewer.
Root owns combined integration, the resident updater and all physical work.

| PR | Exact head | Immediate dependency | Implementation |
| --- | --- | --- | --- |
| [35](https://github.com/techrote/CYD-VISI0NS/pull/35) | `b0d873fc3867c71d39e6c64fa90b8b879f2df48d` | PR34 head `4a9e3046ae5a0edf4e09d3192f1298301ceb6339` | Nimbus, two independently advected cloud tiles and projected plane-coverage caches |
| [36](https://github.com/techrote/CYD-VISI0NS/pull/36) | `594f8a2c6170f828c1e77f1887ea476d6157981c` | PR35 head above | Radiance, four sampled-depth emissive prefixes with two separately packed channels |

Both are unconditional append-only Foundation population entries, compiled by
the existing `src/population/*.cpp` glob. They introduce no new environment or
feature macro. Their own branches use an older `Scene` API, without the current
root's batch hook. Both register three contiguous family IDs with three presets
each, a nothrow factory and synchronous optional ComputeExecutor projection.

| Scene ID | Presets 0 / 1 / 2 | Palettes | Arena bytes | Default seed |
| --- | --- | --- | ---: | --- |
| `nimbus-skies` | Silver Cloudsea / Sunset Anvil / Boreal Cirrus | 2 / 1 / 6 | 100864 | `0x4e494d53` |
| `nimbus-climes` | Skyglass Archipelago / Thunderhead Basin / Emerald Stratus | 2 / 5 / 7 | 100864 | `0x4e494d43` |
| `nimbus-expeditions` | Veilfall Gorge / Tempest Run / Sunlit Cloudpass | 2 / 5 / 1 | 100864 | `0x4e494d45` |
| `radiance-polar` | Verdigris Aurora / Magenta Veil / Polar Crown | 7 / 3 / 2 | 99328 | `0x52414450` |
| `radiance-nebula` | Helium Gardens / Violet Nebula / Stellar Estuary | 1 / 5 / 2 | 99328 | `0x5241444e` |
| `radiance-expeditions` | Aurora Chasm / Ionfall Run / Amberlight Descent | 7 / 5 / 1 | 99328 | `0x52414445` |

Both retain a 76,800-byte **native 320×240 indexed output**. Nimbus adds
8,192 terrain bytes, 8,192 density bytes and two 80×48 coverage caches (7,680 B),
leaving 512 B below the inherited 101,376-byte arena ceiling. Radiance adds
8,192 terrain bytes, 4,096 density bytes and four 64×40 packed prefix caches
(10,240 B), leaving 2,048 B. Scene object, executor/task, strip and stack storage
are separate. Cache coverage/emission interpolation is an explicit spatial
approximation; the full output and terrain raster are not framebuffer-scaled.
No target heap admission or FPS is inferred from those sums.

Initial source review confirms each callback owns disjoint full columns and
its own 240-byte terrain-depth scratch; mutable projection preparation occurs
before the synchronous executor call, and raster reads completed immutable
state. Nimbus rejects cloud depths equal to or behind terrain. Radiance selects
only prefixes strictly in front of terrain and interpolates its two channels
separately. Packed terrain/sky codes fit their declared lookup tables. No
per-frame allocation, PSRAM, new LCD clock or feedback dependency is introduced.

The combined-app integration must append registry enum/metadata/factory entries
without losing root's existing gated scenes or other branches' additions.
Each family's three indices must remain contiguous for its `info()` lookup.
Common integration conflicts include rosters/count tests, CMake targets and
the gallery/evaluator tools; wholesale replacement with this older branch is
inappropriate.

Performance follow-up: default repeated fixed-step updates would regenerate
discarded projections in root's interactive accumulator for N=2..4. These two
engines' camera advance depends on immutable maps and scalar state, not their
previous projection. A separately tested exact final-only batch adaptation
therefore appears feasible. It is not yet implemented or a measured gain in
this triage checkpoint. Baseline source tests and native previews come first.

PR35's publication describes host execution; PR36 explicitly marked execution
pending. Neither publication establishes physical display/FPS/stack/heap
qualification. This review retains its own native receipts and root will bind
any later physical finding to the actual combined source/image.
