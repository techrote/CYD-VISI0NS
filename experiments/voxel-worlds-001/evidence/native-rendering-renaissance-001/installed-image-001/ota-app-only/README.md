# Resident serial OTA app-only package

This immutable, clean-source package contains one application image for the
resident OTA receiver. It is not a first-migration system image. The parent
`candidate-system-image-003` directory retains the full system package used to
install the receiver.

- Package type: `resident-serial-ota-app-only`
- Qualification fault image: `false`
- Source commit: `35301f769b7a2e2fcb0d79c7258ab7f19a53b6b6` (`source_dirty=false`)
- Source tree SHA-256: `722deee8f04005fa401104affbb47f7fd0145c20b145828c637ef683821e7bae`
- App SHA-256: `93bab76b81eeb796d82806794565c748a73e19eaf5fc71631db6f95d2b594342`
- App bytes: 692,944 of 1,572,864
- Installation entries: exactly one app image at `0x10000`

The package was installed on the mission CYD (COM28, MAC
`b8:bb:11:82:b2:24`) into running/selected slot `0x190000`. The retained
install receipt records a passing first-frame OTA self-test and VALID slot.
The exact-image physical campaign then ran 48 cohorts / 4,608 frames across
Voxelworld, Tidelock, Renaissance and Expedition; every sample passed the
12 FPS floor, and none reached the 28 FPS stretch. See the
[install receipt](../../ota-install-final-002/receipt.json) and
[physical qualification report](../../final-physical-campaign-002/PHYSICAL-QUALIFICATION.md).

This record describes a development image and its exact evidence, not a
production release or full-lineup physical qualification.
