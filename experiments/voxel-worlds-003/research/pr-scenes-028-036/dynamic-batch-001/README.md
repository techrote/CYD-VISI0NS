# Optional exact batching for PR32–36 voxel scenes

Status: source-only optional candidate. The worktree is detached at baseline commit 7d9446cfb691287efe4ccadb7727d6bf0a9dd15c. No commit or firmware application was made.

## Candidate change

The patch adds a Scene::updateBatch override to each new pack: Kinetic, Aether, Hydro, Nimbus and Radiance. A nonempty group advances every supplied frame context in order, then calls the existing native-resolution projection once with the final context’s synchronous ComputeExecutor. A zero count returns without reading the context pointer or mutating scene state. Ordinary update still advances one context and projects its image.

Each pack’s per-context work stays intact:

- Kinetic rebuilds dynamic occupancy before every camera-clearance test.
- Aether advances all particles before each camera update.
- Hydro rebuilds the current wave surface before every clearance test.
- Nimbus and Radiance advance frame and camera state for every context.
- The final project rebuilds the same indexed cache, cloud/depth layers and sky rows before the scene can be observed.

The final projection is safe to defer because none of these five simulations reads its prior projected image/cache while advancing. This is an optional implementation candidate; projection grouping is not an FPS claim. No renderer quality, controls, precision, App, display pipeline or public Scene ABI changed.

Patch: dynamic-batch.patch (SHA-256 7c94c7718ef93963b7f021f80b6ce881db7c83ff00a397db956767ac7ad866e2). It applies to the clean source at commit 7d9446c and touches only the five scene .cpp files. The original source copies in reference/ are byte-identical to their baseline Git blobs. Each is compiled into its own translation unit with renamed factory and inspection functions, so the comparison uses independent original factories.

## Native exactness oracle

The native test builds the complete core with one consistent Scene header/ABI. It calls the candidate through Scene*::updateBatch; the reference receives the same contexts through sequential original update calls. A real joined NativeRows worker supplies mixed compute contexts and renders the candidate’s final image in parallel.

Coverage includes all 15 factories, all three presets, three seeds, and counts 0–4 in repeated groups. Inputs vary frame number, time, dt, both parameters, horizon rows, and compute/null executor selection. Parameter sequences include NaN and both infinities. The test also checks view-only horizon changes and route wrapping.

After every group, the oracle compares scene stateHash, per-scene camera/frame and cache audits, and scene-arena guards. Before every nonempty group it poisons each declared projection cache with differing reference/candidate bytes. It compares complete native 320×240 RGB565 outputs at every recorded snapshot with output sentinels at both ends. Empty groups are checked as no-ops.

Final run (native-tests-final.log):

| Check | Result |
|---|---:|
| State/cache comparisons | 3,710 exact |
| Full RGB565 comparisons | 1,955 exact |
| Preserved frame contexts | 9,960 |
| Poisoned cache ranges | 5,211 |
| Empty batches | 270 no-op |
| Route tests | Five packs; 1,452 contexts and one Q8 wrap per pack |

native-input-contexts.csv records the exact generated inputs, including float bit patterns and executor selection. native-output-hashes.csv records an FNV-1a 64-bit native-frame hash and scene-state hash for each compared RGB565 snapshot. Their SHA-256 hashes, the executable hash, source files and patch hash are in SOURCE-MANIFEST.json.

Re-run the native oracle with:

~~~powershell
.\experiments\voxel-worlds-003\research\pr-scenes-028-036\dynamic-batch-001\build-and-run.ps1
~~~

## Classic ESP32 compiler probe

The five original and five candidate translation units were compiled as separate ET_REL objects with the installed Espressif classic ESP32 GCC 8.4.0 toolchain, -O3, the same baseline Scene header, and no exceptions or RTTI. Dependency manifests, commands, object hashes and updateBatch symbol names are retained under target-001/. All five candidate objects contain their override. size -B reported zero .data and .bss in these objects.

| Pack | Original .text bytes | Candidate .text bytes | Delta |
|---|---:|---:|---:|
| Kinetic | 39,420 | 39,371 | −49 |
| Aether | 21,245 | 21,208 | −37 |
| Hydro | 17,736 | 17,706 | −30 |
| Nimbus | 19,413 | 16,785 | −2,628 |
| Radiance | 16,765 | 13,658 | −3,107 |

This is object-level compilation and size evidence only. There is no full firmware link, board execution, physical display observation, or FPS result. The object deltas do not predict final linked application size or speed.

Re-run the object probe with:

~~~powershell
.\experiments\voxel-worlds-003\research\pr-scenes-028-036\dynamic-batch-001\target-001\build.ps1
~~~

## Lineage and preserved failures

The baseline source fingerprint is 718d1e7a1fec516cebc168ef272fd7afa08b12cbce1a44dea93b691e6a5e7410; the candidate firmware-input fingerprint is 1f6355d03f433f252b4ce41704c3e79eb3b2f8897f5cfbc429f72d038472f9fa. The separate successful Atlas/Strata/Volume optional batching work used as the design reference is retained at ../agent-a/optional-batch-001/.

An initial nested CMake harness failed because the firmware source identity target resolved CMAKE_SOURCE_DIR to the evidence folder. A target compiler attempt first passed -MF without -MD, which GCC rejected. Both attempts and the corrected workflows are preserved in NEGATIVE-ATTEMPTS.md and the numbered logs. A read-only cross-review found no blocker; see peer-review-001.md.


