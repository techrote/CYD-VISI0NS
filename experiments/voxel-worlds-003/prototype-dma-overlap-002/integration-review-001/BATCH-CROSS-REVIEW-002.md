# Voxel update batching cross-review

**PASS for source correctness, native/model checks and target method retention.
No integration blocker found.** Complete-application build, target timing,
interactive smoothness, stack high-water and endurance remain unqualified.

The reviewed isolated candidate is
`experiments/voxel-worlds-003/prototype-voxel-update-batch-001`, based on clean
source `49c83777af2ee73328212418652139e9bf46d509`, firmware tree
`ada9e83001b8318247756673571e0166b9e292f9daa20021c9c70983f5028b86`.
This review changed neither shared firmware nor the candidate. No port, board,
target build, commit or push was performed.

The source patch preserves sequential `App::step()` context values, including
uint32 frame wrapping, integer millisecond calculation, dt, parameters, horizon
and compute executor. Unselected, paused, zero and out-of-range App requests do
not advance. The zero guard precedes construction of the four-context array;
target disassembly confirms the guard precedes its 112-byte initialization.
The 160-byte Xtensa ABI entry frame still exists on that path.

The three voxel overrides repeat every camera, yaw, frame and control update,
then produce the final projection once. Their skipped projections clear/write
derived image/sky/work-stat caches; subsequent camera advancement does not read
those caches. Final work-stat resets remain equivalent. `NamedScene` forwards
the method, while other scenes retain sequential updates through the default
implementation. The synchronous `ComputeExecutor::forRows` contract and both
executor implementations drain their work before returning, so neither a
FrameContext nor the final projection's stack job escapes the batch call.

Main-loop elapsed-time clamping, four-step cap, accumulator subtraction and
excess-step dropping retain their original placement and arithmetic. The new
compile-time gate is opt-in. Benchmark warmup and measured steps remain on
`App::step()`. Changes in real execution time will naturally affect subsequent
interactive catch-up counts; exact supplied-step parity is not a promise of
identical wall-time animation scheduling.

Independent execution of the frozen three native executables passed:

| Check | Result |
| --- | --- |
| API replay | 3,072 full native RGB565/state comparisons; 7,680 retained steps |
| API update projections | 6,720 sequential versus 2,688 batched |
| Actual generated main, disabled | 864 cases; 1,035 update projections |
| Actual generated main, enabled | 864 cases; 315 update projections against 1,035 sequential reference |
| Due-step coverage per scheduler mode | 0/1/2/3/4: 108/108/72/72/504 cases |
| Scheduler edge cases per mode | 432 dropped-time cases; 108 clamped-time cases; pause on/off |
| Benchmark isolation | 30 warmup plus four measured single steps, final image/state, dump and pause restoration |

The replay covers seven experimental aliases, Gate fallback, all presets,
changing controls/horizons, compute off/on, guarded arenas and pure rendering.
The actual-main model disables compute and parallel display; it is
complemented by the separate worker-enabled API replay. Each scheduler case
reselects its scene, while API replay retains 160 evolving steps per case.
This distinction and the absence of execution-time feedback are stated in the
candidate README. Counts above are eliminated projections, not CPU-time or FPS
measurements.

Raw independent execution logs:

- [API replay](batch-exact-output-review-002.log)
- [Scheduler disabled](batch-scheduler-off-review-002.log)
- [Scheduler enabled](batch-scheduler-on-review-002.log)

`git apply --check` passes on the current shared source. Comparing the retained
initial patch with the current patch shows only the early zero-count guard
and the shifted main.cpp hunk caused by the new base. Existing DMA preparation
controls and corrected v2n serial capability metadata are preserved.

The independent inventory and exact demangled symbol audit in
[review_batch.py](review_batch.py) passes; its receipt is
[batch-inventory-review-002.json](batch-inventory-review-002.json). It validates
normalized base/generated inputs, all retained/generated/shared file hashes,
five executable/ELF/bin sizes and hashes, the experiment fingerprint, patch
applicability and all six actual linked batching methods. The probe remains
an incomplete non-installable image: 279,201 flash bytes and 21,048 static RAM
bytes are whole-probe totals. Four target contexts occupy 112 bytes; the
retained App entry frame is 160 bytes, excluding callees and worker stacks.
There is no added scene-arena or pixel buffer and no per-update heap allocation.

The final inventory includes 48 retained files (including `PLAN-NEXT.md`), 14
generated inputs and 137 shared-source inputs. Its experiment fingerprint is
`9a1343d7c4ecfbde25845c31a2031f80563982899df6f1214f60e0a71390d785`.
The proposed plan correctly separates fixed-work N=1–4 comparison from normal
interactive recording: 3 scenes × 4 step counts × ABBA is 48 cohorts / 4,608
timed presents, with final oracle steps 126/252/378/504. The plan is explicitly
proposed work, and its extra runtime controls/recorder are not claimed as part
of the current batching patch.

Before adoption, build the complete matched application, run the OTA
first-frame/VALID gates, and capture multi-step interactive timing/service gaps,
frame/state sequence, heap and stack evidence. A one-step benchmark cannot
establish the candidate's intended interactive benefit.
