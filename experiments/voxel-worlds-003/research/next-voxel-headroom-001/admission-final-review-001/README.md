# Final async-admission review addendum

**PASS for isolated source, host models, retained target compile and corrected
offline format bounds. Physical admission remains pending.** This extends the
[independent peer review](../admission-peer-review-001/README.md), which retains
its original finding rather than being rewritten after the fix.

The final [specimen guide](../../../prototype-async-admission-001/README.md)
and qualification-check-003 explicitly preserve the old 1,115-byte bound and
its eight-byte float round-trip omission. They also include two bytes for
possible signed-zero controls. The final conservative event lengths including
LF are **708 / 268 / 1,125 bytes**, below the 1,535 usable formatter characters.
I independently inspected the corrected emitted-token calculation and reran
it against Host007 into [bounds-rerun-001.json](bounds-rerun-001.json). It is
identical to bounds004, including the `%.6f` trailing-zero and `-0.000000`
regressions and malformed/duplicate-field rejections. This changes offline
proof only, not compiled firmware or prior model binaries.

My final source read confirms the portable controller still has one cleanup
path: drain before releasing the Scene, allocate back first, stop/join the
active Engine, capture final counters before destruction, free only after
ownership is quiescent, and restore a deliberately fresh frame 0 with explicit
view refresh. Stop failure retains Engine/back and quarantines the arena.
No display/input/OTA service can borrow Scene memory inside that transaction.
The target-only normal VALID, first-frame and healthy-idle admission gates
remain distinct from the non-OTA host model.

The peer's independently hash-verified and rerun Host007 evidence supplies
67 full native restore frames and 11 failure branches. Its retained target
and resource dependency audit is unchanged. Host007's older bounds-helper
hash is not relabeled current: qualification-check-003 records that single
offline helper difference, while unchanged compiled inputs retain their
original scope. The operator guide accurately labels all allocation,
retirement/reclamation and no-display/no-FPS limits.

No source, receipt, port, shadow build or shared environment was modified by
this addendum. Root must perform integrated clean-source/package/self-test/
VALID checks and collect real admission/resource/restore evidence before
claiming the new actor fits or works on the CYD.
