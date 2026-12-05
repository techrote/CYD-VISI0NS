# Independent Amber physical-rig review

**PASS; no blocking correctness issue found.** This reviews the prepared rig,
not a physical campaign. No UART was opened, no serial object was instantiated
by the additional wrapper replay, and no upload/helper commit was executed.
The integration's preceding frozen artifact inventory remains unchanged; this
review is a later, separately scoped receipt.

Reviewed `amber_rig.py`, `capture.py`, `analyze.py`, `generate_oracles.py`,
`install.py`, `build-native.ps1`, their tests and the reused identity/retained
updater/Link implementations. The root's [twelve synthetic groups](independent-tests-001.log)
rerun successfully. An additional [actual-wrapper replay](wrapper-review-001.json)
passes eight cases: success, dirty package rejection before preflight, baseline
identity mismatch before commit, candidate identity mismatch, wrong startup
scene, compute disabled, zero startup step and helper failure. Those tests
replace the helper and serial module; retained-helper port closure was reviewed
statically, not requalified on hardware.

The package gate requires the exact mission app-only format/MAC, image bytes
and SHA, slot capacity, dedicated Amber environment/flags and appO3/dependencyO2.
The install wrapper additionally requires clean source and uses the resident
updater's current full-input admission. It validates the old selected VALID
source against the preserved baseline receipt before any new commit. The
existing uploader checks the embedded source/tree marker and waits for image
SHA/ESP-image verification before selecting the inactive slot. Its retained
port carries the first-frame self-test PASS and new source/tree/VALID snapshot.

The wrapper correctly treats retained snapshots as **status + ota_status**.
It does not fabricate resource/touch rows; it checks the full build marker,
board/clock/memory/MAC/layout/VALID identity, healthy/touch-ready state, worker
scene, enabled compute and at least one startup step. Both preflight and commit
helpers close their ports on exceptions; the wrapper records FAIL and final
time without retrying commit or attempting an unsolicited restore. Its two-row
admission is followed by the capture rig's real four-record resource/capability
preflight. Target startup/first-frame/rollback behavior remains a target test.

The plan contains24 fixed and24 ordinary cohorts. Each has30 warmup and96 timed
presents; pair IDs preserve repeated references as separate comparisons.
Raw parsing enforces all-command temporal order, A/B/B/A, unique correlated
requests, begin/sample/end ordering, a complete post-end quartet and quiet timed
windows. The capture waits for that quartet before issuing another command.
Noisy, incomplete, externally modified, wrong-image or reordered evidence is
rejected. Sample admission requires full native76800 pixels, fifteen16-row
submissions, positive intervals/memory, correct step counts and unsigned phases.
Worker capability is checked before and after timing, and post-work stack
observation is required.

Fixed final App steps are126/504 for N1/N4. Fresh native generation uses the
matching full source tree, compute0/1, exact seed/palette/parameters/native
resolution, full image/state and cross-alias equality. Native PNG and rawRGB565
artifacts are hashed and reconstruction checked. Ordinary trace uses its
recorded actual ending App step, measured step sum and begin/collect/end
drop/clamp/remainder counters; its native manifest binds the closed capture
and raw UART hashes. Modes may reach different camera endpoints naturally.
The analyzer validates saved bodies against raw traffic and rejects changed
hashes/artifacts, missing native endpoints and incomplete plans before summary.

`build-native.ps1` uses the actual shared source, LMN+Amber and full-tree identity,
builds the new registry/boot targets plus relevant existing protocols/display/
compute tests, then runs a focused CTest selection. It was reviewed, not run
again here while root owns that build. Target link/stack/heap, installation,
physical timings, visual acceptance, endurance and optical scanout remain
separate. Initial comparisons attribute combined reference→candidate behavior;
they do not isolate cache-only mechanics or worker off→on scaling.
