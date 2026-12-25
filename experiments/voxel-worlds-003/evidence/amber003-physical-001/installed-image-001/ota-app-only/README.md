# Resident serial OTA app-only package — HOLD

This package contains exactly one application image for the already-installed
resident OTA receiver. It is not a first-migration system image. The full
system image is the parent `installed-image-001` directory and is
intentionally rejected by the serial uploader.

- Package type: `resident-serial-ota-app-only`
- Qualification fault image: `False`
- Source commit: `d37ada07f373afb637caaf85b8f28df4fee2aa23` (`clean`)
- Source tree SHA-256: `501db7c670e64a313c1cf9c655aed040c8476057d8e8e08def924d14530c6a48`
- App SHA-256: `1abe1bbb7624fb444f15a450f81ab1736612aa851fed24d5bbfb34816bdd735b`
- App bytes: 803856 of 1572864
- Application/dependency optimization: `O3` / `O2`
- Installation entries: exactly one app image at `0x10000`

After the separately reviewed full migration is physically qualified, the
explicit dirty development upload command is:

```powershell
python experiments/voxel-worlds-003/serial-ota-prototype/uploader.py `
  --package "C:/cyd-diviner/CYD-VISI0NS-voxel-worlds-001/experiments/voxel-worlds-003/evidence/amber003-physical-001/installed-image-001/ota-app-only" `
  --port COM28 --expected-mac b8:bb:11:82:b2:24 --commit
```

The uploader checks this app-only manifest and current source fingerprint,
stages the inactive slot by default, and asks for typed `COMMIT` only after
image verification. This command has not been run. The source state is
`clean` and this newly generated package awaits physical qualification.
