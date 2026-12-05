# Formatter proof correction: signed zero

The original D37 [capacity001](telemetry-capacity-001.json) used positive unit
controls as its longest float representation. App's `std::clamp` can retain
negative zero accepted by the command parser. `%.5f` can therefore emit
`-0.00000`, one byte longer than `1.00000`; each status has two controls.

The corrected [capacity002](telemetry-capacity-002.json) is **1,472 bytes/status
and3,292 bytes/trace finish+status**, against1,535 and3,401 admission limits.
The complete finish margin is109 bytes. The [regression](capacity-signed-zero-tests-001.log)
covers negative zero, endpoints, rounded fractions and precision changes.
The prior1,470/3,290 receipt is preserved, not overwritten.

This changes an offline Python proof/test only. No firmware input, formatter,
buffer, ABI, scene, source-tree501, image or physical result changes. All
controlled measurements use positive(.5,.5); actual captured rows and native
bindings remain unchanged. Historical receipts apply to their named proof
revision rather than this corrected full-domain bound.

The separate admission prototype also caught a wire-length trap: parsing
`0.130000`/`0.870000` then serializing JSON shortens each token. Capacity must
measure emitted formatting before numeric parsing. Its corrected bounds004
retains trailing zeros and signed zero; it is still a separate uninstalled
prototype, not a result for the running renderer.
