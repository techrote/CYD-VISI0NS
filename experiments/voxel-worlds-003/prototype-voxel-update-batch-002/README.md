# Exact live voxel batching and interactive trace candidate

This isolated source candidate adds live batching and bounded qualification
controls to current actual firmware. It is **native-tested and independently
reviewed; target build, OTA installation and physical performance are NOT-RUN
in this folder**. Root owns integration and hardware. The frozen batch001
source/evidence is untouched.

The base is clean commit `91b704f281534e749f904a751cb8faea15bf6657`, firmware
tree `954d0e03c2678aebd22be5d7817c43ba99a3656f52dbf80911fe450b1785e393`.
The generator copies current source, verifies/applies the reviewed
[batch001 patch](../prototype-voxel-update-batch-001/update-batch.patch), then
applies this folder's [live-controls patch](live-controls.patch). The complete
[integration patch](update-batch-002.patch) applies directly to that shared base.
Generated sources live under ignored `candidate/`; patch/input hashes preserve
them. Rebuild every App/scene object because the Scene virtual ABI changes.

## Behavior

`batch 0|1` defaults off. `benchsteps 1…4` defaults one. Fixed benchmarks retain
their legacy one-step behavior/string by default and explicitly report N when
selected. A `trace 1…128` records ordinary accumulator/cap/clamp/drop behavior,
including zero-step presents, into the **existing 128-entry Sample array**.
Thirty ordinary warmup presentations precede trace collection. Header/drain
time is excluded while the last warmup frame's real work remains in the next
ordinary elapsed context. Collection writes no UART data; dump follows later.
End metadata binds the actual final App frame to a dynamic native oracle.

The [exact protocol](PROTOCOL.md) documents keys, pause restoration, command
isolation, clock anchors and completion. DMA preparation controls and OTA
receiver/deferred first-frame confirmation code remain present. No larger UART
ring, format buffer, Sample array, pixel buffer or per-frame allocation is added.
The four-context stack array remains the reviewed batch001 implementation.

## Executed software evidence

MSVC 19.38 Release C++17 `/fp:precise` passes
[all three tests](evidence/tests-001.log); [full output](evidence/execution-001.log):

- Exact API replay: 3,072 full native RGB565/state comparisons, 7,680 retained
  fixed steps, projection calls 6,720→2,688 for its chosen batch mixture.
- Actual candidate main: **192 fixed-work cases**, four scenes including the
  default Gate fallback, all presets, compute off/on, batch off/on and N=1…4.
  Every warmup/sample step count, final frame/state/image/hash and restored pause
  matches a sequential App reference. Counted update projections are
  8,568 versus 12,240 sequential for that mixed workload.
- **16 actual-main traces / 856 ordinary loops**, cap off/30, elapsed inputs
  0…150ms, exact remainder/drop/clamp/frame/state/image comparisons, silent
  collection and dynamic final-frame accounting. Eight mode/phase cases reject
  configuration changes and restore pause on stop. Fixed/trace 128-sample dumps
  survive zero then 17-byte UART capacity without loss or simulation drift.
- The existing firmware-main regression executes unchanged test semantics on
  this candidate: **six groups / 720 protocol records**. Defaults, commands,
  display/worker paths, stop, touch isolation, kernels and failure handling pass.

These counts are correctness/work evidence, not target speedups or FPS.

Independent review separately covers [all 39 scenes](../prototype-voxel-update-batch-002-review/all-scene-execution-001.log)
with 234 exact comparisons, and [cost-bearing actual-main clock tests](../prototype-voxel-update-batch-002-review/clock-execution-001.log)
with 288 frame/state/image/clock/remainder/clamp/drop snapshots. Those synthetic
cases vary batch/cap, 250/2,500/9,000µs update/render completion costs and
0/45/150ms UART pauses; six partial-FIFO cases accept a new command immediately
after the host receives the end line.

The independent [capacity bound](../prototype-voxel-update-batch-002-review/capacity-002.json)
includes the real OTA marker: largest status payload 1,469 bytes fits the
1,535-byte cutoff; trace end plus status burst totals 3,289 bytes. Admission
requires free space >3,400 in the existing 4,095 usable bytes, leaving at least
112 bytes reserved. Idle is restored before end bytes are serviced, preserving
legacy host readiness. Full target flash/heap/stack cost remains unmeasured.

## Reproduce without hardware

Run from the repository root on the matching base; supply absolute CMake/CTest
paths if they are not on PATH:

```powershell
python experiments/voxel-worlds-003/prototype-voxel-update-batch-002/tools/make_candidate.py
cmake -S experiments/voxel-worlds-003/prototype-voxel-update-batch-002 -B experiments/voxel-worlds-003/prototype-voxel-update-batch-002/build -G "Visual Studio 17 2022" -A x64
cmake --build experiments/voxel-worlds-003/prototype-voxel-update-batch-002/build --config Release --parallel 4
ctest --test-dir experiments/voxel-worlds-003/prototype-voxel-update-batch-002/build -C Release --output-on-failure
git apply --check experiments/voxel-worlds-003/prototype-voxel-update-batch-002/update-batch-002.patch
python experiments/voxel-worlds-003/prototype-voxel-update-batch-002/tools/provenance.py
```

The tests use actual candidate orchestration/parser/pipeline and narrow existing
hardware doubles. Their identity header is deliberately extended to OTA marker
length for capacity checks; its synthetic source marker is not an installed
image identity. OTA itself is not mocked or executed. The generated legacy
test changes only its include target to this candidate. Provenance records
these generated test inputs, native executables and exact shared source inputs.

Integrate/build/package a complete resident image before physical adoption.
Run matched same-image fixed N ABBA comparisons, exact final oracles and real
interactive traces, then check stack/heap, service gaps, tails, motion and
stability. Retain negative evidence and the live batching-off comparison.
