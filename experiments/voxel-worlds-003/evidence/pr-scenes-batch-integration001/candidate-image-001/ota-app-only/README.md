# Resident serial OTA app-only package — HOLD

This package contains exactly one application image for the already-installed
resident OTA receiver. It is not a first-migration system image. The full
system image is the parent `candidate-image-001` directory and is
intentionally rejected by the serial uploader.

- Package type: `resident-serial-ota-app-only`
- Qualification fault image: `False`
- Source commit: `244194ff7912dbb7edfe845def887e81677a584f` (`clean`)
- Source tree SHA-256: `ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b`
- App SHA-256: `a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da`
- App bytes: 986112 of 1572864
- Application/dependency optimization: `O3` / `O2`
- Installation entries: exactly one app image at `0x10000`

After the separately reviewed full migration is physically qualified, the
explicit dirty development upload command is:

```powershell
python experiments/voxel-worlds-003/serial-ota-prototype/uploader.py `
  --package "C:/cyd-diviner/CYD-VISI0NS-voxel-worlds-001/experiments/voxel-worlds-003/evidence/pr-scenes-batch-integration001/candidate-image-001/ota-app-only" `
  --port COM28 --expected-mac b8:bb:11:82:b2:24 --commit
```

The uploader checks this app-only manifest and current source fingerprint,
stages the inactive slot by default, and asks for typed `COMMIT` only after
image verification. This command has not been run. The source state is
`clean` and this newly generated package awaits physical qualification.
