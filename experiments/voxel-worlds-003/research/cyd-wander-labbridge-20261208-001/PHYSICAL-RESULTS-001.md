# WANDER pending-image and return qualification

Both bounded first-frame trials passed on new COM28/MACb4:a6:4a:7a:fd:a8:
[serial b rollback](trial-b-001/session.json) and
[single100msRTS reset rollback](trial-rts-001/session.json). Each was an app-only
resident upload from A6 App0 into App1, with the same UART handle retained
through software COMMIT, boot, LAB_READY and return. No manual owner BOOT/RESET
button presses or support-image writes were required; the RTS trial intentionally
reset once using an adapter-driven 100 ms RTS pulse. Both returned to
selected/running App0 0x10000 VALID, clean source244194f/treeab697dc6.

The foreign app remained **PENDING_VERIFY** throughout. LAB_READY required its
first completed320x240 frame, touch initialization, exact source/build markers,
App0 VALID with its expected embedded image digest, and an actual device hash
of4096 flash bytes at0x8000. Both trials reported
`e119a55ad1b68a9988bb9c9e0f00fecfa25c4fb921b3376f08cb0c1b3fa5bcfa`.
This is now device-side hash evidence; it remains distinct from a host ROM
readback. The package's expectation was derived from3072 verified build bytes
plus1024 FF padding and remains labeled NOT_HOST_READBACK.

| Identity | Value |
| --- | --- |
| Upstream main |e376edd06ef5416a61dbdeb195a496d0c8812784|
| Local clean bridge commit |d485ece6d0f942a752d712ecd4e0cf71bb5cd8ce|
| SHA256 of committed Git listing |50f10c50898569dca4d2c6a7ac63dcdccf126f99bb9744584a9438968819be77|
| Raw firmware-input map fingerprint |7d04d1b12a5f9d7e7c20986e43f1624e220e779602feb7c3e66bc3f379d8ac25|
| App517904B SHA256 |e2d5cc0e370d939a4efab598c142299080282b870c2dfe2b911e8114afef9d41|
| Immutable package ZIP SHA256 |b097e71334616b286b76ee65664813a01b61c620629316a98a3bfc03fc59ff01|
| Retained App0 full986112B file SHA |a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da|
| Retained App0 embedded APP digest |66a2d27215486c49320d4580208126d073acfeebd3d916f71e20ecc4141d5299|

The source244 full-file hash and ESP APP digest are different domains. The
bridge compared the latter with `esp_partition_get_sha256(APP)`. Its secondary
VISIONS_BUILD token is a receiver compatibility token, not WANDER provenance.
The ordinary VISIONS uploader was left unchanged and rejects this package type.

The final bridge fixed1-byte ACK reads, preserved LAB_READY after COMMIT,
correlated unique tagged baseline-status requests and bounded table hashing
to512-byte chunks. Offline package/adapter tests pass; root independently ran
20 focused tests and inspect-only admission before hardware. The36-test and
clean default/lab target build logs in the capsule remain separate host evidence.

## Exact source preservation

The original [packet](review-packet.md) and17-file checksum list are retained.
`clean-source-archive.zip` is the committed Git source domain. Root found seven
LF/CRLF differences against the33 raw build-input hashes, all line-ending-only.
[Preservation002](source-preservation-002.json) records that check and the added
`raw-build-inputs.zip`, whose33 file hashes all match the actual build map, plus
`source-history.bundle`, preserving the local commit history outside Temp.
Clone/check out the exact commit and restore the raw input bytes when reproducing
this binary. Never relabel normalized Git bytes as the original raw input map.
No original package, source archive or checksum receipt was rewritten.

These tests qualify initial pending startup and the two return mechanisms.
They do **not** qualify gameplay, exploration speed, physical touch, save
recovery, all worlds, optical cadence or long endurance. Fresh NVS save-key
NOT_FOUND and missing coredump-partition diagnostics are retained in raw boot
logs; neither is interpreted as an application crash. A bounded ordinary-key
gameplay trial is the next independent test.
