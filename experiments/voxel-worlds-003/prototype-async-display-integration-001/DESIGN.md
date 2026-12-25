# Finite async display integration 001

**Isolated overlay on immutable 3c8744f8; no shared edits, installation or
hardware result.** Command `@ID asyncdisplay COUNT N` accepts 1..128 presents and
N=1 or 4 copied fixed contexts per next indexed cache. Warmup is explicitly 0.
Root will install only after independent review and fresh target qualification.

The core is imported from frozen async-display001; only outer translation-unit
macro guards are added where necessary. Engine002/private current-M semantics
remain distinct from installed Amber003 arithmetic/worker code. There is no
App/Pipeline API alteration. A separate resident-OTA environment leaves the
ordinary roster and default macro-off code path alone.

## Ownership and command transaction

Require idle healthy App, completed first frame, touch ready, identical normal
selected/running VALID slot and inactive persistent Session. Save scene/index,
seed/preset/model/palette/params/horizon/pause/HUD and copy palette bytes. Drain
both sinks/UART, release only Scene, allocate 76,800 B internal back first, and
reuse 101,376 B of App's still-live arena plus its two RGB565 strips. Esp32Rows
stays allocated/idle; private producer owns core 0, owner/SPI/raster core 1.

Normal input/command/OTA dispatch is not serviced during the blocking loan.
Resource events drain before/after the frame loop, never per frame. The loop
copies at most 4 contexts, presents the previous immutable front, waits for
final real SPI drain and then producer/promotion. A yield occurs between owner
cycles. Controls remain fixed for this first command; each accepted job gets a
revision so one-frame pipeline latency is explicit.

Stop joins and destroys Engine control before back free and forced frame 0
baseline restore. Stop failure quarantines Session/back/arena and disables
normal rendering. A host timeout is uncertain, not cancelable teardown.
All sample rows dump after stop/free/restore or explicit quarantine outcome,
then one end and the correlated existing status quartet. Clock anchors reset
after final UART closure; no normal elapsed-time catchup includes the command.

## Borrowed benchmark sample storage

The existing 128-entry `samples` array is borrowed exclusively while bench is
idle; no new sample array or per-frame UART. Fields are written individually,
never reinterpret-cast. The new emitted schema has explicit meanings:

| Existing field | New async display meaning |
| --- | --- |
| simulation | Queue/copy wall time |
| raster / main_render | Private serial RGB565 expansion timing |
| compose | Total advance-call wall time outside private Pipeline present; includes metadata, producer wait and promotion, **not projection CPU** |
| submit / wait / present / prepare | Corresponding private Pipeline phases |
| interval | Owner cycle before queue through post-promotion return; excludes later sample capture/yield |
| compare | Final real Sink-wait completion interval; first entry 0, never invert it to FPS |
| worker_render / join | Actual presented / prepared sequence |
| service_gap / service | Actual presented / prepared internal scene frame |
| skipped_tiles / steps | Actual presented / prepared job revision |
| heap/block, ownership/completion, pixels/submissions | Actual sampled resource / private Pipeline quantities |

All fixed-control jobs must preserve exact sequence/revision relationships.
Prepared-valid is separate from completed display; an unpromoted failure must
not be reported as a newly displayed frame. The successful final prepared
cache has not been displayed. Full-frame strips have no overlay/damage/parallel
raster metrics to preserve in the repurposed fields. Normal benchmark entry
reinitializes its own count/data after this transaction closes.

A forwarding TimedSink records the timestamp immediately after each real
wait; its last wait is the frame completion observation. The interval between
those observations includes prior producer tail/promotion/capture/yield and
next queue/presentation, unlike owner-cycle time. Private phase medians overlap
and cannot be summed. No worker projection CPU time is manufactured.

## Limits and qualification

Zero-warmup displayed endpoints0..(COUNTâˆ’1)N differ from the normal benchmark's
30-warmup update-then-display endpoints. The prepared final endpoint COUNTÃ—N is
unshown. First-frame cold effects, different endpoints and the older semantic
kernel preclude a baseline FPS-gain claim. A matched serial control is future
work after actual ownership/overlap safety, with deliberate endpoint alignment.

Root's prior admission image fits1â†’3â†’10 cycles, but this new image must measure
its own heap, fragmentation and owner stack. The existing sample array is
unchanged; new Session/controller/sink and stack costs still matter. Native
tests use real host producers with synthetic hardware clock/heap/UART. Their
timings are not device numbers. Host actual-main tests do not execute the
target-only OTA preflight; a full private shadow compile checks that branch.

Required evidence: direct controller image/state/restore matrix, sink failures,
allocation/restore/quarantine branches, actual generated main sample/closure
checks, exact emitted scalar-token bounds including signed zero/full OTA marker,
fresh compiler/source/patch manifests and independent review. Preserve failures.
No reset, upload or physical serial is performed by this experiment's author.
