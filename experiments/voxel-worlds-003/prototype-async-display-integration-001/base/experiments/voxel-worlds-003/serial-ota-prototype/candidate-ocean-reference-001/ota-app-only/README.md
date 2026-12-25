# Resident serial OTA app-only package — HOLD

This package contains exactly one application image for the already-installed
resident OTA receiver. It is not a first-migration system image. The full
system image is the parent `candidate-system-image-003` directory and is
intentionally rejected by the serial uploader.

- Package type: `resident-serial-ota-app-only`
- Qualification fault image: `False`
- Source commit: `1671aa12eabf3c48362a38bd02579a01575ad5e7` (`dirty`)
- Source tree SHA-256: `9ad0b629c1133a9b873903848a2f507fd5c47ea024f2ee27f90391f9e86e7a37`
- App SHA-256: `99915050677a9fc79039938a5b921baee84dc1472ff0a99931b219bc7d736938`
- App bytes: 563520 of 1572864
- Installation entries: exactly one app image at `0x10000`

After the separately reviewed full migration is physically qualified, the
explicit dirty development upload command is:

```powershell
python experiments/voxel-worlds-003/serial-ota-prototype/uploader.py `
  --package experiments/voxel-worlds-003/serial-ota-prototype/candidate-ocean-reference-001/ota-app-only `
  --port COM28 --expected-mac b8:bb:11:82:b2:24 --allow-dirty --commit
```

The uploader checks this app-only manifest and current source fingerprint,
stages the inactive slot by default, and asks for typed `COMMIT` only after
image verification. This command has not been run. The source is dirty and the
package remains HOLD until physical qualification.
