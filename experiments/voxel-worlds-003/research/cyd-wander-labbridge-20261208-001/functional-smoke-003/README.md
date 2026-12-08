# Functional smoke helper revision 003

Revision 003 preserves `functional-smoke-002` and both of its physical runs as
historical evidence. Its narrow fix keeps the startup save diagnostics as text
after `save_not_found_gate()` decodes the UART bytes once. The receipt builder
consumes those `str` values directly; it no longer calls `.decode()` on them.
Session JSON serialization now rejects unsupported values instead of coercing
them with `default=str`.

## Closed run-002 regression fixture

The regression replays the actual, closed
`../functional-smoke-002/physical-run-002/uart.jsonl` through the production
`TeeAuditPort.readline()` shape and then through the same startup save-gate
receipt builder used by capture. Fixture SHA-256 is
`2a87497317176fa234fd8f149f99e7fb388a32dcf8706bece681abc930848c33`.
Its paired `session.json` SHA-256 is
`5fd880d0298fbab24e3850ab86d3d5f26d78cb34b29ceffef4e157fab876266e`.
Run 002 stopped after COMMIT with the `str.decode` type error, issued no game
keys, and returned A6 App0 VALID. The raw capture and session remain untouched.

The earlier run-001 launch also showed that Windows CP1252 stdout can fail when
printing a replacement character decoded from UART. Use Python UTF-8 mode for
the plan, tests, and any later root-owned physical launch:

```powershell
python -X utf8 -B experiments/voxel-worlds-003/research/cyd-wander-labbridge-20261208-001/functional-smoke-003/wander_functional_smoke.py plan
python -X utf8 -B experiments/voxel-worlds-003/research/cyd-wander-labbridge-20261208-001/functional-smoke-003/test_wander_functional_smoke.py
```

The plan command is offline: it validates the pinned source/package, historical
rollback receipt and closed run-002 fixture; it does not import pyserial or open
a port. The physical command, if root elects to run it after review, is:

```powershell
python -X utf8 -B experiments/voxel-worlds-003/research/cyd-wander-labbridge-20261208-001/functional-smoke-003/wander_functional_smoke.py capture --physical --port COM28 --expected-mac b4:a6:4a:7a:fd:a8 --owner-confirmation ROOT_SOLE_COM28_OWNER_B4A64A7AFDA8_ONE_SESSION_LABBRIDGE_SMOKE --evidence-dir experiments/voxel-worlds-003/research/cyd-wander-labbridge-20261208-001/functional-smoke-003/physical-run-003
```

That invocation is documented for exact review and has not been run here. Root
remains the sole hardware owner. The qualification scope remains the bounded
software-input smoke and verified return to A6; it does not establish physical
touch behavior, route completeness, FPS, optical presentation, or visual
correctness.

`offline-plan-003.json`, `offline-tests-003.log`, and `revision-003.sha256`
bind the helper, actual-run regression fixture, and test record. The offline
suite currently passes all 9 tests, including actual run-002 UART replay,
wrong-type boundary rejection, failed-final-audit exit status, and rollback
gating.
