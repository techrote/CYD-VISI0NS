# Next physical qualification: split-cache admission

**Recommended root-owned sequence; not an executed test.** First establish
allocation, task retirement and synchronous restoration. The current
[admission overlay](../../prototype-async-admission-001/README.md) deliberately
does not display its async cache, hold a display-front lease or measure FPS.
An admission PASS is a prerequisite for a later displayed-overlap experiment.

The reviewed overlay is based on D37
`d37ada07f373afb637caaf85b8f28df4fee2aa23`; patch SHA-256
`9ac9cea1a0e5e8f0957b3957b0c5c98a2e6811ed46a3b0b2cc79a63869949f65`.
Reviewed source/receipt hashes are retained in [inputs.json](inputs.json).
Host007 supplies 67 exact restore frames and 11 cleanup failures; corrected
bounds004 supplies 708/268/1,125-byte event limits. Those are host/compile
preconditions, not physical results. The ignored dirty target003 shadow is
not a package to install.

## 1. Integrate and admit one quiet transaction

Root should integrate against an explicit current source base, then rerun the
actual-source native restoration/adapter tests, macro-off lane, corrected event
bounds, shared telemetry-capacity checks and full classic OTA build. Preserve
the private helper namespace, source-tree fingerprint inputs, deferred Arduino
rollback hook and receiver fixes. Repackage into a fresh directory and retain
the exact source commit/tree, app SHA/size and install receipt. After the
normal guarded updater transaction, require first-frame self-test PASS and
selected=running normal VALID before probing. Current D37 identity alone does
not admit this new image.

Use COM28 only after verifying MAC `b8:bb:11:82:b2:24`, full new source/tree and
ready/touch/OTA status. Set DTR=RTS false before opening; one serial owner only.
Use a known attractive scene with HUD off, cap30 and a stable paused frame.
Pause before the probe so repeated frame-0 restores do not restart visible
animation. Do not start a tour, strobe, black frame, overlay, destructive heap
stress or repeated unattended scene changes. Keep the current LCD GRAM image
visible throughout the arena loan; the producer never owns SPI.

Save the complete preflight quartet and scene/seed/preset/model/palette,
parameters, horizon, pause/HUD, compute/raster/transport settings and App step.
Wait for each configuration command's full correlated quartet, then send one
new correlated command, for example `@8001 asyncprobe 1`. Do not pipeline any
other command, touch action, OTA operation or timeout retry into it.

Require one begin, these nine ordered resource phases, one end and the same-ID
status/touch_status/resource_status/ota_status quartet before the next TX:

```text
before-release → released → back-allocated → engine-started → job-promoted
→ engine-stopped → back-freed → idle-grace → restored
```

## 2. Admission, memory pressure and retirement acceptance

| Quantity | Evidence / acceptance |
| --- | --- |
| Primary maps/front | Existing live App arena, at least 101,376 B; Scene released only after both LCD sinks drain. App, arena and RGB565 strip allocations remain alive. |
| Back | One real 76,800 B INTERNAL\|8BIT allocation, requested first. Collect actual free/largest block after release and after allocation; generic capability endpoint checks are not ownership proof. |
| Control / producer | Aligned 2,272 B control request, alignment 8; 8,192 B RTOS stack request, priority 1/core 0; 344 B StaticTask_t API type is not the dynamic TCB's exact allocation. |
| Extra budget | 87,608 nominal dynamic bytes including that API type, before allocator/alignment/fragmentation costs; Driver 64 B is static and already in the new image baseline. Old D37 free 127,276/largest 86,004 B does not prove this image fits. |
| One accepted job | End: pass/restored/stopped/job_info_valid=true; accepted/completed/promoted=1, contexts=3, front sequence 1, prepared internal frame 3, sync_errors=0. The pass predicate also checks internal failed/busy/ready=false; those three flags are not separately emitted. Cache is explicitly not displayed. |
| Cleanup | Engine stop joins owner-memory completion; cache metadata/counters are copied before destruction, then control/synchronization retire before back free and App restoration. No deleted task handle is queried. |
| Restoration | Same saved scene/control/model/seed/pause/HUD/compute settings; restored step 0, healthy/ready and selected/running normal VALID. This is a fresh frame 0 restart, not camera continuity. |
| Integrity | No missing/duplicate/out-of-order phase, unexpected TX/RX bytes, input/telemetry loss, reset, panic, watchdog or OTA transition. Full raw UART and host monotonic TX/RX times are retained. |

For the first probe, retain every phase's free internal8 heap, largest block,
lifetime minimum, owner stack HWM and pending RX, plus worker HWM from end.
Report HWM as **remaining bytes**, not total use. Do not infer allocator
consumption solely by subtracting theoretical sizeof values. Compare released
versus back-allocated, engine-started versus engine-stopped, and back-freed
versus restored. App Scene allocation/free and deferred RTOS cleanup contribute
different deltas.

After one complete PASS, repeat a small bounded series (three, then at most
ten) with the same paused scene. Use a fresh request ID and complete closure
for each; leave at least one second of normal idle between transactions, then
collect a fresh status. The built-in 20 ms idle opportunity is not reclamation
proof. Check settled heap and largest-block trends rather than demanding
instant byte equality. Stop progression on unexplained monotonic free-heap
loss or collapsing largest-block trend; preserve phase records for diagnosis.
Do not raise heap budgets or disable the existing idle/raster task to force a
success. A restored allocation refusal is useful negative evidence.

## 3. Restored first-frame and liveness check

The current probe end proves restored App step 0 and native tests cover exact
frame 0 pixels; it has no device frame 0 hash or display-success field. After
closure, permit a normal presentation and verify healthy identity/status.
Keep paused while checking the saved view controls and optional owner visual
observation; do not describe software/native hashes as LCD GRAM proof.

For a separate post-probe reinitialization/rendering smoke, a short fixed
`bench 1`, benchsteps1 and matched controls must finish at App step 31 after
30 warmup plus 1 measured step. Build a fresh exact-source native endpoint 31
oracle, verify the end frame/state pair and wait for its post-status quartet.
**`startBench` calls `select` again. This check cannot validate the exact state
left by restore and could hide a bad restore.** It establishes only that the
normal reselect/update/render path still works. It changes the visible frame
within the same scene once, and does not prove frame 0 reached the LCD.

Exact physical software-restore proof would need a separate reviewed diagnostic
immediately after restoration, before any normal update or reselect: hash the
restored Scene state and full software raster into an idle existing strip,
compare with a fresh native frame 0 oracle, and label the result software-only.
That diagnostic is **not implemented by the current overlay** and would require
fresh native/target/formatter/source qualification. Do not invent a current
snapshot command or claim a bench endpoint supplies this missing observation.
Preserve the original saved pause state and resume a single accepted scene
only after all chosen checks pass; no automatic tour.

A broader restore matrix may then sample Amber003 aliases, auto versus explicit
horizon, nondefault parameters and a separately matched numerical model. It
should be a bounded deliberate run, not a conspicuous unattended audition.
Continue ordinary playback and touch/serial liveness smoke separately from
the admission transaction; never send touch/control input while memory is lent.

## 4. Failures, host deadlines and quarantine

Use a generous host transaction deadline (30 s initially) and retain elapsed
phase times. The current Engine's waits/join are blocking; this deadline does
**not** make firmware waits cancelable. A host timeout is an uncertain outcome,
not proof that firmware entered its explicit quarantine path. Close the link,
preserve the last phase/raw data and stop without retry, status flooding,
OTA attempt, freeing borrowed buffers or forced task deletion. Root may inspect
fresh nonreset status only after establishing that the operation has completed;
otherwise recovery requires a separately deliberate reset/restart decision.

An ordinary returned failure after release must stop/destroy any active actor,
free back and restore the saved synchronous scene. Failed restore must leave
ready=false rather than continue rendering invalid memory. Explicit stop
failure must retain Driver/back, mark arena_quarantined=true and ready=false,
and omit free/restore phases. No second probe is allowed in that state.
Do not deliberately force a blocked task or stop failure on an unattended
board; the existing host fault suite covers those branches. If a real failure
occurs naturally, preserve its complete negative evidence and classify it
separately from an allocation refusal with successful restoration.

## 5. Separate gate for one-front display overlap

This admission command has **zero active display-front leases**. Its successful
promotion does not qualify actual display lifetime or asynchronous cadence.
A later opt-in adapter must use `Engine::present` on its core 1 owner with
`SerialRows` and the existing RGB565/SPI owner. Keep the old raster worker idle
during that lane; do not borrow a synchronous ComputeExecutor or nest its jobs.

Only one presentation may lease the immutable front image/palette/control
snapshot. Submit copied next contexts to the free back; never reuse/promote
front or release/reset storage until the presentation returns after final DMA
drain, including boolean I/O failure. While a lease is active, a second present
and promotion must reject; blocking cancel/reset/stop from that same service
callback must reject. Queue controls and apply them outside presentation.
Verify this boundary first with the existing real host barrier/I/O suite, then
with a separately instrumented hardware smoke that records front sequence,
job completion, promotion and final sink drain. Do not infer it from this
allocation-only probe or display the async cache in the first admission image.

Only after these gates should a new same-quality A/B measure complete
intervals, ordinary step/drop/clamp accounting, one-prepared-frame control
latency, contention and tails. Admission alone gives no FPS forecast.
