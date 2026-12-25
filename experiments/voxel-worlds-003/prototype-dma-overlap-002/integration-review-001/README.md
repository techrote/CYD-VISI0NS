# Applied DMA/live-control source review 001

Outcome: **PASS for focused native integration; target/hardware pending**.
This review compiles the actual shared source after base `84077e9`, rather
than the ignored generated candidate copies. It performs no serial or
physical operations. Root owns the full target build and device qualification.

## Findings and receipts

- [Source equivalence and OTA review](source-review.json): all ten applied
  files equal their generated live-control candidate in normalized LF content.
  Rollback deferral, OTA rejection, first-frame confirmation and receive-start
  functions are unchanged from `84077e9`; receiver source/header and partition
  layout are unchanged. Final frame draining remains before confirmation.
- [Direct DMA test](dma-120frames.log): freshly compiled shared Pipeline,
  Lovyan adapters and byte-order code pass 120 exact native frames across both
  adapters, preparation off/on, 1/4/7/8/16/32-row host strips, composition,
  native cache/damage paths, pending-buffer guards and failure recovery.
  Its timing model remains simulated, not a target measurement.
- [Final CTest](ctest.log): **11/11 PASS** with
  `VISIONS_STORMGLASS_LMN_EXPERIMENT=ON`: command protocol, display pipeline,
  allocation checks, actual-adapter model, seven-ID LMN integration, OTA
  receiver, shared compute/render integration, and four firmware-source
  normal/failure scenarios.
- [Actual-source telemetry bound](telemetry-capacity.json): full OTA marker
  and longest experimental ID are included; status 1,421 B, finish batch
  2,819 B within the 3,001 B reservation, leaving 182 B.

The actual firmware-source model tests default-off live control, effective
status/bench metadata, persistence through pipeline/damage/transport changes,
exact off/on frame/state hashes, and rejected configuration during warmup,
collection and dump. Its clocks, hardware identity, heap and LCD memory are
synthetic; this report establishes no physical speedup or panel result.

## Preserved failure and metadata correction

The [first focused gate](ctest-001-FAILED.log) passed ten tests and failed
`compute_render_integration`. Serial Breakwater reported parallel-update
support even though its SerialOrder path never dispatches a compute executor.
That reporting defect already existed at `84077e9`; it was not introduced by
DMA preparation. Root corrected the integrated specimen's capability method
to `schedule_ != SerialOrder`, retaining the original source hash and recording
the metadata-only deviation in its lineage. Rendering, state evolution and
schedule dispatch are unchanged.

The final broad compute integration test audits executor calls against the
capability flag across all 39 registered scenes, presets and update steps,
including worker shutdown/restart. It now passes serial, interleaved and
grouped-four variants, so no redundant mirrored assertion was added. The
failure remains visible rather than being excluded from the test set.

## Reproduction and source boundary

From the already-integrated worktree root:

```powershell
& experiments/voxel-worlds-003/prototype-dma-overlap-002/integration-review-001/run-native.ps1
cmd /c experiments\voxel-worlds-003\prototype-dma-overlap-002\integration-review-001\build-dma.cmd
```

The first script creates its own native CMake build/logs and stops on failures.
The second creates a separate actual-source DMA test binary; redirect its
output to a fresh receipt when retaining another run. No target PIO environment
is used. [Receipt and hashes](receipt.json) bind actual source, retained review
files and local native executables. The generated native build-identity header
is recorded independently from any later Git commit.

The older candidate generators assert unmodified baseline patterns and should
not be rerun on the already-applied tree. After integration, use root native
and target builds; keep the original patch/input inventory as historical
comparison evidence. Ordinary root commit/package gates must still freeze
actual source identity before a resident OTA update.
