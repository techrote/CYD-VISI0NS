# Resident serial OTA app-only package — HOLD

This package contains exactly one application image for the already-installed
resident OTA receiver. It is not a first-migration system image. The full
system image is the parent `dma-prepare-candidate-001` directory and is
intentionally rejected by the serial uploader.

- Package type: `resident-serial-ota-app-only`
- Qualification fault image: `False`
- Source commit: `49c83777af2ee73328212418652139e9bf46d509` (`clean`)
- Source tree SHA-256: `ada9e83001b8318247756673571e0166b9e292f9daa20021c9c70983f5028b86`
- App SHA-256: `a367498ae8ff9e16342eb119681a10369a0ab78a28bfe078b70d154e6fb08bde`
- App bytes: 778800 of 1572864
- Application/dependency optimization: `O3` / `O2`
- Installation entries: exactly one app image at `0x10000`

After the separately reviewed full migration is physically qualified, the
explicit dirty development upload command is:

```powershell
python experiments/voxel-worlds-003/serial-ota-prototype/uploader.py `
  --package "C:/cyd-diviner/CYD-VISI0NS-voxel-worlds-001/out/dma-prepare-candidate-001/ota-app-only" `
  --port COM28 --expected-mac b8:bb:11:82:b2:24 --commit
```

The uploader checks this app-only manifest and current source fingerprint,
stages the inactive slot by default, and asks for typed `COMMIT` only after
image verification. This command has not been run. The source state is
`clean` and this newly generated package awaits physical qualification.
