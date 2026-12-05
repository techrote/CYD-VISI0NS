# Independent batching-002 integration review

Status: **PASS for frozen source and independent host checks.** Complete target
build, timing, OTA installation and physical acceptance remain separate
parent-owned gates. Shared firmware and ports remain untouched here.

## Review contract

- Default batching off and fixed-work step count one. Default Scene batching
  preserves sequential updates. Rebuild all scene/App translation units because
  the virtual ABI changes.
- l/m/n overrides omit only unobserved intermediate projections. Every
  camera/frame/time/control context survives. Synchronous worker jobs finish
  before local frame contexts or projection jobs leave scope.
- Fixed-work qualification supplies N=1–4 steps per present in both modes,
  retaining 30 warmup plus 96 measured presents. Report mode, configured N and
  actual sample step count. A reset sequence ends at frame `126*N`.
- Interactive trace executes actual accumulator/cap/clamp/drop/zero-step paths,
  not the fixed-N branch. Report beginning/ending App frames and warmup context;
  its final native oracle follows the actual ending simulation frame.
- Timed windows admit no configuration mutation or UART dump. Check warmup,
  collection and dump command isolation, stop/error handling, pending touch,
  pause restoration, backpressure and frozen completion/hash boundaries.
- Preserve DMA ownership/final drain, receiver END consumption, short ACKs and
  deferred first-frame OTA rollback confirmation.
- Bound every telemetry record and each completion burst with the complete
  OTA identity. Its colon plus 64-character tree suffix adds 65 bytes. Bound
  bench and trace ends separately, including mode-dependent literals. The
  previous 2,819-byte completion burst had only 182 bytes of reserved margin;
  a bounded larger admission threshold may be needed within the 4,095-byte ring.

Tests must include generated production main.cpp with hardware boundary doubles
and independent sequential App references. Copied scheduling alone does not
qualify integration. A target probe must retain actual methods in its final ELF
and remain distinct from a complete application or target execution.

## Completed review

No source or protocol blocker was found. The generated source used by the
native checks matches all 16 applied shared files byte for byte after newline
normalization; the 137-file shared build inventory was also checked.
See [candidate provenance](candidate-input-review-001.json) and the
[post-apply source gate](applied-input-review-001.json). The latter is a source
equivalence checkpoint, not a new physical measurement. The complete target
build and any later native-identity extension need their own receipts.

| Independent check | Result |
|---|---|
| Every registered scene rebuilt with the new virtual ABI | 39 IDs; 234 full native image/state comparisons |
| Default supplied contexts | Exact frame/time/dt/parameters/horizon/compute pointer; zero, invalid, paused, unselected and released guards |
| Actual production main, ordinary versus trace | 288 exact frame/state/image/clock-anchor/remainder/clamp/drop snapshots |
| Synthetic timing matrix | Batch off/on, cap 0/30; update/render completion costs 250/2,500/9,000 µs; UART pauses 0/45/150 ms |
| End-line host reaction | Six bench/trace × 1/17/128-byte write cases; immediate next command accepted |
| New physical rig | Ten offline test groups independently rerun; no hardware accessed |

Logs: [all scenes](all-scene-execution-001.log),
[clock and closure](clock-execution-002.log), and [rig tests](rig-tests-001.log).
The clock reference executes the same production ordinary loop after a common
first 29 warmup presents; accumulator arithmetic is not copied. Only RTOS/UART
boundary doubles advance synthetic time. A generated hook in the narrow UART
double injects the host request **inside the write completing the end line**,
before the remainder of the firmware loop runs. This catches readiness ordering
that an after-loop observer could hide. It is a software byte-acceptance model,
not physical FIFO, USB or scheduling timing.

The collection boundary excludes only UART pause duration from both loop and
cap anchors, preserving the last warmup's work and accumulator remainder.
Completion now reserves the combined end/status burst and restores Idle before
any end byte can be serviced. All five OTA helpers, post-present first-frame
confirmation, resident receiver and display/DMA implementation remain unchanged.
The App/Scene/l/m/n batching implementation also matches the prior reviewed
batch001 candidate exactly.

[Capacity receipt 002](capacity-002.json) includes the full OTA marker. Status
is 1,469 bytes against the 1,535-byte rejection cutoff. Trace begin/bench begin/
sample/trace end/bench end payloads are 715/593/649/794/476 bytes. Including
newlines and all four status records, trace/bench finish bursts are
3,289/2,971 bytes. `free()>3400` reserves at least 3,401 bytes, giving 112 bytes
of margin at the largest bound. `capacity-001.json` is retained from the
superseded staged-finish design and is not current readiness acceptance.

The new rig agrees with the source: fixed final oracles use `126*N`; trace
oracles use the actual ending App frame, with warmup and measured step/drop/
clamp scopes retained. It audits every raw TX/status transaction and temporal
ABBA order, waits for the complete correlated post-end status quartet, binds
the exact package/source/normal VALID slot and sends no recovery commands after
uncertainty. A source-matched native evaluator with the full tree marker remains
a required preflight gate.

## Reproduce the independent checks

Configure this CMake folder with `BATCH_SOURCE` pointing to the frozen candidate
tree, build Release and run CTest. It contains two tests: all-scene context/
fallback and actual-main clock continuity. The retained configuration uses
MSVC Release C++17 `/fp:precise` and the existing narrow hardware doubles.

```powershell
python experiments/voxel-worlds-003/prototype-voxel-update-batch-002-review/check_capacity.py
python experiments/voxel-worlds-003/prototype-voxel-update-batch-002-review/verify_inputs.py --applied
python experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001/test_rig.py
```

Before integration, omit `--applied` to check the matched base and patch
applicability. Changed inputs invalidate the source receipt; do not silently
weaken it when adding a later native-identity extension. There are no new pixel
buffers, per-frame heap allocations, quality changes or target performance
claims in this review.
