# Functional smoke helper revision 002

This revision preserves `functional-smoke-001` unchanged. It makes one narrow
control-flow fix: the capture process exits zero only after a full
`FUNCTIONAL_SMOKE_PASS_RETURNED_TO_A6`, successful `b` rollback, matching raw
UART audit, successful port close, unchanged frozen inputs, and successful
post-run source/package validation. Any missing check or recorded final audit,
close, line-state, freeze, package, or rollback failure yields a nonzero exit.

The save-state regression reads the actual closed `trial-b-001` and
`trial-rts-001` UART captures. Both contain the ordered Preferences/NVS
`save0 NOT_FOUND` and `save1 NOT_FOUND` diagnostics before `LAB_READY`. The
existing fail-closed rule remains: missing, reordered, or contradicted
diagnostics prevent game input.

From the repository root, the offline admission and regression commands are:

```powershell
python -B experiments/voxel-worlds-003/research/cyd-wander-labbridge-20261208-001/functional-smoke-002/wander_functional_smoke.py plan
python -B experiments/voxel-worlds-003/research/cyd-wander-labbridge-20261208-001/functional-smoke-002/test_wander_functional_smoke.py
```

These commands do not open COM28. `offline-plan-002.json` and
`offline-tests-002.log` bind the new helper hash. The physical capture is not
run by this revision or agent; root remains the sole COM28 owner. The evidence
scope remains pending first-frame startup and return only, with no gameplay,
FPS, physical-touch, or visual-presentation qualification.
