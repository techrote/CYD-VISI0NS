# COM13 · buffered Kinetic 2×2 completed

User-requested 03:35 UTC correction. **Physical hardware**, guarded #40 source `b5271a652c80`, previously read-backed app SHA-256 `3ab5b34fab72af35f02e010a23d7ae218e5309131dc479332b6249047febb4ba`. No reset, flash, LCD clock change, NVS write, or other ports touched. One serial JSON fragment was malformed, and one guard read required a retry; neither lost a benchmark record.

The former reader treated a timed-out partial readline as an entire JSON record, and treated a missing status acknowledgment as proof that the command didn't apply. The corrected runner accumulates bytes until newline, independently verifies the postcondition of each idempotent state change if the reply is missing, and prepares controls in a paused scene. The firmware starts its own fixed-step simulation on `bench 48`, resets to the seed and restores its preceding pause status. After writing Bench, the host sends nothing until the complete sample dump and end record. Bench order 00 → 01 → 11 → 10. Runner fragmentation/self-test passed. Distinguish a recoverable missed reply from a genuine port/identity failure rather than assuming future UART cannot fail.

Same Kinetic preset 0, seed 1447842891, default model, palette 0, x/y=.5, 40 MHz stream/8, cap/HUD/damage off, 30 warmups + 48 one-step-per-present samples per window. Measured state and frame hashes match all four windows (`290b07c676553cb4` / `0faea9f446bc0c8b`), with no input or telemetry drop increments or extraneous host commands during samples.

| Raster parallel | Simulation compute | Interval p50 ms | Interval p95 ms | Simulation p50 ms | Raster p50 ms | Present p50 ms |
|---:|---:|---:|---:|---:|---:|---:|
| 0 | 0 | 128.451 | 137.278 | 92.154 | 13.316 | 34.544 |
| 0 | 1 | 83.096 | 87.473 | 46.981 | 13.315 | 34.536 |
| 1 | 1 | 82.875 | 87.507 | 46.968 | 7.503 | 34.255 |
| 1 | 0 | 127.593 | 136.892 | 92.171 | 7.513 | 34.255 |

Simulation compute accounts for nearly all the frame-time gain in this scene (~35%). Raster parallelism makes raster ~44% cheaper but barely improves completed intervals with this transfer/pacing setup. These are presentation timings and a software frame oracle, not physical glass scanout, touch-to-photon or optical quality.

Verified full prior settings tuple restored, app remains Vault Depths; exact protected NVS digest was unchanged (private digest omitted), and port closed. The animation phase is not restored by a seed reset. Runner and sanitized samples accompany this report. Reuse this buffering and verification pattern in future tests; these timings are complete, not a reason to rerun Kinetic every hour. Do not reflash to fix a host acknowledgement problem.
