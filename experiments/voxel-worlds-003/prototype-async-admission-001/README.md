# Async split-cache admission probe 001

**Isolated review overlay; NOT installed or physically exercised.** Applies to
base `d37ada07f373afb637caaf85b8f28df4fee2aa23`. Root owns integration, board
identity, packaging, OTA installation and physical operation. The author has
not changed shared firmware, previous evidence, ports or root build environments,
and has created no commits.

The narrow prerequisite is whether the resident classic CYD can admit
[Engine002](../prototype-voxel-double-index-002/README.md) using split storage,
complete one copied three-context job, retire it, and restart the synchronous
scene. It does not display the async cache, time overlap, or establish FPS,
contention, input latency or optical quality. A producer which fits could
still perform worse than the current renderer.

## Evidence

| Check | Outcome and scope |
| --- | --- |
| [Host007](evidence/host-007/results.json) | PASS: real host Engine split job/stop; 67 complete native RGB565/state restore comparisons including three Amber003 aliases and alternate float/first-order numerical models; 11 failure branches; actual proposed non-OTA main adapter with synthetic board/heap/UART boundaries |
| [Bounds004](evidence/bounds-004.json) | PASS: exact emitted-format conservative event lengths including LF 708/268/1,125 bytes; fixed %.6f trailing zeros and possible signed-zero controls retained; within formatter 1,536 and usable ring 4,095; each event drains |
| [Target003](evidence/target-003/results.json) | PASS: complete classic ESP32 resident-OTA compile/link in private shadow; exact full source marker verified; no upload |
| [Resources001](evidence/resources-001/results.json) | PASS: classic LX6 ET_REL compile-time accounting with transitive input hashes; no RTOS/heap execution |
| Live COM28 admission/cleanup/restore | **NOT-RUN** |
| Async display integration/overlap/FPS | **NOT-RUN; not implemented here** |

Target003 embeds
`VISIONS_BUILD:d37ada07f373:dirty:8b5f19b2f059bb46b55ac2cd0403dd13fa6bff475e65f2c2da7a712cc1f751d2`.
Its log reports 42,956 linked static RAM bytes and 846,677 flash bytes. The
image is an intentionally dirty overlay against the supplied base; integration
changes its fingerprint and requires a fresh build/package. Binary/ELF artifacts
remain under ignored `shadow-003/.pio/build/`, not a reviewed install package.

Negative checkpoints remain: host001 compile failed on a missing private
declaration; host002 rejected the mistaken prepared-frame 2 expectation;
host003 passed the initial controller suite. Target001 failed private Git
alternate setup before compile. Target002 compiled but failed its final
identity gate because that shadow omitted ten existing fingerprint-contract
files; it is not an identity-qualified image. Target003 includes the complete
allowlist and checks the actual embedded marker. Earlier receipts are not
relabeled as current-source qualification.

Bounds002/003 and qualification-check002 are preserved historical receipts.
Their end-event bound undercounted eight bytes by JSON float reserialization
and did not include two additional signed-zero bytes. Bounds004 replaces that
claim using actual emitted scalar tokens, the `0.130000`/`0.870000` regression,
and the nine-character `-0.000000` maximum. It also rejects shortened/invalid
float tokens and duplicate fields. The corrected maximum remains safely below
the formatter limit. [Qualification check003](evidence/qualification-check-003.json)
rechecks the unchanged firmware/target artifacts and explicitly records the
offline bounds-helper change since Host007; it does not relabel that native
receipt as a run of the corrected helper. No target rebuild is needed for
this evidence-only correction.

## Overlay and ownership

The [patch](async-admission.patch) changes only platformio.ini, a gated adapter
in main.cpp, and new `src/platform/esp32/async_admission/` files. Environment
`cyd-serial-ota-async-admission` inherits the Amber003 resident-OTA lane,
O3 app/O2 dependencies, native320×240 and existing 240/40 MHz. All added .cpp
files are macro-guarded; the ordinary lane does not need private headers.

The private Engine copy changes namespace/include spelling to
`async_probe_kernel`, guards independent .cpp files and includes Engine's
implementation as .inc. It preserves frozen Engine002 helpers instead of
substituting Amber003's modified common.h or mixing differing inline helpers
under one namespace. [engine-inputs.json](engine-inputs.json) binds originals
and transformed copies. No external code was newly imported; this is the
repository's independently written specimen, with no licensing grant inferred.

[probe.cpp](overlay/src/platform/esp32/async_admission/probe.cpp) is the tiny
portable lifecycle controller; [driver.cpp](overlay/src/platform/esp32/async_admission/driver.cpp)
adapts the frozen Engine; [main-adapter.inc](main-adapter.inc) supplies actual
capability allocation/resources/UART closure. Existing OTA receiver, deferred
Arduino rollback hook, first-frame self-test, slot handling and upload/reboot
commands are preserved. Runtime admission requires idle/healthy App, ready
touch, completed first frame, and identical running/selected normal VALID slot.
The actual-main host model omits OTA, so it does not execute those target-only
readiness checks; target003 compiles them.

The blocking core1 command runs at a frame boundary. Existing compute/raster
calls are synchronous and the prior presentation final-drains DMA. The command
also waits both sinks. No App update/render, touch input, command parsing,
OTA receiver service or LCD submit runs while the Engine borrows its arena.
The existing raster task remains idle/allocated and is not reused recursively.

1. Copy bounded scene ID/index, seed/preset/model, palette/params/horizon,
   pause/HUD and prior App step before releasing Scene. Retain App, arena and
   RGB565 strips.
2. Drain display/UART, cancel gestures, pause, clear compute pointer, release
   only Scene, then allocate **separate 76,800 B INTERNAL|8BIT back first**.
   Reuse the first 101,376 B of the existing App arena for maps/front.
3. Engine admits aligned control/sync/task while producer is parked, then
   bakes caller spans. Submit three copied contexts: Amber seed 0x414d4252,
   preset 0, Ember palette 1, params (.5,.5), automatic horizon, default final-only
   batched projection; no synchronous executor and no audit/image hashing.
4. Wait/promote/drain/stop/join, destroy Engine control, then free back. The
   prepared internal frame is 3/sequence 1; input indices 0/1/2 differ from the
   scene frame count. **No prepared image is displayed.**
5. Allow 20 ms idle observation, then re-select saved scene/seed/model at frame 0,
   restore scalar controls/compute/pause/HUD, and force direct Scene horizon
   refresh using saved params, including automatic horizon. Invalidate display,
   damage and gestures; reset timing anchors after all probe UART output.

This is an explicit **frame 0 restart**, not camera continuity at the old frame.
The direct refresh matters: select uses default params, setParameters alone
does not reproject, and unchanged App horizon can return early. The independent
fresh-App oracle initializes and refreshes separately rather than invoking
the restore helper being tested.

All ordinary post-release failures rebuild the saved synchronous scene,
including allocation, late begin/bake, submit/wait/promote/drain and telemetry
failures. Failed restore releases Scene and remains not-ready. Failed stop
instead **quarantines arena and retains Engine/back**, with no free/restore
or normal rendering. Static Driver survives until reset. This owner-only,
nonreentrant command should not hit stop rejection, but its controller model
tests the branch. It cannot guarantee recovery from an arbitrary stuck task.

## Actual target type accounting

| Resource | Classic LX6 bytes |
| --- | ---: |
| Existing maps/front reused | 101,376 |
| New back allocation request | 76,800 |
| Aligned control request | 2,272; alignment 8 |
| Producer stack request | 8,192 |
| StaticTask_t API type | 344 |
| Static Driver including Engine/cached telemetry | 64 |
| Saved / Result / Hooks | 84 / 160 / 32 |
| Copied context / palette | 28 / 512 |

76,800+2,272+8,192+344 = **87,608 nominal extra dynamic bytes**, excluding
allocator overhead/alignment/fragmentation and deferred idle reclamation.
StaticTask_t is an API type size, not the dynamic allocator's exact TCB request.
Driver 64 is linked static RAM, not that heap sum. Old free/largest values do
not prove admission for this image. Capability endpoint checks do not prove
arbitrary pointer ownership; this adapter supplies known live App storage
and an actual internal allocation. Root must collect real phase snapshots
and repeated cycles. A completion ACK proves owner-memory quiescence, not
RTOS stack/TCB reclamation; no deleted task handle is queried.

## Operator transaction, after root review/integration

After exact package/install/full-tree/self-test/normal-VALID preflight:

```text
@8001 asyncprobe 1
```

One sole serial owner, DTR=RTS false before opening. No further commands or
touch input until closure; never run inside a timed benchmark/trace. The
command itself needs no BOOT/reset. It is intentionally separate from the
unchanged normal parser and is absent from ordinary builds.

Successful closure is one correlated async_probe_begin, nine resource phases
in order (before-release, released, back-allocated, engine-started, job-promoted,
engine-stopped, back-freed, idle-grace, restored), one async_probe_end, then the
unchanged correlated status/touch_status/resource_status/ota_status quartet.
Require pass/restored/stopped/job_info_valid=true, arena_quarantined=false,
one accepted/completed/promoted job, 3 contexts, sequence 1, prepared frame 3,
restored step 0, no sync errors/RX bytes/telemetry drops. Require all saved
scene/control values, ready=true, exact installed source and selected/running
normal VALID in final status. Wait for the entire quartet before another TX.

Each event drains; end drains before status so ring capacity is independent.
Job counters are safely cached after joined stop before control destruction,
or labeled pre-stop if quarantined. Before Engine admission, job_info_valid=false
means zero counters are not a measured worker outcome. Failures may omit
phases: preserve all raw UART and explicit outcome. If closure is uncertain,
stop without recovery commands; root must inspect fresh nonreset status.
Every resource record labels deferred RTOS reclamation not-proven.

## Offline reproduction

From repository root in PowerShell; every output/shadow name must be new:

```powershell
$probe = 'experiments/voxel-worlds-003/prototype-async-admission-001'
python "$probe/generate.py"
python "$probe/run_host.py" --output "$probe/evidence/host-NEW"
python "$probe/test_bounds.py" --host "$probe/evidence/host-NEW" --output "$probe/evidence/bounds-NEW.json"
python "$probe/build_target.py" --shadow "$probe/shadow-NEW" --output "$probe/evidence/target-NEW"
python "$probe/run_resources.py" --output "$probe/evidence/resources-NEW"
```

The shadow has its own Git index/ref and a read-only local object alternate;
no commit or shared source/root .pio mutation. generate validates base hashes
and emits a project-relative patch. The target runner reverse-checks that
patch on the overlaid private tree and verifies its full embedded marker.
Source/private-helper/base inventories and raw commands bind the exact inputs.
The mutable operator README is outside the host executable-input inventory;
retained base inputs, including existing OTA fingerprint contract files, remain
bound separately. Updating this document does not relabel earlier test results.
Root may apply only after review on the supplied base. Intervening shared
changes need deliberate rebase/new checks/build/package/full OTA qualification.
This document does not make the ignored shadow image an install package.
