# Live DMA preparation control candidate

The separate [prepare-live-control.patch](prepare-live-control.patch) includes
the preparation API plus a lightweight `prepare 0/1` serial command. It allows
same-image physical A/B testing without another application update. It is an
alternative combined patch; apply it instead of `prepare-before-wait.patch`,
not on top of that patch. Shared repository files have not been modified here.

The mode defaults off. `prepare 1` enables preparation before the preceding DMA
wait, and `prepare 0` returns to scalar swap inside submission. The parser uses
the existing bounded decimal 0/1 grammar and preserves output on invalid input.
The change adds no control surface, dynamic allocations, worker or pixel buffers.

Both `status.prepare_before_wait` and `bench_begin.prepare_before_wait` report
the effective pipeline configuration. `pipeline 1/4/8/16`, damage changes,
transport switches and scene transitions preserve that mode. Startup alone
restores the default. Configuration happens between completed frames. During
benchmark warmup, collection and dumping, `prepare` returns the existing
correlated `busy` record and cannot change the active configuration; the normal
UART external-command count records the attempted intervention. Stop remains
available under its existing behavior.

## Executed offline coverage

The isolated CMake project compiles the generated candidate parser, pipeline,
adapter and actual ESP32 `main.cpp` against the existing firmware hardware/RTOS
doubles. It also links the current application core. Physical identity, clock,
heap, timing and LCD output in these transcripts are synthetic.

All five CTest cases passed: parser qualification, normal firmware-source model,
LCD initialization failure, heap allocation failure and touch failure. The
normal [720-record transcript](evidence/runtime-firmware-normal-001.json)
contains the added control coverage and all pre-existing source-model checks:

- Default off, live on/off, invalid-command rejection and correlated status.
- Persistence through strip and damage reconfiguration and transport changes.
- Two matched four-frame windows with exactly equal state, complete framebuffer
  hashes and transmitted-pixel counts across preparation off/on.
- Attempted mode changes in warmup, collection and dump produce `busy`, preserve
  the enabled mode and increment the external-command count.
- Actual configuration/parser/telemetry orchestration, cancellation, scene
  models, worker admission, backpressure and failed-boot diagnostics remain covered.

The [test receipt](evidence/runtime-tests-001.log) records **5/5 passing**.
The [corrected capacity receipt](evidence/runtime-capacity-002.json) checks the
actual candidate status/finish formats with bounded integer/string widths,
including the OTA build marker's colon and 64-character source-tree suffix.
It bounds status to 1,421 B (below the 1,535 B formatting limit) and the finish
batch to 2,819 B versus its 3,001 B reservation and 4,095 B usable ring, leaving
182 B at the finish threshold. The capacity test recognizes comma-prefixed
experimental registry entries, including the longer interleaved scene ID, and
includes the extra `prepare_before_wait` boolean.

The earlier [capacity receipt 001](evidence/runtime-capacity-001.json) and the
capacity output embedded in the original build-script log are superseded:
their build-marker bound omitted that 65-byte OTA suffix and understated the
status and finish-batch bounds. They are retained as review evidence; use
receipt 002 for the current capacity conclusion.

The source-model build identity records the base worktree revision, as in the
existing native harness. It is not a packaged-firmware identity for the patch.
The exact generated candidate code is bound separately by
[runtime-candidate-inputs.json](evidence/runtime-candidate-inputs.json) and the
experiment [provenance inventory](evidence/provenance.json). A real target
integration must rebuild and package its actual modified source fingerprint.

## Reproduction and physical next step

From the repository root in Windows PowerShell:

```powershell
& experiments/voxel-worlds-003/prototype-dma-overlap-002/tools/build-runtime.ps1
git apply --check experiments/voxel-worlds-003/prototype-dma-overlap-002/prepare-live-control.patch
```

The PowerShell tool finds CMake on PATH or the Visual Studio 2022 Build Tools
installation. It generates ignored candidate files, builds the isolated
native model and runs the five tests and capacity gate. Source-model builds
do not initialize physical hardware or open serial ports. The existing
compile-only Xtensa probe qualifies the preparation methods; a full classic
ESP32 application build with the live parser/control changes remains required.

After independent review, apply the combined patch to the experimental OTA
lane, then build/package/install with the normal source/image/self-test gates.
Keep preparation off for the first matched baseline, then issue `prepare 1`
outside a benchmark and run the same settings again. Check the returned status
and each `bench_begin` mode before accepting a cohort. Use repeated ABBA cohorts
and compare frame/state hashes, full transmitted pixels, prepare/submit/wait
cost, service gaps and complete-frame interval tails. No physical speedup is
established by this candidate or its synthetic clock.
