# Independent review A: PR28, PR30, PR31

The original scene sources are ready for root-owned integration, full-app build and physical qualification. No required correctness fix was found. All baseline files remain preserved byte-for-byte; the separate optional batch patch preserves exact output and awaits physical measurement. This review did not open a serial port, flash a board, modify root source, switch its branch, commit or push.

| PR | Exact reviewed head | New family IDs | Exact-head local checks | Hosted qualification |
| --- | --- | --- | --- | --- |
| [28](https://github.com/techrote/CYD-VISI0NS/pull/28) | `63206301349cf8a177858f4bbf87ba3475f703fa` | atlas-celestial / atlas-biomes / atlas-voyager | 4/4 PASS | [47478405551](https://github.com/techrote/CYD-VISI0NS/actions/runs/47478405551) SUCCESS |
| [30](https://github.com/techrote/CYD-VISI0NS/pull/30) | `1d16bd7cd9af8682eb2338d37fbd5afc1f67e002` | strata-depths / strata-skyworks / strata-frontier | 4/4 PASS | [47479713372](https://github.com/techrote/CYD-VISI0NS/actions/runs/47479713372) SUCCESS |
| [31](https://github.com/techrote/CYD-VISI0NS/pull/31) | `6f49998d3d5bd9b43ebc9aca3939ca1e71e9710d` | volume-relics / volume-life / volume-horizons | 4/4 PASS | [47481102298](https://github.com/techrote/CYD-VISI0NS/actions/runs/47481102298) SUCCESS |

The PRs form a dependency chain 28 -> 30 -> 31. Each contributes three family IDs and nine presets, 27 new worlds here in total. The six standalone source/header files are also byte-identical at cumulative PR36 `594f8a2c6170f828c1e77f1887ea476d6157981c`. [Integration instructions](INTEGRATION.md) and [exact import manifest](baseline-imports.json) are the primary handoff. Shared registry/common/CMake/evaluator edits from donor branches must be adapted append-only; they must not overwrite newer lab/OTA/transport work.

Local native checks cover the actual exact-head app, command parser, entire population and new family route suite. Each family reproduces 36,864 route steps and 1,728 full RGB565 serial/parallel comparisons, including clearance, view-only horizons, route wrap, distinct outputs, short-arena refusal and guard bytes. Across the three new-family suites this is 110,592 route steps and 5,184 full output pairs. Strata also checks 1,536,066 mirrored visibility boundaries and floor/roof separation; Volume checks all 561 band masks,100,000 finite-run reconstructions and 16,384 actual nearest-span/scalar coverage comparisons. Full console output is retained in the three `evidence/pr-N-LastTest-001.log` files. MSVC C4127 warnings are expected compile-time theme/overhead branch constants, not test failures.

Fresh real classic LX6 GCC8.4 O3 compilation passes all three exact source translation units. These are retained ET_REL objects, not a complete app link or target execution. [Resource receipt](evidence/target-objects-001/receipt.json), section/symbol/stack outputs and compiler plus156 actual local/system dependency hashes per object are retained.

| Family | Native arena | Classic object | Alignment | Indexed image | Other resident maps |
| --- | ---: | ---: | ---: | ---: | ---: |
| Atlas | 101,376 B | 888 B | 4 | 76,800 B | 16,384 B heights +8,192 B packed materials |
| Strata | 101,376 B | 888 B | 4 | 76,800 B | 16,384 B floor +4,096 B roof +4,096 B packed materials |
| Volume | 101,376 B | 1,044 B | 4 | 76,800 B | 16,384 B occupancy +8,192 B material bands |

Object sizes already contain each scene's 512-byte RGB565 material table and sky/glow cache. There is no extra full RGB565 framebuffer, per-frame heap or new task. Synchronous worker callbacks read immutable scene/maps and write disjoint permuted columns; update joins before raster, and raster is pure. No new source touches SPI/DMA. Lifecycle/control/state-hash calls still require the existing owner/executor/display drain contract.

Review found no invalid shift, out-of-range map/material/index access or surviving callback context in the admitted domains. Positive depth 2..168 and bounded terrain/focal values satisfy the exact corrected reciprocal helper's |numerator|<65,536 condition. Volume's band masks special-case32 and its coverage writer clamps to the eight 240-row words. Camera routes wrap periodically and preserve protected clearance; descending sections recover uphill before the seam. Strata is intentionally floor plus opaque roof half-spaces; Volume is sampled span-based finite occupancy with 8-unit height quantization and 32-unit material bands, not exact pixel DDA. These quality approximations are stated and preserved. Existing third-party notices remain required; these new procedural repo sources introduce no external assets or libraries.

[Optional batch implementation and evidence](optional-batch-001/README.md) retains every camera/control context and renders only the final indexed cache. Final dynamic-dispatch host proof passes 5,718 RGB565 pairs, 8,742 state/cache pairs and 22,494 contexts, with unequal image poisoning, RGB565 sentinels, count 0..4, mixed executors, nonfinite controls, horizons and wraps. The matched same-new-Scene-API target text/literal cost is +384 B across all three translation units; object/arena/data/BSS are unchanged. This is code/resource evidence, not a target speedup. Root's ordinary App can retain the correct inherited fallback and select this optimization separately.

The following contact sheets contain the 27 new native 320x240 frames at step 240, palette 2, default scene seed/controls/horizon, HUD off. Each tile retains original pixels; labels are outside the render. [Manifest](evidence/native-previews-001/manifest.json) binds both serial/parallel evaluator receipts, equal full frame/state hashes, source inventories and executable/PNG/RGB hashes. These are host renders, not LCD readbacks or motion/FPS evidence. The source archives intentionally produce unversioned/dirty native markers and do not pretend to be clean git checkouts; their exact source is instead bound by the immutable head and per-file inventories.

![Atlas native previews](evidence/native-previews-001/pr-28-contact.png)

![Strata native previews](evidence/native-previews-001/pr-30-contact.png)

![Volume native previews](evidence/native-previews-001/pr-31-contact.png)

Reconstruct the exact reviewed source subsets from already fetched local git objects into a fresh directory:

```powershell
python materialize_snapshots.py --repo C:/cyd-diviner/CYD-VISI0NS-voxel-worlds-001 --out C:/cyd-diviner/CYD-VISI0NS-pr-review-a/reconstructed-fresh
```

The original three source inventories retain 316/320/324 files, with required AGENTS/README/ROADMAP/QUALIFICATION/mission docs, portable sources, tests, tools and notices. Build them using each exact CMakeLists and the commands in `evidence/pr-N-native-001.json`; `run_native.py` records the local default workspace path and focused build/test selection. `make_previews.py` reproduces the source-inventoried27-preset host renders; `target_objects.py` reproduces the original target translation-unit probes. Compiler/environment and build-artifact digests are retained. Root must supply a new truthful full commit/tree, full-app target link/flash budget, first-frame/VALID identity, heap/HWM, actual displayed cadence, same-image native end oracles, controller readbacks and owner motion observations before making physical performance/quality or merge claims.
