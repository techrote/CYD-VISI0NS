# Resident serial OTA app-only package — HOLD

This package contains exactly one application image for the already-installed
resident OTA receiver. It is not a first-migration system image. The full
system image is the parent `candidate-system-image-003` directory and is
intentionally rejected by the serial uploader.

- Package type: `resident-serial-ota-app-only`
- Qualification fault image: `False`
- Source commit: `8a5cab55e814993361ba0aa3724746eacaa110a4` (`dirty`)
- Source tree SHA-256: `3b75333361c2826498520ef2a18dd76845cc1bfa3039df050f2c4a949ace259e`
- App SHA-256: `b3d1c6150de5d8d716b009e31b24fcef4c80c5b12e6b45f55769395fc16fe4f2`
- App bytes: 710928 of 1572864
- Installation entries: exactly one app image at `0x10000`

After the separately reviewed full migration is physically qualified, the
explicit dirty development upload command is:

```powershell
python experiments/voxel-worlds-003/serial-ota-prototype/uploader.py `
  --package experiments/voxel-worlds-003/serial-ota-prototype/new-board-rift-package-001/ota-app-only `
  --port COM28 --expected-mac b8:bb:11:82:b2:24 --allow-dirty --commit
```

The uploader checks this app-only manifest and current source fingerprint,
stages the inactive slot by default, and asks for typed `COMMIT` only after
image verification. This command has not been run. The source is dirty and the
package remains HOLD until physical qualification.
