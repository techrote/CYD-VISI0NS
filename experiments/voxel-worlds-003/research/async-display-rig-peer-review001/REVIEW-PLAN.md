# Finite asynchronous display rig review plan

**Review preparation only. No physical result or rig PASS is asserted here.**
Root alone integrates, installs and owns COM28. This review changes only its
own research directory and never sends serial traffic. The authoritative
finite command contract is the frozen
[wrapper overlay](../../prototype-async-display-integration-001/DESIGN.md)
and its `main-adapter.inc`/controller, plus root's eventual applied source.

The independent audit will check:

- Clean package, actual image/full 65-character tree suffix, retained successful
  install/first frame and selected=running normal VALID slot. Every pre/post
  status must bind MAC, source, actual image and required native clock/mode.
- Raw-bound initial/configured summaries and actual request-ID/command ordering.
  No UART TX inside begin/resource/quiet rendering/sample dump/end/status closure;
  no command after uncertain or negative closure. No recovery/retry/reset.
- First safety transaction COUNT1/N1; only then the explicitly documented
  same-image/settings prior-PASS gates for COUNT8 and COUNT96. Prior settings
  must derive from audited raw, not trusted saved summaries.
- Exactly nine ordered success resource phases and COUNT ordered sample rows
  after restore, followed by one end and its four correlated status records.
  Preserve closed negative observations and partial phases without fake samples.
- Zero warmup, source-labelled current-M/Amber002 kernel, fixed copied controls,
  correct private seed/preset/palette/horizon, private serial raster/16 rows/
  prepare-on/native 320x240/40 MHz output, and unchanged saved App controls.
- Sample i displays sequence/revision i and frame i*N, prepares i+1 and (i+1)*N;
  generated/transmitted pixels and submissions match full frames. Final COUNT*N
  front is unshown. End counts equal COUNT jobs and COUNT*N contexts.
- Joined stop, no quarantine, successful scalar/frame-0 restoration, readiness,
  heap/largest/remaining-stack observations, zero sync/input/telemetry losses.
  Finite sparse memory snapshots do not prove RTOS reclamation or endurance.
- First display interval is zero and excluded from interval statistics; owner
  cycle and final-wait interval remain separate, and overlapping phases are not
  summed or labelled projection CPU time. No cross-kernel/D37 speedup or physical
  pixel parity claim. Report actual sample counts and cold/zero-warmup scope.
- Independent offline tests, raw mutation rejection and source/package plan
  validation. Retain a separate provenance receipt and confirm the frozen rig's
  inputs remain unchanged by the review.
