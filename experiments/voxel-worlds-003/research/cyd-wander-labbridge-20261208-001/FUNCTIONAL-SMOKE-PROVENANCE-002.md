# Functional-smoke helper provenance check

Read-only identity check; no source, plan, frozen functional-smoke input, or
hardware state was changed.

| File | Bytes | SHA-256 |
| --- | ---: | --- |
| `functional-smoke-001/wander_functional_smoke.py` | 35,603 | `5d60035a401a90318204ccd1fb0374bc3493d9f90e80192a0ce2dae0faec82de` |
| `functional-smoke-001/offline-plan-001.json` | 4,786 | `f5c445e2d1c94952c7f033fa4e47f724240df6eaa5b38cace534bf34c340908c` |

The `helper_sha256` pinned in plan 001 exactly matches the current helper file.
Repository search found no occurrence of `63a88486db1d37e77e24c393d0d691e71147c9149787526e3f7a2d7612cf19f9` and
only one helper and one plan 001 in this packet. That value came from an earlier
subagent ready message and was an unexecuted review pin, not the frozen helper
identity. Plan 001 remains the matching offline plan; no plan 002 was created.

This check establishes file identity only. It is not a gameplay qualification
or physical run result. The parent authorized review of the matching helper and
plan pair separately.
