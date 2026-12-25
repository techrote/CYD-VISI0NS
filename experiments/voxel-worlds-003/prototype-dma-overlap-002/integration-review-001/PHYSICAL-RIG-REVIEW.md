# Physical DMA ABBA rig review

Outcome: **PASS after correcting the raw temporal-order check.** This is a
source review and offline validator result, not a physical performance result.

The first audit accepted reversed raw cohort order because it compared only
request-ID sets. The saved cohort plan already enforced ABBA, but that did not
independently prove that raw UART completion order retained that plan. The
negative reproduction is preserved in [the original finding](rig-order-review-001.log).
The original [seven-test run](rig-tests-001.log) remains unchanged.

The corrected `analyze_dma.audit()` requires raw completed-cohort insertion
order to equal saved request-ID order. A new offline test reverses all raw
cohorts and swaps only the first pair while preserving every body and ID;
both mutations now reject. All **eight offline test groups pass** in the
[fresh validation log](../../evidence/dma-prepare-physical-001/tool-validation-002.log).
The rig owner was notified that the correction is frozen and available for
independent review. No firmware input, port or board operation was changed.

Other reviewed gates are consistent with their documented scope:

- Six configured blocks execute off/on/on/off: 24 cohorts and 2,304 measured
  samples. Mode remains a grouping key when repetitions are pooled.
- Package bytes, image hash and retained install receipt bind the image.
  Live MAC, board, clocks, complete source/tree identity, dirty state and
  selected/running VALID slot are checked. There is no live binary-SHA query;
  the package/install evidence supplies that binding.
- Native manifests bind to the package. Raw RGB565 and PNG files are rehashed,
  final 126-step frame/state oracles are checked, and repeats/modes must agree.
- Begin/sample metadata bind scene, palette, controls, strip size, workers,
  warmup, fixed-step settings, mode, request order, area and counters. Disabled
  preparation must report zero preparation duration.
- The raw parser rejects nested, extra or unfinished cohorts, UART noise,
  transmit lines, errors, body mismatches, missing cases and dropped telemetry.
- Failures close the link without sending restoration commands into an
  uncertain benchmark state. Successful restoration occurs after completion.
- Statistics use actual captured intervals; overlapped phase durations are not
  added together to manufacture a frame-time saving.

Panel scanout, optical cadence, touch responsiveness and endurance remain
outside this offline review. Subsequent live captures need their own retained
raw evidence and successful independent audit.
