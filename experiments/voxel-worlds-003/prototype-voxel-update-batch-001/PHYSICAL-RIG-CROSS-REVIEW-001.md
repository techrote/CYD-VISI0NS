# Independent DMA ABBA rig cross-review

**PASS, source/offline validation only.** No port was opened and no running
physical capture was parsed. The independent [eight-group rerun](evidence/physical-rig-independent-tests-001.log)
passes. Reviewed source hashes are retained in
[the review inventory](evidence/physical-rig-reviewed-inputs-001.json).

The raw-order correction is sound: the UART parser inserts completed cohorts
in wire order, and `analyze_dma.audit()` now requires that order to equal the
saved ordered request IDs. Saved cases independently match the fixed ABBA
plan. Reversing raw cohorts or swapping the first pair while preserving all
bodies and IDs rejects; request-ID set equality alone no longer suffices.

The source/image/slot gates match the report's stated evidence boundary:

- The package firmware's byte count and SHA256 match its app-only manifest.
  The retained-session installation receipt requires that same image, full
  source commit/tree/dirty state, first-frame self-test PASS and final status.
- Initial, configured and final live status require the mission MAC/board,
  clocks, no PSRAM, native dimensions, full OTA source identity, normal VALID
  state and selected/running slot equality. Raw RX must contain those exact
  saved status dictionaries. Mode is explicitly boolean in configured status
  and `bench_begin`; mode remains a grouping key.
- Every saved timed begin/sample/end matches raw UART. The parser rejects
  timed TX/noise/errors, nested, duplicate, extra and unfinished windows.
  Case metadata, 96 samples, 30 warmups, one fixed step, pixel/submission
  counts, request/sample order and unchanged telemetry-loss counters are checked.
- The package-bound native manifest's PNG/RGB565 bytes are rehashed. Each
  cohort's final software frame/state hashes must match the exact 126-step
  host oracle and all same-scene modes/transports/repeats agree.

The live protocol does **not** return the installed binary SHA. Binary binding
therefore depends on the verified package and trusted retained installation
receipt; live queries bind source metadata and VALID slot. This does not prove
LCD GRAM, every intermediate frame, optical refresh, touch response or sustained
stability. Timings remain UART/render/transfer evidence; overlapping phases
must not be summed as independent elapsed savings. These limits are stated by
the rig/report and should remain in any published findings.

Documentation nit only: the rig README still names seven offline groups and
`tool-validation-001.log`; the corrected order test brings current coverage to
eight groups in `tool-validation-002.log`. The rig owner has been notified.
