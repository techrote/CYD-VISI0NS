# Resident serial OTA app-only package — HOLD

This package contains exactly one application image for the already-installed
resident OTA receiver. It is not a first-migration system image. The full
system image is the parent `candidate-image-001` directory and is
intentionally rejected by the serial uploader.

- Package type: `resident-serial-ota-app-only`
- Qualification fault image: `False`
- Source commit: `7d9446cfb691287efe4ccadb7727d6bf0a9dd15c` (`clean`)
- Source tree SHA-256: `718d1e7a1fec516cebc168ef272fd7afa08b12cbce1a44dea93b691e6a5e7410`
- App SHA-256: `0e0c5e7d3d7263d8d329994496f3971fbfe13d6c3ccb7a8b5b1c5d111390fde4`
- App bytes: 972032 of 1572864
- Application/dependency optimization: `O3` / `O2`
- Installation entries: exactly one app image at `0x10000`

After the separately reviewed full migration is physically qualified, the
explicit dirty development upload command is:

```powershell
python experiments/voxel-worlds-003/serial-ota-prototype/uploader.py `
  --package "C:/cyd-diviner/CYD-VISI0NS-voxel-worlds-001/experiments/voxel-worlds-003/evidence/pr-scenes-028-036-physical001/candidate-image-001/ota-app-only" `
  --port COM28 --expected-mac b8:bb:11:82:b2:24 --commit
```

The uploader checks this app-only manifest and current source fingerprint,
stages the inactive slot by default, and asks for typed `COMMIT` only after
image verification. This command has not been run. The source state is
`clean` and this newly generated package awaits physical qualification.
