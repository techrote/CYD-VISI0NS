# WANDER source and return-receipt traceability review

Review scope: read-only verification of `source-preservation-002.json` and the
closed `trial-b-001` and `trial-rts-001` return trials. No hardware was opened
for this review. No original archive, receipt, raw UART log, checksum file,
artifact index, package, or source input was changed.

## Source preservation

**PASS.** The preservation addendum's archive hashes match the retained bytes:

| Artifact | Bytes | SHA-256 |
| --- | ---: | --- |
| `source-preservation-002.json` | 2,792 | `5675fb98bd5c13e3f7487833daa4ee8a1e135e8d0cbf9bf461cf6250849e82ba` |
| `raw-build-inputs.zip` | 73,243 | `f6fe7970c495881e591a5385695c9d2897922b7258acb8f16b890d008d80d261` |
| `source-history.bundle` | 427,920 | `ed144a7c666d55156858b95997be3735a1d3f322587ecdabfdc3fda9c322439e` |
| `clean-source-archive.zip` | 440,744 | `0d4a0b30f43ad354075666cc07926f2f86a25618b55e8ccf371c665329d0fe7a` |

The raw input archive has 33 files. Every archived file hash matches both the
33-entry `firmware-input-manifest.json` and the input map retained in
`firmware-build-receipt.json`; both maps carry fingerprint
`7d04d1b12a5f9d7e7c20986e43f1624e220e779602feb7c3e66bc3f379d8ac25`.
Comparison against `clean-source-archive.zip` finds exactly the seven paths
listed in the addendum. Each pair becomes byte-equal after newline
normalization, and no other input differs. The source checkout is clean at
`d485ece6d0f942a752d712ecd4e0cf71bb5cd8ce`; `git bundle verify` confirms the
bundle is complete and has that commit at `HEAD`.

## Closed return trials

**Both retained sessions are internally consistent with their raw UART logs.**
Each records target MAC `b4:a6:4a:7a:fd:a8`, board `ESP32-2432S028R`, the same
WANDER package (`b097e71334616b286b76ee65664813a01b61c620629316a98a3bfc03fc59ff01`),
application image SHA-256
`e2d5cc0e370d939a4efab598c142299080282b870c2dfe2b911e8114afef9d41`, source
commit/tree and input fingerprint above, and DTR/RTS false at close. Preflight
and HELLO identify the clean source244 resident in App0 (`0x10000`) and App1
target offset `0x190000` with 1,572,864-byte capacity. In both raw captures,
the retained LAB_READY object and final status/OTA-status objects occur exactly
once and equal the objects saved in the session receipt.

Both LAB_READY records report the candidate as `PENDING_VERIFY`, one completed
320x240 frame, touch initialized, App0 VALID at `0x10000` with embedded digest
`66a2d27215486c49320d4580208126d073acfeebd3d916f71e20ecc4141d5299`, and
running/selected App1 at `0x190000`. Both record the device-side 4,096-byte
partition-table hash
`e119a55ad1b68a9988bb9c9e0f00fecfa25c4fb921b3376f08cb0c1b3fa5bcfa`. As the
receipt states, this is device-side hash evidence, not host ROM readback; its
expected input is the verified 3,072-byte build table plus 1,024 erased `FF`
bytes.

| Trial | Outcome | Session SHA-256 | Raw UART bytes | Raw UART SHA-256 | Return evidence |
| --- | --- | --- | ---: | --- | --- |
| [`trial-b-001/session.json`](trial-b-001/session.json) | `rollback_pass` | `6c9d8397e641a905023dd6b77be6ce2de839956e0c55e92dc1722eeb5830cd9f` | 1,973,672 | `c3d26656990d32287597aaf33ea547d7652e5574a5f4eeaaf282fc33de8e5232` | Raw UART contains exactly one one-byte rollback TX, ASCII `b`; final raw status and OTA status match the session. |
| [`trial-rts-001/session.json`](trial-rts-001/session.json) | `rts_rollback_pass` | `c983c61e0a388413a9b6c85664e87b40884bc2c9f97c3a22231873ede62f9260` | 1,973,568 | `6133cb6f86ef82bda296c0cf2977356fd66a7f7fbf1f6d97cd015bf472c0a0df` | Raw event rows record one 100 ms RTS reset assertion and release, with DTR false; there is no one-byte `b` TX. Final raw status and OTA status match the session. |

The RTS event timestamps are 101.8975 ms apart; the receipt's requested pulse is
100 ms. Both final OTA-status objects report source244, running/selected offset
`0x10000`, image state `2`, state result `0`, and no qualification rejection.

## Traceability gaps and wording

- The original `checksums.sha256` has 17 entries and all 17 still validate. It
  predates the addendum and physical trials, so it does not cover
  `source-preservation-002.json`, `raw-build-inputs.zip`,
  `source-history.bundle`, or either trial's session/raw UART pair. Keep that
  original list intact and add a separate checksum supplement if these later
  artifacts need a repo-level integrity list.
- `artifact-index.json` still says `physical_board_tested: false`, while
  `PHYSICAL-RESULTS-001.md` and the two closed receipts document physical-board
  trials. The index is stale for the current packet state; it should be
  superseded or explicitly scoped as the pre-physical package/build index.
- Session JSON receipts do not contain a raw-UART path or raw-UART hash. The
  links in `PHYSICAL-RESULTS-001.md` and the exact hashes in this review bind
  the pairs now, but future receipts should carry both fields directly.
- “No owner BOOT/RESET ... was required” in `PHYSICAL-RESULTS-001.md` could be
  read as no reset occurred. Suggested clarification: “No manual BOOT/RESET
  was required; the RTS trial used one adapter-driven 100 ms RTS pulse.”

These receipts establish pending first-frame startup and two software return
paths. They do not establish gameplay behavior, physical touch, optical
presentation, route coverage, endurance, or host flash readback.
