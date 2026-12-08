# WANDER labbridge review packet

This packet preserves the clean, pinned WANDER app-only bridge build and its offline provenance. It is separate from the active WANDERER smoke-capture rig.

## Frozen source and package

- Isolated source branch: `lab/cyd-wander-ota-bridge-001`
- Final source commit: `d485ece6d0f942a752d712ecd4e0cf71bb5cd8ce`
- Base commit: `e376edd06ef5416a61dbdeb195a496d0c8812784`
- Clean WANDER source tree SHA-256: `50f10c50898569dca4d2c6a7ac63dcdccf126f99bb9744584a9438968819be77`
- Firmware input fingerprint: `7d04d1b12a5f9d7e7c20986e43f1624e220e779602feb7c3e66bc3f379d8ac25` (33 inputs; see `firmware-input-manifest.json`)
- App image: 517,904 bytes, SHA-256 `e2d5cc0e370d939a4efab598c142299080282b870c2dfe2b911e8114afef9d41`
- Final ZIP: `package/CYD-WANDER-LABBRIDGE-d485ece6d0f9.zip`, SHA-256 `b097e71334616b286b76ee65664813a01b61c620629316a98a3bfc03fc59ff01`
- `clean-source-archive.zip` is a complete tracked source snapshot at the final commit. `package/manifest.json` and `package/firmware.bin` are exact unzipped payload files.

The package targets only inactive app1 at `0x190000` on MAC `b4:a6:4a:7a:fd:a8`. It carries no bootloader, partition table, or data seed. The baseline is app0 source `244194ff7912dbb7edfe845def887e81677a584f`, guarded at runtime by embedded ESP image digest `66a2d27215486c49320d4580208126d073acfeebd3d916f71e20ecc4141d5299`. The expected table hash `e119a55ad1b68a9988bb9c9e0f00fecfa25c4fb921b3376f08cb0c1b3fa5bcfa` is derived from the 3072-byte build table plus erased padding and is explicitly `NOT_HOST_READBACK`; firmware reads and hashes the live 4096-byte table before `LAB_READY`.

The candidate remains `PENDING_VERIFY` through the audition and has no confirmation path. Return options are the lab-only `b` rollback or one explicit, validated 100 ms RTS pulse after `LAB_READY`. The adapter uses one-byte ACK reads and correlated status request IDs.

## Offline verification evidence

- Clean `cyd-labbridge` build passed; full compiler output is in `logs/labbridge-build-clean.log`. Rebuilt binary SHA matched the frozen package image byte-for-byte.
- Clean default `cyd` build passed; output is in `logs/default-build-clean.log`.
- 36 offline unit tests passed; output is in `logs/offline-unit-tests.log`.
- Normal and optimized Python (`-O`) package inspection passed; both logs explicitly state no serial module was imported and no port opened.
- Build receipt and complete compiler input map are preserved. The actual `operator-readme.md` is copied from the source tree.

## Physical state

No COM port was opened and no flash or remote write occurred during this review. `physical_board_tested` remains false. The root operator owns COM28 and may run a short pending audition only after its own review. The typed commit token for this package is:

`COMMIT WANDER b4:a6:4a:7a:fd:a8 b097e71334616b286b76ee65664813a01b61c620629316a98a3bfc03fc59ff01 e2d5cc0e370d939a4efab598c142299080282b870c2dfe2b911e8114afef9d41`

The first short trial should use `b` rollback. Test RTS only on a second short trial after the root verifies restoration to the qualified A6 app0 baseline.
