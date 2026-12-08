# UART bytes/text boundary audit — revision 003

## Finding

The physical-run-002 failure was a specific bytes/text mismatch in startup
receipt assembly: `save_not_found_gate()` returned `list[str]`, but its caller
then called `.decode()` on each string. Revision 003 fixes that call chain and
adds type checks at both serial boundaries. The remainder of the reachable
capture path uses an explicit bytes-to-text or text-to-bytes conversion at each
boundary; I found no parallel mismatch in the reviewed path.

## Boundary map

| Path | Runtime type transition | Guard/evidence |
| --- | --- | --- |
| PySerial receive → `AuditPort.readline()` → `TeeAuditPort.readline()` | raw `bytes` remain bytes and are copied into `TeeAuditPort.lines` | The pinned adapter logs byte length and hex without decoding (`tools/wander_ota_adapter.py:299–329`). Revision 003 rejects a non-bytes read at `wander_functional_smoke.py:291–296`. |
| PySerial send → game command | command text is restricted to the reviewed ASCII key set, then encoded to `bytes` | `Runner.send_key()` encodes ASCII (`wander_functional_smoke.py:386–396`); the tee rejects text writes and requires the adapter to return an integer byte count (`:299–306`). |
| Adapter status receiver | received bytes decode as UTF-8; malformed bytes are ignored for correlated status; JSON produces dicts | Pinned `read_status()` decodes at `tools/wander_ota_adapter.py:352–381`, then validates object/request IDs. |
| Adapter first-frame receiver | received bytes decode once with UTF-8 replacement to a text line, which is printed and parsed as JSON | Pinned `wait_lab_ready()` (`tools/wander_ota_adapter.py:510–529`). This print path is why the launcher uses Python UTF-8 mode on Windows. |
| Startup save evidence | the tee retains bytes; `save_not_found_gate()` converts each line once to `str`; `startup_save_gate_record()` filters those strings without decoding again | `wander_functional_smoke.py:444–476`; capture calls the shared record builder at `:659`. Regression replays actual run-002 UART bytes through `TeeAuditPort.readline()` and this builder. |
| Raw UART audit | JSONL is ASCII because wire bytes are hex; `bytes.fromhex()` reconstructs bytes; only one-byte TX records are decoded as ASCII commands | `wander_functional_smoke.py:496–523`. Non-ASCII one-byte TX fails the final audit and returns nonzero. |
| Session JSON | all device-facing strings are decoded before entering the record; serial wires are represented as hex strings | `session.json` uses `json.dumps(..., allow_nan=False)` without `default=str` (`wander_functional_smoke.py:833–836`), so an unexpected `bytes` value cannot be silently stringified. |

## Historical fixture and tests

The regression fixture is the unchanged
`../functional-smoke-002/physical-run-002/uart.jsonl` (SHA-256
`2a87497317176fa234fd8f149f99e7fb388a32dcf8706bece681abc930848c33`) and its
paired `session.json` (SHA-256
`5fd880d0298fbab24e3850ab86d3d5f26d78cb34b29ceffef4e157fab876266e`). It
confirms the original run stopped after COMMIT, sent zero game commands, and
returned to A6 App0 VALID. The regression also checks the receipt's two
`Preferences.cpp` diagnostics are strings and JSON-serializable, and rejects
text at the raw serial boundaries.

On Windows, invoke plan/tests/capture with `python -X utf8 -B`. This avoids a
CP1252 console encoding error when the pinned adapter prints a replacement
character from UART text. No hardware was used for this audit.
