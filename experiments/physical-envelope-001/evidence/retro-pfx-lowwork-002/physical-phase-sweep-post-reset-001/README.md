# Phase sweep attempt 001 — identity guard stop

**Status: aborted before PFX controls. This directory is not a benchmark.**

The capture tool transmitted one read-only `ID` command on COM28 and received
`ERROR,COMMAND,unknown` instead of the expected application identity. It did
not issue `PFX SET`, `PFX BENCH`, or a flash command. No parameters were
changed and no image was written. The raw one-command event, serial receive
bytes and incomplete receipt are retained here for audit.

Windows enumerated COM28 as `USB-SERIAL CH340`, but that does not establish that
the connected target is the mission CYD. Do not retry PFX controls or install
the candidate until the mission board is positively identified by MAC in ROM
download mode.
