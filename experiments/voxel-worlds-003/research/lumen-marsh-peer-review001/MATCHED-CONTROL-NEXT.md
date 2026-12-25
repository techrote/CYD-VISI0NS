# Next matched finite actor control — design only

Wait until root's first actual async display/ownership gate passes. Preserve
the current frozen actor and wrapper; no implementation is supplied here.

The narrow comparison should use the **same private Engine002 kernel,
snapshot/front, RGB565 expansion, Sink bridge, strip mode, prepare setting,
seed, presets, controls, copied contexts and finite endpoints** in one image.
Changing from Amber003 to the older actor, or comparing different displayed
endpoints, would confound the attribution.

Add only a guarded Session-level `waitPrepared` operation, delegating to the
existing Engine.waitReady without promoting front. It would require active,
pending, healthy, nonquarantined and nonreentrant state, and preserve accepted
work/storage on failure for normal joined cleanup. No App/Pipeline API change
or generalized scheduler is needed. Leave original frozen001 unchanged and
make a reviewed new checkpoint.

| Requested schedule | Owner sequence |
| --- | --- |
| overlap | prepare copied next job → present previous front/final DMA drain → existing wait/promote |
| wait-before-present | prepare same copied next job → waitPrepared **without promotion** → present same previous front/final DMA drain → existing immediate wait/promote |

Both modes display frame0 first, then the same subsequent snapshots and
revisions, and finish with the same prepared-but-unshown cache. The only
intended difference is when the producer wait occurs. The bounded wrapper
can choose a per-command mode, which must be emitted as actual schedule in
begin/end and strictly admitted by a new same-image ABBA rig.

Existing owner-cycle and final-real-wait interval measurements cover both
schedules. Label outside-present time as potentially including producer wait
before or after presentation; do not rename it projection CPU. Row0's display
interval remains undefined/zero. Exclude it from FPS, retain cold/warmup scope
and preserve complete tails. If adding warmup, align both modes' **displayed**
frame range and accepted context counts explicitly.

The actor already counts `overlap_observations` when producer writing is true
at presentation entry. Emit that existing counter with its precise meaning:
it is not overlap duration, utilization or proof of spare core capacity.
Wait-before-present should report zero; overlap may report fewer than all
frames if a job finished before presentation began.

Host checks should hold the producer behind a barrier and show that serial
control cannot begin SPI until release, while overlap can begin the previous
front safely. Both must retain identical complete RGB565/state/sequence and
context results, final DMA leases, cancellation/stop/restore behavior and
no new per-frame allocation. Recheck formatter bounds, target retention/stack,
source/image provenance and physical heap before a matched measurement.

Then use small same-image ABBA cohorts at N1/N4 and selected presets, with
identical idle yields, sample capture, transports and restored baseline. Report
actual complete intervals/tails, displayed endpoints, remaining stack and heap,
not an extrapolated FPS gain. Keep any neutral or negative result.
