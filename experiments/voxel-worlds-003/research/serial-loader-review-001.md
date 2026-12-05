# Resident serial loader review and physical qualification - 2026-12-04

## Result

**PASS. Candidate 006 is installed and running on COM28.** All seven physical cases passed. Both OTA slots now contain the normal image; the running app at `0x190000` is selected and VALID (2). No further BOOT/RESET was required after the one-time migration. Other ports were not opened.

Use the [current operator guide](../serial-ota-prototype/QUALIFICATION.md). The original prototype README and older packages retain checkpoint history.

## Defects corrected

- The real C++ receiver retained END after entering Verified, causing the following COMMIT/ABORT to reparse END and fail sequence validation. It now consumes the frame before returning. Verified polling also returned after each byte; it now reports Verified only on transition.
- LCD initialization failure now rejects pending OTA before returning. Rejection drains queued telemetry before rebooting.
- The resident uploader now requires exactly one typed app-only image and rejects full-system bundles. Deliberate fault images require a separate override and cannot be migration apps.
- Migration validates the existing table against the known original/dual layouts and preserved NVS/otadata/SPIFFS ranges. Legacy clean single-slot packages retain their original installer behavior.
- The installer uses pinned esptool 4.11.0 and no-reset entry. It stages exact images, checks MAC/flash size, reads and hashes a private full backup, requires an exact migration token, then rechecks backup/MAC/staged images before writing.
- Physical testing caught Arduino startup auto-confirming images before setup. A strong experimental C `verifyRollbackLater()` override now returns true, deferring validation to allocation, touch, serial and first displayed frame checks. ELF/linkage tests prove it replaces the weak default.
- Physical UART timing exposed `read(128)` waiting 200 ms on every 25-byte ACK. `read(1)` now feeds the existing decoder without that timeout. Firmware was rebuilt to bind the updated tooling to its source fingerprint.

The inspected pinned Arduino `esp32-hal-misc.c` weak fallback returns false, and `initArduino()` confirms pending images unless this hook defers verification. That file SHA-256 is `d6374832d4e7d987e8c9eb71aa36f12e6f03a5d16c298a139a6b222a108788d1`.

## Final provenance and budgets

- Branch `lab/voxel-worlds-001`, commit `1671aa12eabf3c48362a38bd02579a01575ad5e7`, with uncommitted inputs preserved in the source archive.
- Firmware-input SHA-256: `9ad0b629c1133a9b873903848a2f507fd5c47ea024f2ee27f90391f9e86e7a37`.
- [Normal candidate 006](../serial-ota-prototype/candidate-system-image-006/README.md): 563,568-byte app, SHA-256 `0e7e6710d6a9580be67f0527a30bdd74088bf316ded208035dd27a1751ff621d`.
- [Deliberate rejection candidate 003](../serial-ota-prototype/candidate-rollback-reject-003/README.md): 563,248-byte app, SHA-256 `374eee86c1e39363ba3ed05450e2f0505c22951ca9bdd446a66546b170d57b31`.
- [Frozen source archive and per-file hashes](../evidence/serial-loader-review-001/source-inputs-qualified.json) preserve 117 implementation/test/tool files in `source-inputs-qualified.zip`.
- Initial ROM migration used candidate 004. Later corrections used resident OTA. Older checkpoints remain preserved and marked historical.

All builds use the configured **O2**, classic ESP32 at 240 MHz, DIO 40 MHz flash and 40 MHz LCD. No overclocking or S3 SIMD.

| Environment | Static RAM | Reported code | App slot |
|---|---:|---:|---:|
| Initial matched default cyd | 40,732 B | 554,845 B | 3,145,728 B |
| Final normal serial updater | 42,228 B | 563,201 B | 1,572,864 B |
| Final deliberate rejection build | 42,228 B | 562,881 B | 1,572,864 B |

The normal updater adds 1,496 bytes static RAM and 8,356 bytes reported code. Runtime OTA allocations are additional. The normal image leaves over 1 MB free in each OTA slot.

## Host and build evidence

21 installer, 16 uploader, 12 protocol model, one partition-layout and one source-fingerprint tests passed. The actual production C++ receiver passes END/COMMIT/ABORT, fragmentation and timeout cases with assertions active under NDEBUG. A temporary pre-fix copy fails specifically at END-to-COMMIT; the live source was never reverted for that check. Its ESP/hash doubles test control flow, not physical flash or mbedTLS itself.

Two rollback-hook linkage/startup regressions and three mixed-UART/bootstrap regressions passed. All three initial target builds passed; normal/fault builds passed again after both later corrections. Independent review verified live source/package gates, fault-image isolation, C linkage and final raw physical evidence.

[Initial host log](../evidence/serial-loader-review-001/host-tests.txt), [final regressions](../evidence/serial-loader-review-001/host-final-regressions.txt), [initial build](../evidence/serial-loader-review-001/target-build.txt), [final build](../evidence/serial-loader-review-001/target-build-deferred-confirmation.txt), [strong hook symbol](../evidence/serial-loader-review-001/rollback-hook-symbols.txt).

## Physical results

Mission hardware: COM28, ESP32-D0WD-V3 revision 3.1, MAC `b8:bb:11:82:b2:24`, 4 MiB flash. The original app reported clean source `fc94a4bf5f50`, ready, with touch initialized. Its raw status is retained.

The complete original flash backup is exactly 4,194,304 bytes, SHA-256 `f034ba0615f24072ea892f6d7eb76b15ff7c264c7dabb6d1602da5607ed1c1b4`, stored outside Git in the user's local AppData backup directory. All four installed images passed esptool verification. Separate bootloader/table readbacks matched package SHA-256s. NVS and SPIFFS ranges were preserved.

[Installation receipt](../evidence/serial-loader-review-001/migration-receipt.json), [system readbacks](../evidence/serial-loader-review-001/installed-system-readback.json), [full qualification receipt](../evidence/serial-loader-review-001/physical-full-003/receipt.json), [UART analysis](../evidence/serial-loader-review-001/physical-full-003-summary.json).

| Case | Result | Elapsed |
|---|---|---:|
| Identity/source/slot preflight | PASS | 0.841 s |
| Bad CRC rejected; selection preserved | PASS | 1.951 s |
| Interrupted transfer timeout; rendering resumes | PASS | 11.926 s |
| Complete image verified then ABORT | PASS | 58.975 s |
| Normal COMMIT, software reboot, first-frame self-test, VALID | PASS | 60.871 s |
| Deliberate rejection and automatic rollback to VALID app | PASS | 61.411 s |
| Final normal COMMIT in opposite direction, self-test, VALID | PASS | 60.955 s |

DATA chunk spacing was approximately 101-102 ms after the host fix, versus 311.092 ms in the retained partial pre-fix run: about 3.06 times the chunk throughput. The old run stopped after 255 DATA frames and is not a completed-image timing comparison. Update cycles above include transfer, verification, reboot and status checks at 115,200 baud. Rendering pauses during upload.

The final live probe reported ready, touch initialized, HUD off, not paused, and advancing steps (4300, 4364, 4432). All three snapshots had 132,788 bytes free internal heap and an 86,004-byte largest block. This is short post-update recovery evidence, not long-term endurance. [Raw probe](../evidence/serial-loader-review-001/final-live.raw), [machine snapshots](../evidence/serial-loader-review-001/final-live.json).

The pinned Arduino seed uses sequence 1 with UNDEFINED state. Bootstrap/noncommit checks admit that state only while preserving it exactly; committed OTAs must become VALID after first-frame checks. ESP-IDF selects new OTA images as NEW when rollback is enabled; see the [pinned implementation](https://github.com/espressif/esp-idf/blob/v4.4.7/components/app_update/esp_ota_ops.c).

## Negative evidence and limits

- physical-full-001 was deliberately stopped during inactive-slot staging to fix measured host ACK latency. No COMMIT occurred; receiver recovered.
- physical-full-002 transferred, selected and rebooted successfully, but failed the strict self-test evidence gate because Arduino confirmed too early. This produced the deferred-confirmation fix.
- physical-full-003 passed the unchanged strict confirmation and rollback gates. Independent replay verified every raw log hash and self-test order: pass, deliberate rejection, pass.
- Initial migration has no preserved previous application slot; its private backup remains the recovery route. Later OTA rejection/rollback was physically exercised.
- Power-cut/cable-pull during erase, original ROM backup restoration, and unconfirmed-crash rollback were not exercised. The negative image invokes ESP-IDF rejection/rollback after its first displayed frame.
- This updates compiled whole applications. It does not dynamically link individual native functions or interpret shader bytecode.
