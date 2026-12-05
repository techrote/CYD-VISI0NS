# Async admission probe: early independent design review

**Design prerequisites; no target allocation or probe execution result.** The
frozen [002 review](async002-review-001/README.md) admits the isolated code only.
The next probe should borrow the drained/released existing 101,376-byte App
arena, allocate the 76,800-byte back span first, admit control/task resources,
execute one copied job, promote/drain/stop, and restore the synchronous scene
before rendering. Root owns any shared or hardware integration.

| Boundary | Required behavior |
|---|---|
| Snapshot | Copy index/ID, seed, preset, numerical model, palette, parameters, horizon, pause/HUD and frame metadata before releasing Scene; no borrowed SceneInfo pointer |
| Arena handoff | Finish final DMA and synchronous raster/compute jobs first; release the Scene and block input/OTA/lifecycle mutation while the probe owns its bytes |
| Back allocation | Request separate internal 8-bit storage before control/task allocation; retain the primary arena and both RGB565 buffers |
| Early startup failure | No live Engine or queued job; free all admitted probe resources before restoring; frozen 004 preserves caller bytes before world baking |
| Bake/job/failure exit | Always drain/join/destroy Engine before freeing back or rebuilding App; late bake can alter primary bytes even on failure |
| Restoration | Check select/healthy outcome before any render; restore scalar controls and force correct first-frame projection; invalidate display/cache/gesture state in the eventual main adapter |
| Heap observations | Distinguish completion ACK from deferred RTOS stack/TCB idle cleanup; never query a deleted task handle; use bounded idle observations and repeated-cycle evidence |

Restoration has a concrete source pitfall. `App::release()` preserves horizon,
pause and compute pointer. `select()` resets parameters to (.5,.5) and frame 0,
then applies an existing explicit horizon using those defaults. Restoring
parameters alone does not reproject; `App::setHorizonRow(same_row)` returns
early. A frame 0 restore can set the saved fields, then directly call the
existing Scene `setHorizonRow(saved_row, app.parameters())` to refresh voxel
projection without advancing time. An independent fresh-App oracle should
force a horizon refresh and compare nondefault eye/pace with both auto and
explicit horizons. A restored frame 0 is a restart, not camera continuity at
the saved pre-probe frame; label that distinction.

The existing raster task can remain idle and allocated after its synchronous
jobs finish. If it is retired, account separately for its own deferred RTOS
reclamation. The extra producer's 8,192-byte stack request and 2,272-byte
aligned control object are compile-time quantities until actual admission.
Allocate/free ordering and real capability-specific heap/largest-block changes
matter more than nominal total subtraction.

Keep the probe's outcome distinct from displayed performance. One job proves
admission and liveness; it does not prove useful overlap, unique-frame cadence,
low input latency or sustained health. No display should use the borrowed arena
until synchronous restoration succeeds. Any new serial command needs explicit
busy/closure/format bounds and a dedicated correlated response reader; generic
status readers reject additional event types. Service callbacks enqueue
controls rather than applying blocking lifecycle changes inside presentation.

Future target evidence should record every resource stage, failure/cleanup
branch, real worker stack high-water after the job, front sequence, restored
scene/controls/frame origin, free/largest capability heap before/during/after
idle cleanup, and allocator/task failures across repeated cycles. Complete OTA
image/source/self-test/VALID qualification remains a separate root gate under
the mission's existing update authorization.
