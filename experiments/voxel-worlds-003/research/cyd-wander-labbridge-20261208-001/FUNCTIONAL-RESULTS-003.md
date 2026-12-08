# WANDER functional smoke — independent replay 003

## Result

The bounded WANDER software-input smoke completed and returned to the retained
source244 App0 image. The terminal outcome is
`FUNCTIONAL_SMOKE_PASS_RETURNED_TO_A6` with exit code 0. This is a software
input/progression and rollback result. It does not qualify full gameplay,
screen appearance, physical touch, route completion, FPS, optical presentation,
or visual quality.

The independent replay read the closed
[`session.json`](functional-smoke-003/physical-run-003/session.json) and
[`uart.jsonl`](functional-smoke-003/physical-run-003/uart.jsonl), checked their
SHA-256 hashes, parsed every raw JSONL row, reconstructed the serial wire bytes,
and recomputed the quiet-window and one-byte-command checks without importing
the capture helper. The raw UART file is 1,984,385 bytes with SHA-256
`66213dab9ad5ff2efd8c369adf8d514ad056fd6ccb5ffebf3d5be9323e318926`; the
session receipt is 26,205 bytes with SHA-256
`af5082991a87fa1ef5357bfdfbceefaf87ecbedecef69082b20ca0e10b34734a`.

## Identity and return

The one-session run used COM28 at 115200 baud with DTR and RTS both false. The
live HELLO identified target MAC `b4:a6:4a:7a:fd:a8`, board
`ESP32-2432S028R`, and the protected A6 source244 image at App0 `0x10000`,
VALID, with source tree
`ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b`. The
reviewed WANDER candidate was commit `d485ece6d0f942a752d712ecd4e0cf71bb5cd8ce`,
source tree
`50f10c50898569dca4d2c6a7ac63dcdccf126f99bb9744584a9438968819be77`, app
SHA-256 `e2d5cc0e370d939a4efab598c142299080282b870c2dfe2b911e8114afef9d41`.
It ran from App1 at `0x190000` with 1,572,864-byte capacity. The retained
first-frame `LAB_READY` event reported frame 1, 320×240, touch ready, candidate
`PENDING_VERIFY`, and App0 still VALID.

The single `b` return was independently visible in the raw one-byte TX list.
The final status selects and runs App0 at `0x10000`, reports image state 2
(VALID), and retains the exact source244 tree. Post-close host freeze is empty
and post-run source/package validation is `PASS_UNCHANGED`.

## Software input checks

The boot UART contained ordered `save0 NOT_FOUND` then `save1 NOT_FOUND`
diagnostics before `LAB_READY`. The initial game status was region 0, position
`(6144, 0)`, zero progress, with frame counter 2. The adapter then sent the
source-defined fresh journey `c,c,c` sequence. The frame counter reached 20
while position remained at the camp start.

Forward `w` for two seconds moved the reported position from x=6144 to x=8144.
Reverse `r` for two seconds moved it back to x=6208. After a stop `w`, frames
advanced from 87 to 95 while position remained x=6144 through the recorded
400 ms no-TX stability window. These are serial software state observations;
they do not establish that the rendered character or route looked correct.

The run sent `m,m,j,t` for the source-defined pause/resume and Journal/Atlas
inputs. Subsequent status frames remained healthy. The serial status schema has
no current-screen field, so this record does not claim those pages appeared or
that navigation returned to Explore. Two ordinary save acknowledgements
arrived successfully, sequences 1 and 2. No explicit `s` was sent.

Independent raw-UART replay found 534 TX rows and 22 one-byte TX entries. The
one-byte sequence exactly matches the saved capture command trace, followed by
the single `b` return. All 10 persisted no-TX windows contain zero host TX
rows. The raw bytes also contain exactly one `LAB_READY`, the two successful
save acknowledgements, and no device error event. The device exposes no
current-screen status and this UART audit cannot prove the absence of physical
touch or other external input. No physical-touch claim is made.

The firmware status field `present_us` measures the last call to
`Pipeline::present`; this smoke did not use it as a frame interval or FPS
measurement. The capture's scope remains software movement, frame-counter
progress, save acknowledgements, serial audit, and successful return.

## Preserved negative launches

Both earlier attempts remain unchanged and are part of the record:

| Run | Outcome | Replayed finding | Game keys | Return |
| --- | --- | --- | --- | --- |
| `functional-smoke-002/physical-run-001` | `FAILED_OR_ABORTED` | Windows CP1252 could not print a decoded U+FFFD replacement character | none | one `b`; A6 App0 VALID |
| `functional-smoke-002/physical-run-002` | `FAILED_OR_ABORTED` | Startup gate returned `list[str]`; receipt assembly incorrectly called `.decode()` on a string | none | one `b`; A6 App0 VALID |
| `functional-smoke-003/physical-run-003` | `FUNCTIONAL_SMOKE_PASS_RETURNED_TO_A6` | UTF-8 launcher and one-time startup line decoding; raw replay passes | reviewed sequence | one `b`; A6 App0 VALID |

Raw and session hashes for all three runs are retained in
[`FUNCTIONAL-CHECKSUMS-003.sha256`](FUNCTIONAL-CHECKSUMS-003.sha256). The
functional-smoke-003 code, offline plan, tests and launcher requirements are
bound by [`functional-smoke-003/revision-003.sha256`](functional-smoke-003/revision-003.sha256).

The first-frame gate proved both NVS save slots absent at the start of this
run. The game then performed two successful normal NVS writes. NVS now contains
normal game-save data, so this fresh-only helper will fail closed on a later
boot if the two `NOT_FOUND` diagnostics no longer appear. Do not erase or reset
that data to repeat the fresh-journey sequence; use an explicitly reviewed
checkpointed test if more WANDER work is needed.
