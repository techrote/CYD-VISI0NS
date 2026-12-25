# Resident serial OTA app-only package — HOLD

This package contains exactly one application image for the already-installed
resident OTA receiver. It is not a first-migration system image. The full
system image is the parent `stormglass-lmn-candidate-001` directory and is
intentionally rejected by the serial uploader.

- Package type: `resident-serial-ota-app-only`
- Qualification fault image: `False`
- Source commit: `9d3ce64d9933048e745a4977de1d61693929fc56` (`clean`)
- Source tree SHA-256: `5411fd31f6cf15d69abb43a873d3582860169853402e55e70c5b992665f32c45`
- App SHA-256: `86e07ef403fbd50ff064aaab3f3f4f505afc3040d5f81cd68b05303d9576dc72`
- App bytes: 777472 of 1572864
- Application/dependency optimization: `O3` / `O2`
- Installation entries: exactly one app image at `0x10000`

After the separately reviewed full migration is physically qualified, the
explicit dirty development upload command is:

```powershell
python experiments/voxel-worlds-003/serial-ota-prototype/uploader.py `
  --package "C:/cyd-diviner/CYD-VISI0NS-voxel-worlds-001/out/stormglass-lmn-candidate-001/ota-app-only" `
  --port COM28 --expected-mac b8:bb:11:82:b2:24 --commit
```

The uploader checks this app-only manifest and current source fingerprint,
stages the inactive slot by default, and asks for typed `COMMIT` only after
image verification. This command has not been run. The source state is
`clean` and this newly generated package awaits physical qualification.
