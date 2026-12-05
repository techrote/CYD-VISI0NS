# Corrected three-scene O2 image provenance

This folder preserves the exact app-only image installed on the mission CYD
for the 27-cohort corrected trio stress test.

| Item | Value |
|---|---|
| Board | ESP32-2432S028R, classic ESP32-D0WD-V3, MAC `b8:bb:11:82:b2:24` |
| Image SHA-256 | `cf365ff510855d192faa80e6621fcf589336c07c26123d485b7e1551ff33b16c` |
| Image size | 647,440 bytes |
| OTA-slot occupancy | 647,440 / 1,572,864 bytes (41.2%) |
| Source tree SHA-256 | `375f40b016d68a6b8d29dc678a981af4c82e43d144b4c187c0e6abff053d92b1` |
| Source commit | `1671aa12eabf3c48362a38bd02579a01575ad5e7` plus dirty changes |
| Package state | `HOLD_BUILD_EVIDENCE_ONLY`, resident serial OTA, application image only |
| Build | O2, 240 MHz CPU, 40 MHz LCD, native 320×240 RGB565 |
| Linked static RAM | 42,244 / 327,680 bytes (12.9%) |
| Scene arena | 101,376 bytes; dual display strips 20,480 bytes total |
| Running/selected slot | `0x010000`, VALID (`image_state=2`) |

`ota-app-only/` preserves the package's original layout: its `firmware.bin`,
`manifest.json` and `README.md` are byte-for-byte copies from
`out/voxel-verdant-spatial-fix-001/ota-app-only/`. The image SHA was verified
against the package manifest. `SHA256SUMS.txt` covers all three package files.
`results.json` and the post-reset status bundle also report the same
firmware/tree fingerprints and VALID slot.

The last status was read without reset after the owner performed an ordinary
restart. It reports `ready=true`, scene `verdantsink`, preset 0, and the same
running and selected slot. `after-owner-reset-uart.json` is the normalized
bundle; the companion `.raw` file retains the serial bytes, including one
subsequent unsupported bare `ota_status` command and its error response. The
OTA status event emitted with the valid `status` request is parsed in the JSON.

The startup `ota_self_test` line was not retained in this campaign's raw log.
The ready response and final VALID OTA state are recorded, but they do not
replace that missing event. Treat it as an evidence gap.
