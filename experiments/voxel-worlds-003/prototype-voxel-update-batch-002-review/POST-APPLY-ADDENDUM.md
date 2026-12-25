# Post-apply review addendum

**PASS.** [The reproducible audit](audit_addendum.py) and
[its receipt](post-apply-addendum-001.json) account for the declared changes
after the original exact-equality checkpoint. Original candidate patches,
source receipts and executed native logs remain unchanged.

All 16 candidate inputs were checked. In l/m/n only, exactly two otherwise
blank lines per file had spaces/tabs removed. The raw-byte recipe preserves
every nonblank byte and every line ending; resulting hashes and lineage
deviations match the physical lane's `format-adjustment-001.json`.

The four native fingerprint inputs match the reviewed optional patch, with
one explicit additional change: the opt-in Python lookup now requires 3.10.
OFF remains the default and adds no new interpreter requirement. ON derives
the tree using the existing allowlist and rejects process failure, wrong length
or non-lowercase hexadecimal output before publishing the generated header.
The OTA full-marker condition is retained. Existing Windows qualification
tests already required Python; the feature does not remove that dependency.
The retained isolated native probe is separate from the parent's full build.

The authorized shared capacity gate now covers all nine status/timed record
types and both alternative completion bursts. It retains the existing numeric
`finish_batch_bytes` interface as the largest case and adds per-case values.
The [actual-source receipt](shared-capacity-001.json) passes with status 1,469
bytes, bench finish 2,971, trace finish 3,289 and 112 bytes of reserved margin.
[Three negative mutations](capacity-validation-001.json) reject the old 3,000
threshold, an enlarged trace finish and a status beyond the format buffer.
This is source-level capacity evidence, not a UART measurement.

The permanent `tests/batch_trace` project was reviewed read-only: it selects
current shared production sources and propagates sanitizer compile/link flags
to every model executable. The workflow preserves the CTest exit code while
copying its log into the existing `build/` artifact root, retaining downstream
gallery paths. Its owner's Windows three-test execution is separate evidence.

Run `audit_addendum.py` for this explicitly adjusted source state. The earlier
`verify_inputs.py --applied` checkpoint deliberately remains strict and is not
weakened to accept later changes. No other shared source or port was changed
by this review beyond the authorized telemetry capacity validator.
