# Quiet async-cache admission rig

**Ready for root-owned physical qualification; no physical probe has been run by
this author.** This is an allocation, actor-lifecycle and public-control restore
test. It does not display the prepared cache, measure FPS or establish restored
pixels. All offline fixtures are explicitly synthetic and temporary.

The [root-owned integration](../async-admission-integration-001/README.md) builds
clean source `3c8744f8eab50fea86a4654105c34ef2fd539aea`, full tree
`5360b3680b078a676d659f088a297d78ed2b74b7b37c3dd013fed15dca714e52`.
Its 847,040-byte application SHA-256 is
`7bd22c2c8891721c1080e01f7f727580acaa457929cee38e1715d72b6601e51e`.
The [new package](../async-admission-integration-001/candidate-image-001/ota-app-only/manifest.json)
passes the offline plan; old D37 is deliberately rejected. Installation and
first-frame/VALID admission remain root's responsibility. The rig requires
the retained successful install receipt; a built binary alone is insufficient.

## Admission and commands

Run from `C:/cyd-diviner/CYD-VISI0NS-voxel-worlds-001`. PowerShell variables below
are task-local conveniences. Replace `NEW-INSTALL-RECEIPT.json` with root's
completed retained-session receipt; do not substitute a native test or a prior
D37 receipt. Every output directory must be fresh.

```powershell
$admissionRig = 'experiments/voxel-worlds-003/evidence/async-admission-physical001'
$admissionPackage = 'experiments/voxel-worlds-003/evidence/async-admission-integration-001/candidate-image-001/ota-app-only'
$admissionInstall = 'NEW-INSTALL-RECEIPT.json'

# Offline only; never constructs a serial object.
python "$admissionRig/capture.py" plan --package $admissionPackage

# Hardware commands below are exclusively for root, after the reviewed install.
# One non-resetting identity query; it does not change scene or parameters.
python "$admissionRig/capture.py" status --package $admissionPackage --install-receipt $admissionInstall --output "$admissionRig/preflight-001"

# Configure pause 1 / HUD 0 / cap 30, preserving every other public scalar,
# then send one probe. No scene changes, tour, bench, snapshot or reset.
python "$admissionRig/capture.py" capture --package $admissionPackage --install-receipt $admissionInstall --repeats 1 --output "$admissionRig/probe-001"

# Offline replay; creates resources.csv, jobs.csv and analysis.json.
python "$admissionRig/analyze.py" --capture "$admissionRig/probe-001" --package $admissionPackage --install-receipt $admissionInstall --output "$admissionRig/probe-analysis-001"

# Optional progression, only after inspection of the preceding complete PASS.
python "$admissionRig/capture.py" capture --package $admissionPackage --install-receipt $admissionInstall --repeats 3 --prior-pass "$admissionRig/probe-001" --output "$admissionRig/repeats-003"
python "$admissionRig/capture.py" capture --package $admissionPackage --install-receipt $admissionInstall --repeats 10 --prior-pass "$admissionRig/repeats-003" --output "$admissionRig/repeats-010"
```

There is no automatic progression from one run to another. A repeated run
requires an audited same-package/same-install PASS, unchanged public controls,
and an initially paused App at frame 0. Negative or resource-trend outcomes
cannot authorize progression. This limits each invocation to 1, 3 or 10 probes.
The controller leaves the saved scene paused, HUD off, cap 30. It does not resume
animation automatically or attempt recovery operations.

## Protocol and guarantees

Only COM28, MAC `b8:bb:11:82:b2:24`, is admitted. The reused Link sets DTR and RTS
false **before** opening. One owner must hold the port; subagents never open it.
The new environment must be `cyd-serial-ota-async-admission`, with the admission,
FreeRTOS producer, LMN, Amber and worker-boot gates enabled. The package checks
application O3/dependencies O2, clean commit/full-tree, image size/hash and the
embedded full marker. Every status quartet rechecks classic chip, board, native
320×240, CPU 240 MHz/LCD 40 MHz, 4 MiB/no PSRAM, exact full source/tree, healthy
touch-ready state, and selected=running normal VALID in the expected two-slot
layout. The install receipt separately binds the binary and successful
first-frame transaction; live status does not expose an application binary SHA.

Each configuration or status command completes its correlated quartet before
another command is sent. Probe closure is one begin, nine ordered phase rows,
one end, then the same-request status/touch/resource/OTA quartet:

```text
before-release → released → back-allocated → engine-started → job-promoted
→ engine-stopped → back-freed → idle-grace → restored
```

A PASS requires the exact lifecycle flags and one accepted/completed/promoted
job, three contexts, sequence 1, prepared internal frame 3, no sync errors,
positive producer remaining-stack HWM, no input/telemetry loss and no pending
RX. The prepared result is explicitly **not displayed**. A complete early
rejection or known negative lifecycle closure is retained as negative evidence;
it stops the series without another UART command. Stop failure must retain the
quarantined arena/back/control and disable normal rendering, with no freed or
restored phases falsely reported.

The probe saves all public scene/seed/preset/model/palette/parameter/horizon,
pause/HUD/compute/raster/transport/strip/cap/damage/prepare/batch/benchsteps
settings. A successful restoration must report the same values and **App
frame 0**, not continued camera time. Pre/post x/y status has five decimals;
the saved-end format has six. The audit requires identical five-decimal
public status, preserved signed zero there, and saved-end agreement within
5.6e-6. This is not raw float-bit observation.

Every TX/RX byte and host monotonic timestamp is retained. Offline replay
checks exact command order, positive unique request IDs, complete closure
before any next TX, no undecoded/partial/noisy JSON, raw hash, package/install,
and exact saved transaction bodies. Saved initial/configured status and probe
summaries are independently rebound to derived raw records. Prior-run controls
are taken from the audited raw configured quartet, preventing a summary edit
from changing future admission settings.

## Resource interpretation and stopping

Each phase records actual free INTERNAL|8BIT heap, largest block, lifetime
minimum, owner remaining-stack HWM and pending RX. End records actual producer
remaining-stack HWM, jobs and sync errors. HWM values are **remaining bytes**.
Request sizes are 76,800 back + 2,272 aligned control + 8,192 producer stack;
the 344-byte StaticTask_t API type is not the dynamic allocator's exact TCB
charge. Engine 4/Driver 64 bytes are static baseline types. Neither subtracting
these sizes nor old D37's 86,004-byte largest block proves actual admission or
reclamation on this new image.

After every positive closure the controller leaves at least one second of
ordinary paused idle, then collects fresh status. Three strictly descending
settled **free-heap values OR largest-block values** stop the series, with
`heap_free_progressive_loss` and/or `largest_block_progressive_loss` recorded.
This detects heap-only loss as well as fragmentation-only decline. It is a
conservative bounded trend rule, not proof of a leak or complete endurance.
Phase deltas and non-monotonic changes remain inspectable in the CSV/raw data.

Both the built-in 20 ms idle-grace phase and the extra one-second snapshots
retain `rtos_reclamation: not-proven`. Joined owner-memory completion does not
prove when FreeRTOS's idle task has reclaimed its separate stack/TCB. No task
handle is queried after deletion and no memory budget is relaxed to force PASS.

## Failure closure and limits

The 60-second host deadline does not cancel firmware waits. Timeout, short
write, malformed JSON, wrong identity, unexpected event, partial closure or
offline mismatch closes the Link and preserves failure evidence. The tool sends
no retry, cleanup/status flood, reset, OTA request or second probe after that
uncertain state. Root must establish completion before a deliberate recovery.

`ADMISSION_PASS` is limited to finite allocation/lifecycle/public scalar/frame-0
evidence. It establishes no restored physical software hash, LCD GRAM, optical
refresh, touch liveness during the loan, displayed async overlap, FPS or long
endurance. A later `bench` reinitializes the scene and therefore cannot prove
the pixels or state left by restore. This rig intentionally sends no bench.
Native frame-0 oracles and future displayed-front qualification remain separate.

## Reproduce offline validation

```powershell
python "$admissionRig/test_rig.py"
python "$admissionRig/freeze.py" --check
```

[offline-tests-006.log](offline-tests-006.log) passes nine groups: real candidate
admission and old D37 rejection; actual controller plus analyzer replay;
1→3→10 prior gating; negative restored/quarantined closure; timeout without
retries; phase/scalar/frame/job/marker/pending-RX/quartet mutations; early TX
rejection; saved-summary/prior mutations; and independent heap-only/fragmentation
trend stops. Fixtures use a fake Link/clock/heap and the actual native host007
event shape. They do not instantiate a serial object. Temporary outputs are
labelled synthetic and are removed by the test fixture.

Failed logs 001 and 005 are preserved: 001 exposed inconsistent synthetic
resource bounds; 005 exposed a mutation-test fixture retaining live Python
aliases instead of serialized independent summaries. Corrected fixtures pass;
neither failure is physical evidence. Logs 002–004 preserve intermediate passes.

[provenance.json](provenance.json) binds this rig, logs and offline plan to its
reused guard code, actual source contracts, prototype and new package. That
pre-install inventory is not a physical qualification receipt. Subsequent
captures and review files must remain distinct rather than rewriting it.
