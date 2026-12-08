# Bounded WANDER functional smoke

## Purpose

This is a root-run, single-session software-input smoke for the frozen
WANDER labbridge package. It reuses the original TempWANDER adapter and all
its guards; it does not build or edit the WANDER source. Package admission,
the source tree, firmware-input fingerprint and package hashes are checked
before any COM open. The physical path requires a fresh live A6 App0 status
and matching inactive-App1 HELLO, sends the already-authorized package-specific
software COMMIT, keeps the same AuditPort open through gameplay, and finishes
with the lab-only serial **b** rollback.

The root evidence package is
experiments/voxel-worlds-003/research/cyd-wander-labbridge-20261208-001/package/CYD-WANDER-LABBRIDGE-d485ece6d0f9.zip
(SHA-256
b097e71334616b286b76ee65664813a01b61c620629316a98a3bfc03fc59ff01).
Its checked source is
C:\Users\_\AppData\Local\Temp\cyd-wander-review-e376edd06ef5416a61dbdeb195a496d0c8812784,
commit d485ece6d0f942a752d712ecd4e0cf71bb5cd8ce, tree
50f10c50898569dca4d2c6a7ac63dcdccf126f99bb9744584a9438968819be77,
firmware-input fingerprint
7d04d1b12a5f9d7e7c20986e43f1624e220e779602feb7c3e66bc3f379d8ac25.
The app image is 517,904 bytes, SHA-256
e2d5cc0e370d939a4efab598c142299080282b870c2dfe2b911e8114afef9d41.

The target is the new board MAC **b4:a6:4a:7a:fd:a8**, App1 at **0x190000**.
The package is application-only. It retains the qualified A6 resident in App0
at 0x10000; the adapter requires that resident source244 App0 is VALID and
checks its embedded image digest before upload. The image reports
LAB_READY only while App1 is PENDING_VERIFY and after checking the first
rendered frame, touch readiness, resident App0 and the live partition-table
digest. Its table digest is derived from the build table plus erased padding;
it is explicitly not a host flash readback.

## Save-state safety gate

The serial status does not include a current-screen or hasSave field. This
helper does not guess from coordinates or assume that the previously empty
game area remains empty. It tees, without changing, the adapter's
readline() calls and requires the new WANDER boot itself to emit both
save0 NOT_FOUND and save1 NOT_FOUND before LAB_READY. It also refuses any
save event before LAB_READY. A fresh software status must then report region
zero, no beacons, surveys or relics, incomplete progress, and the source-defined
camp coordinate. If any of those observations is absent or differs, it sends
no game key and uses **b** to return to App0.

Once those two slots are proven absent on this boot, the bounded entry sequence
uses **c** three times. The pinned game source maps those inputs to Title →
New Journey dialogue → Help → Explore when no valid journey exists. The key
maps to Continue when a save exists, so it is never the destructive New
Journey confirmation path. The helper still requires the two explicit
NOT_FOUND diagnostics and fresh zero-progress status before sending it.

No erase, factory reset, partition write, RTS pulse or physical touch is part
of this smoke. Normal game NVS autosave is allowed after New Journey and the
menu. If no successful save acknowledgement was captured, the helper sends
one explicit **s** and requires an ok:true acknowledgement. The previous
qualified A6 App0 and partition table are retained.

## Bounded command sequence

After LAB_READY and the fresh-save gate, the helper sends these one-byte
commands over the same still-open UART:

| Input | Bounded check |
| --- | --- |
| c, c, c | Fresh Title, dialogue/help flow, then Explore according to the pinned Game::key path |
| w | Walk forward for 2 seconds; check frame and position advancement |
| r | Reverse direction for 2 seconds; check frame and position advancement |
| w | Stop; check frames continue while position stays fixed for 400 ms |
| m, m | Exercise the source-defined Explore/Pause/Explore menu toggle |
| j, t | Send Journal then Atlas open controls; serial exposes no Back input, so no round-trip is claimed |
| s | Sent once only if no successful ordinary save acknowledgement was already observed |
| b | Return to A6 App0 with the existing labbridge rollback guard |

The WANDER status command **?** brackets the timed inputs. The helper checks
ready/touch-ready status, advancing frame counter, software position changes,
at least 32 KiB free heap, and zero input drops. It records every exact
no-host-TX interval and replays those bounds against the raw UART TX timestamps.
The adapter and package files, source archive references and helper inputs are
hashed before COM open and checked again after close. DTR and RTS stay false.

## Offline plan and root-owned invocation

From C:\cyd-diviner\CYD-VISI0NS-voxel-worlds-001:

    python -B experiments/voxel-worlds-003/research/cyd-wander-labbridge-20261208-001/functional-smoke-001/wander_functional_smoke.py plan

The plan admits the package against the clean TempWANDER tree and fingerprints,
checks the retained RTS rollback receipt as historical context, and verifies
that pyserial was not imported. It does not open COM28. The current A6 state
must still pass the live status and HELLO checks when capture begins; historical
receipts never replace those gates.

Only root owns COM28. The physical invocation is:

    python -B experiments/voxel-worlds-003/research/cyd-wander-labbridge-20261208-001/functional-smoke-001/wander_functional_smoke.py capture --physical --port COM28 --expected-mac b4:a6:4a:7a:fd:a8 --owner-confirmation ROOT_SOLE_COM28_OWNER_B4A64A7AFDA8_ONE_SESSION_LABBRIDGE_SMOKE --evidence-dir experiments/voxel-worlds-003/research/cyd-wander-labbridge-20261208-001/functional-smoke-001/physical-run-001

The evidence directory must not already exist. This agent did not execute the
physical command.

## Limits

- The WANDER serial status has no screen field. The command sequence is bound to
  the source-defined controls and live software status, not to a visual
  inspection or a claim that a screen rendered correctly.
- Game status has no request IDs, so each query is associated only by
  single-owner wire order.
- Position and frame changes show software progression only. They do not prove
  route completeness, exploration correctness, panel scanout, optical FPS or
  physical touch.
- Zero input drops and touch-ready status are software diagnostics. They do
  not prove physical-contact latency or exclude all external physical input.
- The fresh-save diagnostics prove both slots absent only on this boot. If a
  later run finds either slot present or cannot capture the diagnostics, it
  must stop before game input and return to App0.
- App1 remains PENDING_VERIFY during the audition and has no confirmation
  path. The planned exit is the lab-only **b** rollback followed by a fresh
  App0 VALID status check.
