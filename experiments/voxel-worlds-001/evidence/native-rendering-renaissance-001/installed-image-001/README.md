# Installed O3 application package 001

This directory preserves the application-only OTA package that was physically
installed and then used for the exact campaign in
../final-physical-campaign-002/. It is the clean build of source commit
35301f769b7a2e2fcb0d79c7258ab7f19a53b6b6 with source-tree SHA-256
722deee8f04005fa401104affbb47f7fd0145c20b145828c637ef683821e7bae.

The packaged image is 692,944 bytes with SHA-256
93bab76b81eeb796d82806794565c748a73e19eaf5fc71631db6f95d2b594342.
The package manifest binds this file to the source and mission CYD MAC
b8:bb:11:82:b2:24. The receiver installed only the app slot image through the
resident updater; no bootloader, partition table, flash clock or eFuse change
was made.

The installation record is in ../ota-install-final-002/receipt.json. It
records the target identity, first-frame OTA self-test PASS, selected/running
slot 0x190000 and VALID state. The associated 48-cohort physical report is
../final-physical-campaign-002/PHYSICAL-QUALIFICATION.md. The retained binary
is under ota-app-only/firmware/firmware.bin with its manifest and upload guide
alongside it.

This package is retained as experimental qualification evidence, not as a
production release.