# Exact runtime-tool recovery and publication discrepancy

The reviewer edited two runtime rig files after declaring the smoke tools
ready, while root's fixed campaign was already active. That was a workflow
error. All active rig edits stopped once reported. No firmware, raw UART,
capture result or older receipt was changed by this recovery.

The exact prior scripts are recovered here:

| Original file | SHA-256, matching smoke's recorded tool hash |
| --- | --- |
| [capture.py](capture.py) | `f79971beb8890ced3da5aa6697c2182b4c57c529b95d7d0afe1abb6bad71bf30` |
| [pr_rig.py](pr_rig.py) | `71eedd6a9d16381e66ade8c9166e0fc3ee181975003926c70a801d2baa4b9967` |

Recovery reversed only the known 11:35:34 edits from copies of the current
publication and required the two full expected hashes before writing anything.
Independently replaying the initial derivation recipe against the unchanged
frozen batch-capture source, with output redirected exclusively to this private
archive, also produced the identical original `capture.py`. The recipe, hashes,
observed current-file mtimes and byte counts are bound in
[recovery.json](recovery.json).

The later publication is retained separately as
[published-113534-capture.py](published-113534-capture.py) and
[published-113534-pr_rig.py](published-113534-pr_rig.py).
[changes.patch](changes.patch) shows the complete difference. The later edits
add a short-write guard, immediate configuration input-drop rejection,
preset/repeat progress text, terminal offline-audit failure labelling and a
corrected docstring. They do not alter the plan, timed transaction, cohort
contracts, native endpoint checks or firmware. Static AST checks for those
unchanged functions/call sites are in
[semantic-scope.json](semantic-scope.json). That scope comparison is not a
substitute for runtime provenance.

Root reports the fixed campaign started at 11:35:12, before the 11:35:34 file
publication. In this script, `started_utc` is created after module imports.
Root's reviewer must bind the actual saved start/timestamp facts when deciding
the fixed process's loaded-source attribution. The original progress format
in the captured console is another available corroboration. This archive
does not invent a prospective file hash that was never recorded at startup.

The original `finally` block hashes current files at completion. Those fields
can therefore identify the later publication rather than the code already
loaded by a running process. Preserve the original fields and all raw/results
bytes. Attach a separate explicit correction/addendum recording the recovered
originals, start/import timing evidence, completion-time publication and the
attribution limit. Do not rewrite a receipt or pretend the runtime files did
not change.

These are archived source references, **not operator entrypoints**. Relative
paths assume their original position in a complete repository. Do not copy
them over the active rig while a capture is running. Future hardening and
prospective start/finish source freezing are deferred until root confirms the
active campaign is closed, then must receive a new checkpoint.
