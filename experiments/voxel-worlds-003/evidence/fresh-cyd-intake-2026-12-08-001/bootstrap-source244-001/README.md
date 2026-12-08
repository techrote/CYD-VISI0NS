# Fresh CYD bootstrap — installed and initially qualified

Target COM28/MAC `b4:a6:4a:7a:fd:a8`; classic ESP32-D0WD-V3 rev3.1, identified4MiB flash.

This copies preserved source `244194ff7912dbb7edfe845def887e81677a584f` firmware without rebuilding or altering binary bytes. Only host target-MAC admission metadata changes. Old board packages and receipts remain unchanged. Original manifest is retained. No qualification on this new board is claimed.

Proposed one-time writes: bootloader0x1000, table0x8000, OTA seed0xe000, application0x10000. No full-chip erase or eFuse changes. Require owner approval, new-board MAC recheck, private complete4MiB backup and original layout review before writing. Then verify flash/readback and first-frame/live serial identity. Later application updates use only ota-app-only through the resident serial loader.

Owner authorization, four-region verification, startup and a successful resident update are now recorded in the parent intake packet. Do not rerun initial bootstrap: the actual table has changed and must fail its original-factory-table guard. Use the new-MAC app-only package for normal updates.
