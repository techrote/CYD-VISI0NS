# Batch comparison readiness review

Reviewer: independent delegated read-only audit. Scope is the host-only batch comparison package at `experiments/voxel-worlds-003/evidence/pr-scenes-batch-comparison001`, the adopted eight-source candidate, its native/target build records, and synthetic offline mutations. No serial link, COM port, or hardware was used by this reviewer. No rig or firmware source was edited.

## Current disposition

**READY for root-owned physical capture using the frozen wrapper.** The rig author added exact-type checks and mutation tests for status/request IDs, hardware/resource/OTA values, timed endpoint IDs, and native endpoint/context fields. My re-audit passes the expanded synthetic suite and the actual candidate package/install-receipt admissions. This is readiness of the host rig only; the next physical cohorts still need their own native-oracle, frozen-host, UART, and image/state evidence gates.

## Checks that passed

- The source commit `244194ff7912dbb7edfe845def887e81677a584f` and tree `ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b` match the root-approved candidate. The physical package gate requires this exact clean source/tree and explicitly excludes the old `7d9446cfb691287efe4ccadb7727d6bf0a9dd15c` commit or `718d1e7a1fec516cebc168ef272fd7afa08b12cbce1a44dea93b691e6a5e7410` tree.
- Candidate build inputs use the standard PR-scene environment with application O3 and dependencies O2. The app-only companion package binds the approved source/tree to image `a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da`; the parent full-system package remains on hold and is not the package to pass to this rig.
- The eight firmware deltas factor exact per-context state advancement and project at the final context. Dynamic dependencies (Aether particles, Hydro waves, Kinetic occupancy/safety) still update for each supplied context. No App/API/roster/pin/clock/partition change was found.
- Target build succeeded with 42,876 B reported RAM and 985,753 B compiler flash use; the packaged app is 986,112 B. The integrated native qualification completed 64/64 tests successfully.
- All nine host rig synthetic tests passed twice. Offline mutation checks also confirmed duplicate RX JSON keys, TX inside a timed window, sample-index drift, post-status drop/clamp mismatch, and bounded child cleanup are rejected or closed correctly. A synthetic ordinary cohort retained its actual 312-step endpoint, distinct from the 216-step cohort, without forcing equal endpoints.
- Code inspection confirms fixed N4 warms 30 frames and measures 96 × 4 updates for final App step 504; smoke uses off/on and fixed attribution uses off/on/on/off for eight baseline-selected representatives. `ordinary-enabled` plans all 72 catalog entries with batch enabled at cap 30. Ordinary native generation is post-capture and binds both results and raw UART hashes to the actual endpoint set.
- Capture writes one command per request, rejects short writes without retry, rejects UART TX during the timed window, requires all four correlated post-end statuses, checks counters against status snapshots, and records source snapshots before/after the wrapped child. The wrapper cleanup escalation is bounded; its behavior passed an in-memory fake-process check.
- `python -m py_compile batch_compare_rig.py capture.py run_frozen_capture.py generate_oracles.py analyze.py test_batch_compare.py` passes.
- The actual app-only candidate package loads through physical admission as the exact clean root-approved source/tree and SHA `a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da` (986,112 B). The current firmware fingerprint is the same tree and clean.
- The retained candidate install receipt passes the offline admission helper for that package, including the recorded first-frame self-test and matching selected/running VALID image. The receipt hash is `2b0ae80516b6a12c68bb3e47d259bfb84bfe4bedc4f7531f4859f318b13926fb`.
- The final expanded synthetic suite passes 12/12. It now rejects coercible status/request IDs, booleans substituted for numeric identity values, float hardware/resource/touch/OTA fields, a float timed endpoint ID, `preset: false`, and `steps: 504.0` in native manifest keys.

## Fixed strict-type findings

The first audit found the following accepted mutations. The final version now rejects them with exact-type gates and focused tests:

- Status quartet IDs are now exact positive integers and must match the transaction ID. All status, touch, resource, and OTA identity events are checked against explicit integer, boolean, string, and float schemas.
- Timed end and post-status IDs use exact type checks, alongside the existing begin/sample-index checks.
- Native manifest records validate exact key/context types, catalog palette/seed, bounds, hash formats, duplicate JSON keys, contained artifact paths, and RGB565/PNG content before index use.

The initial HOLD is cleared after this re-audit. Root owns the physical install and any subsequent capture.

## Physical work boundary

Root owns COM28 and the mission device. This review did not invoke a physical capture, serial constructor, install, UART command, or hardware access. It read the retained receipt and ran its offline verifier only. For the measurement, require the documented `run_frozen_capture.py` path; this reviewer did not execute a live source-freeze wrapper or qualify a physical timing result.

## Follow-up: native evaluator identity and actual resource quartet

The native executable is built from the approved candidate commit/tree but reports its whole-host-tree `source_dirty` bit as `true` because unrelated repository changes are present. The target package remains clean (`source_dirty=false`), and the scoped firmware-input fingerprint remains the exact approved tree and clean. The final generator accepts either exact-typed native dirty flag only when its commit prefix and full `VISIONS_BUILD:<commit-prefix>:<clean|dirty>:<full-tree>` marker bind to the clean candidate package; it records `native_source_dirty` and `native_build_identity` separately from `firmware_inputs_dirty`. Wrong commit prefix, wrong full tree marker, and non-boolean flag mutations are rejected. The physical package gate still excludes the old `7d9446cf…` baseline and requires exact source `244194ff7912dbb7edfe845def887e81677a584f` / tree `ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b` plus a clean current firmware fingerprint.

The fresh native manifests are:

- `smoke-oracles-002/manifest.json`: one fixed endpoint at App step 504, two commands for compute 0/1 parity, candidate image SHA `a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da`.
- `fixed-oracles-001/manifest.json`: eight fixed endpoints, each at App step 504, sixteen commands for compute 0/1 parity.

Both record `firmware_inputs_dirty=false`, `native_source_dirty=true`, and `VISIONS_BUILD:244194ff7912:dirty:ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b`. The earlier incomplete `smoke-oracles-001` directory remains preserved with its original single PPM artifact; it was not reused.

The first root-owned physical smoke attempt, `smoke-run-001`, stopped at the first status quartet before any configuration command or timed window and records `FAILED_NO_RETRY`. Its raw UART and result hashes are `f17de591e8bb1dec471a5389a3eaf772f6b130ffb023b9a8c5ec0f998f869ab4` and `8c31e71713a70f60c2022419f6d63c9df8ff5c4533beca54de4a6fc0a6aefccf`. The captured candidate resource key is `strip_heap_bytes`, with `[10240, 10240]`; the earlier validator looked for `strip_heap`. The new `RESOURCE_STRIP_HEAP_FIELD` binding validates two exact, nonnegative integers.

Independent post-fix verification decoded the preserved RX bytes and confirmed the fixture events exactly match the UART stream and both fixture source hashes match the capture files. I then loaded the exact clean physical candidate package and ran the full strict/inherited `rig.identity(bundle, package)` gate offline; it passes. The rig author reports the expanded offline suite at 15/15 after this schema fix. No serial instance, COM port, hardware, or capture process was used by this reviewer. Root separately owns the subsequent active smoke run.

## Offline review of `select_runtime.py`

The integration utility parses cleanly and uses the candidate package, retained-install, board/MAC, full source marker and VALID-image gates through the shared rig. It requires a closed strict/native PASS report for the same package/install, writes only to a fresh path under the integration folder, records the prior-analysis hash and UART, sends only status/configuration requests, requires the App step to advance, reports `FAILED_NO_RETRY` on failure, and closes the link in `finally`. It is a standalone integration tool and is not imported by the frozen capture client. Static review and `ast.parse` passed; I did not import or execute it against a serial link. No blocking fix found for the root-owned liveness-only role.

Two low-priority hardening notes for later use: the prior-analysis admission trusts the JSON outcome/package/install fields instead of re-running or independently validating the referenced analysis artifacts, so it should consume a trusted `analyze.py` output; and an exception from `link.close()` can prevent the final receipt save because close is called before the remaining finalization in the same `finally` block. Neither affected the reviewed offline gates, and I made no selector or client-source edits.
