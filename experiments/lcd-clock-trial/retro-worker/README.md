# COM14 Retro32 scheduled worker

The historical comparison is retained separately. This narrow successor makes
successful RGB565 qualification last for the current boot of the opt-in Retro
comparator, not ten minutes. It does not alter any FX, renderer or transport.
The board still boots at 40 MHz and the 90-second 80 MHz lease remains bounded.
An invalid probe clears the current qualification; restart clears the in-RAM flag.

`RETRO STATUS` is a read-only exact source, running slot and OTA state response.
A scheduled worker checks that identity, then `LCD STATUS`. Do not rerun the
GRAM probe if this boot already qualified. Following an actual restart, exercise
the exact probe only once; require zero errors, then reuse that pass. For each
bounded measurement obtain a new lease from 40 MHz as needed and confirm the
clock. This deliberately does not adopt 80 MHz as a production or fleet-wide
default. Build only the authenticated Retro comparator path; leave the resident
firmware and partition contract unchanged. Host `test_gate.cpp` checks one-hour
reuse, lease expiry, failed-probe re-lock, restart re-lock and the unchanged
original ten-minute default.
