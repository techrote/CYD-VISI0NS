# Finite async-display physical rig

**Offline-tested preparation; no port has been opened by this author.** Root
owns the new clean build, package, resident install and COM28. This rig measures
the reviewed finite private Engine002/current-M wrapper, not ordinary playback
or the Amber003 worker implementation. Its first physical stage must be
COUNT1/N1, followed deliberately by the bounded larger stages.

The contract is the frozen [main adapter](../../prototype-async-display-integration-001/main-adapter.inc)
and [integration guide](../../prototype-async-display-integration-001/README.md),
patch `0047218aa9b8ca570ce22f2abd8cc1a0e528448756f4d1fc0c04557dee39b348`.
It requires environment `cyd-serial-ota-async-display`, app O3/dependencies O2,
the display/FreeRTOS/LMN/Amber/worker-boot flags and a **new clean source**.
Old D37/admission images and dirty shadow builds reject. The prototype's shadow
binary is not a package to install.

## Root-owned sequence

From `C:/cyd-diviner/CYD-VISI0NS-voxel-worlds-001`, substitute root's actual new
package and completed successful retained-session install receipt. Outputs
must be fresh; none of these capture commands builds, uploads or resets.

```powershell
$finiteRig = 'experiments/voxel-worlds-003/evidence/async-display-physical001'
$finitePackage = 'NEW-CLEAN-DISPLAY-PACKAGE/ota-app-only'
$finiteInstall = 'NEW-DISPLAY-INSTALL-RECEIPT.json'

# Offline plans never construct a serial object.
python "$finiteRig/capture.py" plan --stage smoke
python "$finiteRig/capture.py" plan --stage qualification --package $finitePackage

# After root's reviewed install/first-frame PASS/normal VALID qualification:
python "$finiteRig/capture.py" status --package $finitePackage --install-receipt $finiteInstall --output "$finiteRig/preflight-window-001"
python "$finiteRig/capture.py" capture --stage smoke --transport window --package $finitePackage --install-receipt $finiteInstall --output "$finiteRig/smoke-window-001"
python "$finiteRig/analyze.py" --capture "$finiteRig/smoke-window-001" --package $finitePackage --install-receipt $finiteInstall --output "$finiteRig/smoke-window-analysis-001"

# Inspect the preceding closed PASS, resources, remaining stacks and display.
python "$finiteRig/capture.py" capture --stage short --transport window --prior-pass "$finiteRig/smoke-window-001" --package $finitePackage --install-receipt $finiteInstall --output "$finiteRig/short-window-001"
python "$finiteRig/analyze.py" --capture "$finiteRig/short-window-001" --package $finitePackage --install-receipt $finiteInstall --output "$finiteRig/short-window-analysis-001"
python "$finiteRig/capture.py" capture --stage qualification --transport window --prior-pass "$finiteRig/short-window-001" --package $finitePackage --install-receipt $finiteInstall --output "$finiteRig/qualification-window-001"
python "$finiteRig/analyze.py" --capture "$finiteRig/qualification-window-001" --package $finitePackage --install-receipt $finiteInstall --output "$finiteRig/qualification-window-analysis-001"
```

There is no automatic progression between invocations. Stream transport, if
chosen later, requires its **own complete smoke→short→qualification chain** and
fresh directories with `--transport stream`; a window PASS cannot admit it.

| Stage | Explicit ordered cohorts | Presents / recorded owner cycles on PASS | Defined completion intervals |
| --- | --- | ---: | ---: |
| smoke | COUNT1 N1 | 1 | 0 |
| short | COUNT8 N1, COUNT8 N4 | 16 | 14 |
| qualification | COUNT96 N1, N4, N4, N1 | 384 | 380 |

The last order is ABBA-style workload ordering, **not a speedup A/B**. N1 and
N4 perform different supplied simulation work and end at different camera
states. Repeats remain separate via ordinal/repeat/N/transport fields.
Prior admission requires the same package, install receipt, transport and all
configured public controls. Both previous stages are recursively raw-audited;
their results hashes and exact settings are bound. A larger stage must begin
with the same paused frame 0. Negative, uncertain and trend-stop outcomes never
authorize progression.

## Identity and quiet ownership

The only port is COM28 and only MAC `b8:bb:11:82:b2:24` is admitted. The reused
Link sets DTR/RTS false **before** opening; one root process owns it. Package
hash/size/full embedded marker, exact live source and tree, first-frame install
receipt, healthy touch-ready state, selected=running normal VALID, classic
dual-core chip, CPU 240/LCD 40 MHz, native 320×240, 4 MiB/no PSRAM and the two
1,572,864-byte OTA slots are rechecked. Live status has no binary SHA; the
retained successful install receipt supplies that binding.

Preflight also checks at least 101,376 primary bytes, 20,480 strip bytes and
the borrowed 11,776-byte Sample array. These are current image observations,
not proof that back/control/task allocations will fit. No old heap/largest or
old stack value is substituted for the new image's actual snapshots.

The exact configuration prefix is `status`, `pause 1`, `hud 0`, `cap 30`,
`damage 0`, `pipeline 16`, `prepare 1`, then the chosen transport. Every command
waits for its full same-ID quartet. Scene, seed, preset, model, palette, x/y,
horizon, compute, parallel, batch and benchsteps remain unchanged. The ordinary
cap30 is saved/restored; the finite loop itself does not apply that cap.

For each finite command, no further host TX occurs until the full ordered
transaction closes:

```text
begin
before-release → released → back-allocated → engine-started → demo-complete
→ engine-stopped → back-freed → idle-grace → restored
COUNT sample rows → end → status/touch/resource/OTA quartet
```

Phase observations may transmit during the loan; sample rows transmit only
after joined stop/free/restore. No per-frame UART, normal App input or OTA
service runs inside the loan. Do not touch the display during a test. Complete
closure is followed by at least one second of paused idle and a fresh status.
The selected scene remains paused, HUD off, cap30; the tool does not resume a
tour, change to another scene or perform cleanup commands.

Begin must declare private `serial-owner-core1` raster and producer core0,
fixed strips16/prepare1, private seed `0x414d4252`, zero warmup, copied controls
and no extra sample array. The **global parallel/compute flags are restored
ordinary controls**, not evidence of private raster parallelism. Source and
actual-main host tests establish that the existing raster worker receives no
demo jobs; there is no target per-worker execution counter in this protocol.

## Counters, timings and restoration

For successful sample i, presented sequence/revision=i and frame=i×N; prepared
sequence/revision=i+1 and frame=(i+1)×N. Each row must account for 76,800 generated
and transmitted pixels and 15 submissions. End must report COUNT
accepted/completed/promoted jobs, COUNT×N contexts, zero sync errors, positive
producer remaining-stack HWM and final prepared frame COUNT×N **unshown**.
The last completed display is frame (COUNT−1)×N. Control revision is a separate
metadata sequence; it is not the numerical scene-frame ID.

`owner_cycle_us` partitions queue + private presentation + outside-presentation
wait/metadata/promotion time. It excludes later sample capture and the idle
yield. `display_interval_us` measures successive actual final-Sink-wait
completion timestamps and includes intervening tail/yield/next work. Row 0
has no prior completion and is zero: it is omitted from cadence distributions,
average FPS and deadline counts. COUNT1 therefore has **no cadence estimate**,
no infinite peak and no passed cadence floor. Owner-cycle statistics still
contain its one recorded first sample. Allocation, engine/world bake and initial
front preparation precede the measured owner loop; zero warmup does not assert
cold caches. Pipeline phase distributions overlap;
never sum their medians, and never label outside-present time projection CPU.

The analyzer preserves all samples/resources and each cohort's P50/P95/P99/max,
mean/min, defined completion-average FPS and interval deadline counts. Reported
displays and recorded owner cycles remain separate for partial negative runs.
All timing is firmware timing, not optical panel refresh. Zero warmup and the
older private current-M kernel make D37/Amber003/normal-benchmark FPS gains
unsupported without a later matched control.

Restore requires the saved scene and every public control, healthy selected
VALID status and explicit paused App frame 0. This restarts camera history.
Pre/post x/y public status is preserved at five decimals; copied begin values
at six decimals must agree within 5.6e-6. Raw float bits, device private-cache
pixels, restored software pixels and LCD GRAM are **not observed** here.
A later reinitializing bench cannot prove what restore left behind.

## Resource evidence and negative closure

Retain all phase/sample/settled heap and largest-block values, summed regional
historical low-watermarks, owner/producer remaining-stack HWM, jobs, RX and
loss counters. HWM means remaining bytes. The SDK low-watermark sum can combine
different regions' lows from different times and is not a simultaneous global
peak-use measurement. Requests and allocator deltas remain distinct; don't
infer the actual dynamic TCB charge from sizeof(StaticTask_t).

Three strictly descending settled free-heap values **or** largest-block values
stop a run, with a named reason. This is a bounded diagnostic trend, not leak
proof or endurance. Joined owner-memory completion does not prove when idle
tasks reclaim separate RTOS stack/TCB storage; both20ms and one-second
observations retain `rtos_reclamation: not-proven`.

Known negative packets may contain fewer phases/samples and false
`prepared_valid` after a completed display but failed advance. They are not
forced into positive COUNT/counter relationships. Successful restoration,
unreleased rejection and retained quarantine are classified separately; no
further UART follows any negative. Stop failure must retain storage and mark
ready=false, with no falsely reported free/restore phases.

The 180-second host deadline cannot cancel blocking firmware waits. Timeout,
short write, malformed/noisy UART, wrong identity, integrity loss or incomplete
closure preserves partial raw/results and closes the Link. No retry, status
flood, stop/reset/OTA command or implicit free is sent. Root must establish
completion deliberately before another operation.

## Offline qualification and provenance

```powershell
python "$finiteRig/test_rig.py"
python "$finiteRig/freeze.py" --check
```

[offline-tests-005.log](offline-tests-005.log) passes eight groups, including
complete window and stream chains, all public-scalar mutations, custom
seed/model/preset/palette/params/horizon restore, recursive prior binding,
independent heap-only/fragmentation trends, phase/sample/COUNT/N/revision/
unshown/pixel/submission/time mutations, raw summary/order corruption and
negative/quarantine/uncertain no-more-TX closure. Temporary fixture packages are
explicitly SYNTHETIC and nonflashable; clocks/heaps/Link/status/self-test are
doubles. No serial object or physical result is generated by these tests.

[provenance-001.json](provenance-001.json) freezes these scripts/tests/guide and
the original source contracts. An actual new package still needs the candidate
plan and real retained install gates before physical use. Later capture/review
files are separate evidence and do not rewrite this offline checkpoint.
