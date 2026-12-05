# Amber003 same-image integration overlay

This is a reviewable integration candidate, **not an installed firmware**. It
keeps qualified Amber Shear intact and adds three exact-output alternatives in
one explicitly gated build. All generated source is isolated here; shared
source, build inputs, ports and the installed image were untouched by this work.
Target application link, physical timing and target startup qualification are
**NOT-RUN** for this overlay.

The base is clean `6802b11316588576eb86d6a4c81a35572256b740`, firmware tree
`141fe681bd9f6e523c5728072998ceb5fb9de5349d63db30d355851fdf41145b`.
Subsequent documentation-only commits do not change that source base. The
[generator](tools/make_candidate.py) reads immutable Git objects, copies the
frozen [Amber003 implementation](../prototype-amber-kernel-003/README.md), and
produces [the applyable patch](amber003-integration.patch). It never writes the
actual shared source.

| Scene ID | Factory | Projection | `supportsParallelUpdate()` |
|---|---|---|---|
| `stormglass-v2m` | Existing preserved M factory | Qualified current M | false |
| `amber003-cache` | `makeAmber003Cache()` | Sky-row/sun cache, existing span arithmetic | false |
| `amber003-math` | `makeAmber003Math()` | Cache plus exact shade/offset/signed-recurrence math | false |
| `amber003-worker` | `makeAmber003Worker()` | Same cache/math, optional synchronous column sharing | true |

All four use the same seed `0x414d4252`, three presets, native 320×240 image,
camera, controls, palette expansion and **101,376-byte arena**. Every supplied
batch context is advanced in order; only its final projection is produced.
Worker-with-compute-off is the same worker implementation running serially.
Cache/math variants truthfully remain serial even when compute is enabled.
The three alternatives share one engine snapshot and direct factories; no
`NamedScene` forwarding object or extra image/arena is introduced.

## Gating and minimal startup smoke

`VISIONS_AMBER003_EXPERIMENT` defaults off and requires the existing LMN flag.
Normal builds retain 32 scenes, LMN-only builds retain 39, and the Amber lane
has 42. The proposed native root CMake option enforces that dependency. The
dedicated `cyd-serial-ota-amber003` environment inherits the qualified LMN OTA
environment: application O3, dependencies O2, 16-row strips, 240 MHz CPU,
40 MHz LCD and the existing dual-slot layout.

That environment alone also sets `VISIONS_AMBER003_BOOT_SELF_TEST`. Before
`ready`, startup selects the worker alias, starts the existing compute backend
and executes one synchronous update. The ordinary healthy/frame check must
pass before the first LCD frame. Its first frame uses the exact worker output
with HUD off. Pool-init or allocation failure takes the existing failure path.
There is **no new persistent smoke-state flag**. The deferred first-frame OTA
confirmation and receiver region is byte-for-byte unchanged by the generator;
the actual target confirmation/VALID gate remains mandatory during installation.
Host doubles prove ordering and failure admission, not physical rollback.

## Executed native checks

[Enabled tests](evidence/tests-on-002.log) pass **5/5** under MSVC 19.38 Release
C++17 `/fp:precise`; [execution detail](evidence/execution-on-002.log) retains the
individual assertions and outputs:

- 2,304 registry/App groups compare complete RGB565 images and semantic state
  against sequential current M. Three aliases × three presets × two seeds ×
  compute off/on × batches 1…4 × sixteen control groups cover paused/resumed
  behavior, default seed selection, parameters, four horizons, eight palettes,
  partial-span guards, pure repeated rendering and exact arena admission.
- Existing LMN lifecycle/kernel tests retain 135 full-frame/state comparisons.
- Actual proposed ESP32 `main.cpp` is compiled under the established RTOS/LCD
  doubles. Worker startup completes before ready; the first 76,800-pixel frame
  and state match current M. Worker creation and SRAM allocation failures stay
  not-ready before any LCD submission. Cleanup leaves no modeled resources.

[LMN-only](evidence/tests-off-002.log) and
[ordinary production](evidence/tests-normal-002.log) each pass **2/2**, proving
alias exclusion and preserved roster sizes. The generated proposed root CMake
[configures successfully](evidence/configure-proposed-root-001.log) with tests
disabled; the isolated project compiles/runs the new actual-main and registry
tests. This snapshot does not copy every unrelated root test fixture, so that
configure log is not a claim of the complete repository suite passing.
Sanitizers were not run on this Windows toolchain.

The independent [patch replay](evidence/patch-replay-001.json) verifies captured
base bytes against Git, applies the patch in a fresh ignored directory and
compares every replayed file to the generated candidate. Imported engine and
header bytes match Amber003 exactly:

```text
engine a4e62de0b1f9459b524f5a35f79b369f1c53e8a6d9403bf524c83fc2a7d06a05
header ac16106c50876dce30af64dfc4f2592df0c8bde0701582a0ffb43330a5e5fde5
```

Registry first lines retain literal IDs beside their opening braces, so the
existing telemetry scanner sees all three aliases. The immutable base checker
[passes against the overlay](evidence/telemetry-capacity-001.json): largest
combined finish/status burst3,290 bytes versus admission3,401, with no ring or
format-buffer enlargement. The startup failure literals are included.

The [provenance receipt](evidence/provenance.json) hashes retained source,
patch, logs, generated candidate files and executed native binaries. The
source-input receipt records all captured candidate files independently of
later integration or publication.

## Resources and limits

The imported prototype's classic ESP32 object-only evidence reports a 308-byte
candidate object versus 56 bytes for the preserved reference: **+252 bytes**,
including 240 cached sky-row indices. The synchronous target job is 20 stack
bytes; candidate translation-unit text/literals are 12,205 bytes with no data
or BSS. Retaining both engines adds the candidate implementation, rather than
only the 335-byte difference between separately compiled alternatives. These
are inherited ABI/object observations, **not a linked flash, allocator block,
stack high-water or speed claim for this overlay**. The three direct factories
share that implementation. Root's eventual full target build and physical
memory/stack records decide whether the lane fits safely.

See [the physical plan](PLAN.md) for equal-work ABBA comparisons. Sky caching
can lose when little sky is visible; extra branches/register pressure and worker
dispatch can offset arithmetic savings. Keep negative results. Reference→cache
also includes Amber003's shared column-range refactoring; it cannot isolate
only the cache benefit.

## Reproduce without hardware

Run from the repository root using an installed CMake/CTest (absolute paths are
needed on this Windows host):

```powershell
python experiments/voxel-worlds-003/prototype-amber-integration-001/tools/make_candidate.py
cmake -S experiments/voxel-worlds-003/prototype-amber-integration-001 -B experiments/voxel-worlds-003/prototype-amber-integration-001/build-on
cmake --build experiments/voxel-worlds-003/prototype-amber-integration-001/build-on --config Release
ctest --test-dir experiments/voxel-worlds-003/prototype-amber-integration-001/build-on -C Release --output-on-failure
python experiments/voxel-worlds-003/prototype-amber-integration-001/tools/verify_overlay.py
git apply --check experiments/voxel-worlds-003/prototype-amber-integration-001/amber003-integration.patch
```

For the exclusion checks, configure fresh build directories with
`-DAMBER_INTEGRATION_ENABLE=OFF`, and additionally
`-DAMBER_INTEGRATION_LMN=OFF` for the ordinary roster. Fresh generated snapshots
and build directories are ignored. Applying the patch to real source, adding
focused CI, linking/packaging the target and installing it belong to the root
integration lane after review.
