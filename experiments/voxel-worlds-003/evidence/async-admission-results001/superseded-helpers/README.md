# Exact earlier reporter snapshots

The narrow legend, SDK-scope and baseline-table edits were reversed from the
final helper, and **each recovered UTF-8 file matches the exact SHA-256 and byte
count already recorded before those edits**. These are archival source bytes,
not an assertion that the current `report.py` reproduces every earlier version.
No frozen manifest, capture, analysis or final report003 helper was edited.

[reconstruction-001.json](reconstruction-001.json) maps:

- `report-001.py` → the helper SHA bound by `report-001/manifest.json`.
- `report-002.py` → the helper SHA bound by `report-002/manifest.json`.
- `preparation-001-report.py` → the helper SHA bound by the first offline
  preparation receipt.

The snapshots retain their original directory-relative imports; direct
execution from this archive subdirectory is not a supported command. To replay
an old helper, restore the exact file at its original relative location in a
separate scratch copy with the original dependencies. The reconstruction script
refuses any mismatch before writing a snapshot. It is a one-shot archive script
and does not overwrite already recovered files.

This archival step restores the earlier **reporter source** only. It does not
claim that every old preparation-document version has also been restored.
The final003 full input/helper/output bindings remain the accepted qualification.
