# Optional exact batch compatibility for Atlas / Strata / Volume

This candidate preserves the reviewed original visuals and every simulation context, while projecting only the final indexed frame of a nonempty batch. It is optional and has no physical performance result. Root can use the unchanged sources first.

`tip36-exact-batch.patch` SHA-256 is `0e47efd98304dd9c07efa2abc99f82719ce2a722862adbef40e03e41d68dad80`. It touches only three new scene source files and replays byte-identically on immutable PR36 head `594f8a2c6170f828c1e77f1887ea476d6157981c`; their original bytes are identical at the individual PR28/30/31 heads. The three per-PR patches and original/candidate hashes are retained in `inputs.json`. No App, pipeline, main loop, SPI, worker or public API change is required in the current lab tree.

Each original update body is factored into `advance`. Ordinary `update` still calls advance then project. `updateBatch` returns immediately for zero count; otherwise it advances every supplied context in order and projects once using the final context's executor. Camera collision checks read only static maps/occupancy, never the projected image. All changes to speed, altitude, eye slew, route wrap, frame, yaw and horizon therefore remain sequentially identical. The final sky/glow tables are rebuilt by that final projection. Palette expansion remains the same pure renderer. No intermediate observer may run within a batch; the caller must supply a valid context array for its count and retain the synchronous executor contract. App currently admits only counts 0..4.

The method deliberately has no `override` specifier: it compiles with the old donor Scene API and automatically overrides the resident virtual hook. Old-API object compilation passes for all three. The actual native batch test instead builds the complete PR31 core with the new hook inserted consistently for every translation unit, then calls through `Scene*`; it does not mix incompatible vtable ABIs or test a copied projection algorithm. Original exact source files are compiled as independently renamed factory/reference translation units. Always rebuild the entire application consistently when changing a virtual interface; do not import object files from these probes into root firmware.

Final [native-002 evidence](evidence/native-002.json) passes 5,718 complete RGB565 comparisons, 8,742 map/cache/camera/control state comparisons and 22,494 preserved contexts. It covers nine families/27 presets, three seeds, count 0..4, mixed per-context worker/null executors, nonfinite control fallback, extreme horizons, periodic seams, descending routes and no-op batches. Each nonempty group starts with different poison bytes in the two projected image caches; equality proves a complete final cache rewrite. Pixel comparisons combine irregular serial spans with actual joined parallel row expansion and explicit head/tail RGB565 sentinels. Arena guards remain intact and used bytes remain 101,376. The earlier native-001 is retained as a narrower predecessor.

Real classic ESP32 GCC8.4 O3/no-RTTI/no-exceptions translation-unit objects retain all three updateBatch methods in [target-001](evidence/target-001/receipt.json). Objects remain 888/888/1,044 bytes and have no data/BSS. This is ET_REL compilation, not a full linked firmware or hardware execution. The fair resource comparison uses the SAME new Scene hook/header for original fallback and candidate:

| Family | Original fallback .text total | Candidate .text total | .text delta | Literal delta | Combined delta |
| --- | ---: | ---: | ---: | ---: | ---: |
| Atlas | 23,691 | 23,767 | +76 | +88 | +164 |
| Strata | 16,657 | 16,711 | +54 | +60 | +114 |
| Volume | 24,917 | 24,943 | +26 | +80 | +106 |

The total difference is +384 bytes of translation-unit text/literals; linked app cost may differ. [Same-ABI receipt](evidence/target-001/same-abi-comparison.json) binds exact objects and commands. Comparing the new candidate to the OLD donor API would instead produce much larger +2,856/+1,164/+3,040 text deltas because GCC also emits the newly inherited fallback loop; those are not the matched cost comparison. Static per-method stack reports are retained, not summed into a task high-water prediction: candidate updateBatch frames are Atlas 144, Strata 96, Volume 224 bytes. Current class/arena budgets are unchanged. Compiler binary and actual -MD system/local dependency hashes are retained.

Exact replay from local git objects into a fresh directory:

```powershell
python replay.py --repo C:/cyd-diviner/CYD-VISI0NS-voxel-worlds-001 --out C:/cyd-diviner/CYD-VISI0NS-pr-review-a/replay-fresh
```

The first standalone replay inherited Windows core.autocrlf and transformed whole files to CRLF. It failed byte parity only, and is preserved in `evidence/patch-replay-001-superseded.json`; no candidate/compiler input changed. The corrected replay explicitly sets `core.autocrlf=false` and `core.eol=lf`, and all three outputs match exactly in [patch-replay-002](evidence/patch-replay-002.json).

For native reproduction, reconstruct the exact snapshots using the parent helper, run `../generate_batch.py` in a fresh workspace (its default workspace paths are recorded in source), configure its full `batch-candidate-001` CMake project and add `test_batch.cpp` plus the three reference TUs as target `review_batch` linked to `visions_core`; exact build commands are retained in the receipts. Run `target_objects.py` for the candidate ET_REL resource probe. A new root package still requires its own truthful source fingerprint, full build/admission checks and physically matched batch0/1 fixed/ordinary cohorts. Count fewer projections as a concrete implementation change, never as an invented clock/FPS gain.

Independent [peer source/test-gate review](evidence/peer-review-001.md) passed with no blocker. It is explicitly a source review, not a repeated native/target execution.
