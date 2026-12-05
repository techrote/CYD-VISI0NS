> **HISTORICAL / DO NOT INSTALL.** This checkpoint predates the physically qualified deferred-confirmation fix. Use candidate-system-image-006 (normal) or the explicitly gated candidate-rollback-reject-003 (negative test). See QUALIFICATION.md in the parent directory.

# Candidate system image 001 — OBSOLETE / HOLD

This folder contains the first pre-v2 dirty OTA build. It is retained only to
avoid confusing its hashes with the current candidate. Its manifest lacks the
v2 source-tree marker and the current uploader will reject it. **Do not flash
or upload these files.**

Use [`candidate-system-image-002`](../candidate-system-image-002/README.md)
for current v2 build evidence. That package is also HOLD: no board or COM28
was touched, the mission CYD's installed bootloader has not been read back,
and the first-time partition migration still needs a full 4 MiB backup,
separate owner authorization, and physical rollback qualification.
