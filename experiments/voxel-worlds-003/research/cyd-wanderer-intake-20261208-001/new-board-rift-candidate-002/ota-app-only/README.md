# WANDERER Rift: new-board app-only qualification package

OFFLINE REVIEW ONLY until the retained-session install receipt passes.
Target: COM28, MAC `b4:a6:4a:7a:fd:a8`. Source `8a5cab55e814993361ba0aa3724746eacaa110a4` plus the archived dirty overlay;
input tree `3b75333361c2826498520ef2a18dd76845cc1bfa3039df050f2c4a949ace259e`. Environment `cyd-serial-ota-wanderer-rift`, O2, native320x240, CPU240/LCD40 MHz.
App710928 bytes SHA256 `b3d1c6150de5d8d716b009e31b24fcef4c80c5b12e6b45f55769395fc16fe4f2`. This is not source244 firmware.

The original old-board manifest/README are retained one level above for lineage;
their operator commands are historical and must not be used for this board.

Use the scoped `install_reviewed_candidate.py` in this research directory.
Without flags it performs offline admission only. Its explicit physical path
requires the protected source244 App0 VALID and checks the receiver advertises
App1 0x190000/0x180000 before START, then captures first-frame PASS and VALID.
Root is sole serial owner and supplies software confirmation under the existing
mission authorization. No BOOT/RESET is required for this resident update.

The manifest's0x10000 offset is the inherited app-only protocol convention;
the receiver writes only its advertised inactive partition. This package contains
no bootloader, partition table, OTA seed or filesystem writes. Do not use stock
WANDERER flashing scripts, PlatformIO upload or the root source244 uploader:
the latter should reject this independent source tree. Matching isolated source
checkout and byte archive are recorded in the companion receipt.

Physical touch, FPS, visuals and route/steering behavior remain unqualified.
