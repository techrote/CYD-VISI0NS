# WANDERER side-chasm qualification on new COM28

The [initial intake](intake-and-build-qualification.md) records the donor heads,
independent native witnesses and target builds. Its initial recommendation to
rebase onto244 was a suggested integration route, not a requirement to relabel
the independent8a build. This packet instead preserves that older base plus
the exact steering/side-chasm overlays and a local dual-OTA environment.

**Startup PASS at2026-12-08T19:22:27Z:**
[retained install receipt](install-candidate-002/receipt.json), exact new-board
MACb4:a6:4a:7a:fd:a8, selected/runningApp1 0x190000 VALID, first-frame self-test
PASS(scene allocation,LCD frame,touch-ready,serial-drain). App710928 B SHA
`b3d1c6150de5d8d716b009e31b24fcef4c80c5b12e6b45f55769395fc16fe4f2`,
base`8a5cab55e814993361ba0aa3724746eacaa110a4`, dirty firmware input tree
`3b75333361c2826498520ef2a18dd76845cc1bfa3039df050f2c4a949ace259e`.
The app retains the resident receiver. No support image or table was written.

[Candidate002](new-board-rift-candidate-002/receipt.json) retains the admitted
new-MAC manifest, app, full relevant source-input archive and per-file hashes.
The donor overlay is69d3be9 (008 steering then#55 side-chasms); the environment
is`cyd-serial-ota-wanderer-rift`, appO2/dependenciesO2, native320x240,
CPU240/LCD40 MHz. It is **not** source244 firmware. Root's ordinary source244
uploader should reject its tree; the scoped installer uses the matching
isolated checkout's unchanged admission path.

The [installer](install_reviewed_candidate.py) requires exact source244 App0
VALID and a strict matching HELLO targeting inactiveApp1 before START. It keeps
the same UART connection for first-frame/VALID. The
[return helper](restore_source244.py) requires this qualified App1 identity,
uses the root checkout's separately admitted exactA6 package, and captures
first-frame/VALID on App0. Both tools are offline plan checks without physical
flags; root owns all hardware. See the canonical live state before invoking.

Candidate001 is retained as a [superseded offline package](new-board-rift-candidate-001/SUPERSEDED.md):
its manifest/image were correct but a copied README still had the old board's
command. Candidate002 fixes that operator defect before physical use.

The [retained kernel witness](native-rift-witness-001/receipt.json) was copied
and rerun on the host:64 seeds, six mouths each, all3496–4191new passable cells
connected, river core unchanged, six controlled branch entries with held
heading versus stopped stock. It uses an exposed host probe generated from
the donor source; it is not a whole-app oracle, physical test or FPS evidence.

Current work: bounded ordinary travel/serial steering and timing, then return
to A6 App0. Startup does not qualify physical touch, owner visual acceptance,
exploration cadence, all routes or long endurance. The new board's source244
baseline remains a separate image/workload result.
