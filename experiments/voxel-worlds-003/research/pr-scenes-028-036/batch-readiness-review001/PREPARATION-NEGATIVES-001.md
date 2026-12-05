# Batch comparison preparation negatives

This note records two host-side preparation failures on the exact batch candidate. It is an evidence index, not a physical performance result. The failed receipts and raw outputs remain preserved at their original paths.

## Candidate identity

- Firmware source commit: `244194ff7912dbb7edfe845def887e81677a584f`
- Firmware input tree: `ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b`
- App-only image: `a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da`
- Native evaluator identity: `VISIONS_BUILD:244194ff7912:dirty:ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b`
- The native evaluator reported `source_dirty=true` because its host build saw unrelated worktree artifacts. The target package and current firmware-input fingerprint remained clean. The native full source commit/tree marker matched the package exactly; the native flag is now retained separately as `native_source_dirty`.

## Negative 1: native oracle admission

The first offline smoke-oracle attempt was rejected before hardware access. The generator incorrectly required the native executable to report the target package's `clean` flag. The executable reported the exact candidate commit and full tree with the legitimate host-side `dirty` flag. The negative receipt is [`native-smoke-preparation-001.json`](../../../evidence/pr-scenes-batch-integration001/native-smoke-preparation-001.json), SHA256 `501801b196019046bc7f518973a618af42fa7da8e3b4e070777273595fff6164`.

The incomplete `smoke-oracles-001` output was preserved. Its single partial PPM is SHA256 `67f2157648ae16793248533338c2aae9d75b7078f1f9e2a73ee6a807c868aa65`. It is not the smoke oracle manifest. After correcting the native identity gate, a fresh one-endpoint fixed smoke manifest was generated at [`smoke-oracles-002/manifest.json`](../../../evidence/pr-scenes-batch-comparison001/smoke-oracles-002/manifest.json), SHA256 `f184a2a74fea6655e8053ad271cd5107aae24f95bec2d3ddf1b2c1412a52cd7a`. The eight representative fixed references are in [`fixed-oracles-001/manifest.json`](../../../evidence/pr-scenes-batch-comparison001/fixed-oracles-001/manifest.json), SHA256 `928a3a51ce844ab141f989a54f8e32f57f5ca1fe18a79662dbd06259d17d13d5`. Both manifests record `firmware_inputs_dirty=false`, `native_source_dirty=true`, and the exact full candidate marker.

## Negative 2: first-status schema admission

The first root-owned smoke admission issued one `status` request (`@70000 status`) and received the four status events. Host validation then stopped before configuration or any timed command because it expected `resource_status.strip_heap`; this candidate reports `resource_status.strip_heap_bytes=[10240,10240]`. The preserved result is [`smoke-run-001/results.json`](../../../evidence/pr-scenes-batch-comparison001/smoke-run-001/results.json), with outcome `FAILED_NO_RETRY`, one transaction, and zero cohorts. Its UART log is [`smoke-run-001/uart.jsonl`](../../../evidence/pr-scenes-batch-comparison001/smoke-run-001/uart.jsonl).

Hashes:

- Results: `8c31e71713a70f60c2022419f6d63c9df8ff5c4533beca54de4a6fc0a6aefccf`
- UART: `f17de591e8bb1dec471a5389a3eaf772f6b130ffb023b9a8c5ec0f998f869ab4`

The failed UART remains unmodified. Its initial identity fields report the exact candidate source/tree, clean target marker, expected board/MAC, and resource/status context. The strict host validator was corrected to require the candidate's exact `strip_heap_bytes` list and exact integer element types. The decoded four-event fixture is [`candidate-status-quartet-001.json`](../../../evidence/pr-scenes-batch-comparison001/fixtures/candidate-status-quartet-001.json), SHA256 `deced6b67f9c265d38a3b5684eec1cfda946426bcc5909e95e9f72ee6c1d5dca`. Its events byte-match the preserved UART response; their values pass the full identity gate against the exact clean candidate package offline.

## Disposition

Both failures were host-side contract mismatches; no firmware defect was identified. The first status attempt formed no cohort, sent no benchmark command, and was not retried. Root reports that COM28 was closed after the failed admission. No timed candidate result is established by either negative. The native and status fixes passed independent offline review; the host suite now passes 15/15, including the real candidate status quartet and typed native clean/dirty mutations. No firmware source was changed for either fix.
