# Saltglass O2 physical candidate

This is the exact resident-serial OTA app-only package installed on the mission CYD for the Saltglass physical campaign. The app binary and emitted manifest are copied unchanged from the local build package so that the package remains hash-verifiable and is reproducible from the recorded source tree.

## Identity and status

- Board: mission ESP32-2432S028R, COM28, MAC `b8:bb:11:82:b2:24`
- Target: `cyd-serial-ota-experimental`, O2; CPU 240 MHz, LCD 40 MHz
- Source commit: `1671aa12eabf3c48362a38bd02579a01575ad5e7` (dirty)
- Full source-tree SHA-256: `463d618337ee76dae45b0cf6e92d451705076c8563bbebf2bc2d3e7d6e73eb1d`
- App SHA-256: `ffb3af56f7e594b4643d53b69488b45b03b1e3b43104cd4d36dca3abca7e9110`
- App size: 622,736 bytes; selected/running OTA slot after install: `0x190000`, VALID
- Current disposition: installed and running; physical performance qualification remains on HOLD

The full-system sibling package was not installed. The one-shot OTA startup self-test event was not captured. The completed 180-cohort matrix missed the strict >28 FPS gate in all 17,280 timed samples, but every sample met the separately requested 20 FPS floor; see the physical campaign report for the exact interval distribution.

## Files

- [`manifest.json`](manifest.json) is the exact app-only package manifest emitted at build time. Its file map verifies `firmware/firmware.bin`.
- [`firmware/firmware.bin`](firmware/firmware.bin) is the exact 622,736-byte application image.
- [`full-system-manifest.json`](full-system-manifest.json) preserves the emitted full-system sibling manifest. That full-system package was not installed.
- [`installation-evidence/`](installation-evidence/) retains the preflight and post-install status plus raw UART transcripts that were previously available only in the ignored working `out/` directory.
- [Install and smoke milestone](../integration-progress-001.md) records the post-install slot/MAC/source identity and first physical cohort.
- [Physical campaign](../README.md) documents the capture adapter and 180-cohort matrix.

Do not treat VALID boot state as a performance pass. Close the physical HOLD only after reviewing the completed matrix, resolving the startup self-test evidence gap, and recording visual acceptance separately from UART software frame hashes.
