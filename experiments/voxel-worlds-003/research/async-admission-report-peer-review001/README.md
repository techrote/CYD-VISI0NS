# Independent peer review: closed admission report 003

**PASS. No report or calculation blocker found.** This review independently
replayed the closed 1→3→10 physical progression, checked its source/install/raw
bindings and recalculated every published phase, job delta and settled row from
the retained UART bytes. It did not open a port or change the frozen report,
captures, firmware, package or original helpers.

Reviewed final artifact:
[report-003/REPORT.md](../../evidence/async-admission-results001/report-003/REPORT.md),
whose manifest SHA-256 is
`b74282da0428b19dbe4c8edb1ab7e27beb1537e6d83d3b73346d98f4320f0536`.
The executable review is [review.py](review.py); its machine-readable findings
are [independent-results.json](independent-results.json).

## Independent checks

- All **22 manifest-bound files** match their byte counts and SHA-256 values:
  12 raw/results/analysis/install/package inputs, five helpers and five outputs.
  The separate validation receipt's SDK header, note, test log, helper and README
  hashes also match. Original files still match after the replay.
- The actual package loader and retained install verifier pass for clean source
  `3c8744f8eab50fea86a4654105c34ef2fd539aea`, full source tree
  `5360b3680b078a676d659f088a297d78ed2b74b7b37c3dd013fed15dca714e52`,
  application `7bd22c2c8891721c1080e01f7f727580acaa457929cee38e1715d72b6601e51e`
  (847,040 bytes). The strict analyzer revalidates complete live identity,
  successful first-frame install, normal selected=running VALID state,
  correlated closure and the saved raw-bound 1→3→10 progression.
- A separate byte-stream reconstruction recalculates **126 phase rows,
  14 job/delta rows and 14 settled rows**, without using the reporter's
  `rows_for()` or saved phase summaries for those calculations. Each nine-phase
  sequence, job field, requested size, after-minus-before delta, quiet gap,
  configured-baseline delta and post-probe idle delta matches the CSV.
- A fresh report was written only to [replayed-report](replayed-report/REPORT.md).
  Its five substantive outputs, including the PNG and Markdown, are
  **byte-identical** to report 003. Its manifest necessarily names this fresh
  output directory and is a separate receipt.
- The author's five temporary synthetic test groups pass again; see
  [synthetic-tests.log](synthetic-tests.log). They reject mutated saved analysis,
  prior-run hash mutation, nonterminal state, changed raw bytes and reordered
  stage groups, and preserve a negative closure without invented phase rows.
  These fixtures are labelled synthetic and create no serial object.

## Memory interpretation

The physical evidence supports these finite observations:

| Quantity | Recalculated result | Interpretation |
| --- | ---: | --- |
| Accepted probes / contexts | 14 / 42 | One accepted, completed, promoted job per probe; three contexts per job |
| Active sampled free / largest internal 8-bit block | 39,648 / 14,324 B | Same at every engine-started and job-promoted sample |
| Restored and one-second settled free / largest | 126,996 / 86,004 B | Same across all 14 accepted probes |
| Back-allocation free delta | −76,816 B | Observed net change after the 76,800-byte request |
| Engine-start free delta | −10,856 B | Observed net change; not an isolated allocator charge |
| Live-loan free delta after Scene release | −87,672 B | Direct difference between released and engine-started samples |
| Nominal request arithmetic | 87,608 B | 76,800 back + 2,272 control + 8,192 stack + 344-byte StaticTask_t API type |
| Observed minus nominal magnitude | 64 B | Unattributed; type size is not proof of actual dynamic TCB charge |
| First configured-to-before-release free gap | −200 B | Initial configured 127,196 B becomes 126,996 B before the first release |
| Later configured-to-before-release gaps | 0 / 0 B | Three- and ten-probe stage baselines are already 126,996 B |
| Producer minimum remaining stack | 7,416–7,432 B | Remaining-stack high-watermark readings, not stack used |
| Owner minimum remaining stack | 3,836 B | Minimum observed owner HWM over these finite probes |

The report correctly retains the first 200-byte discrepancy without assigning a
cause or claiming recovery to the earlier configured baseline. Whole-probe zero
deltas are relative to each **before-release** observation. The 64-byte
observed-versus-nominal difference likewise does not establish a particular
allocator or RTOS ownership explanation. Largest-block changes describe the
current maximum block and must not be treated as the size of one allocation.

The checked local SDK header explicitly says
`heap_caps_get_minimum_free_size` adds regional historical low-watermarks,
which can occur at different times. The **33,816 B regional low sum** therefore
does not measure a simultaneous global peak-use point. The report's wording,
tables and [bound SDK note](../../evidence/async-admission-results001/SDK-MINIMUM-SCOPE.md)
preserve that distinction from directly sampled 39,648 B current free memory.
The exact checked header excerpt is retained in
[sdk-header-excerpt.txt](sdk-header-excerpt.txt).

Owner completion and joined cleanup establish owner-memory quiescence, while
the RTOS separately owns deferred stack/TCB reclamation. The sparse 20 ms grace
and one-second snapshots do not establish when that reclamation happened.
Stable finite observations do not prove long endurance or absence of every
possible leak. The independent heap-**or**-largest progressive-loss stop remains
a diagnostic guard rather than a leak diagnosis.

## Plot and scope

The final PNG was visually inspected at its full 1,824×1,152 resolution.
Title, external three-stage legend, axes, rotated phase labels and footer are
separate and readable. All three series overlap because their observed phase
values match; stage medians and observed min–max ranges are valid summaries and
do not interpolate an unseen allocation or reclamation event. Raw individual
phase tables remain available.

This is **admission, finite lifecycle, resources and public scalar frame-0
restoration evidence**. It does not qualify displayed asynchronous overlap,
FPS, optical cadence, restored device pixels, GRAM output, camera-time
continuity, touch during the arena loan or long endurance. A subsequent bench
reinitializes a scene and cannot prove the restored first pixels. Status uses
five parameter decimals and the saved-end event six; the accepted tolerance is
not raw float-bit identity. Those limitations are stated accurately in the
reviewed report. No further report change is requested.

## Reproduction

The replay has already been retained here. `review.py` intentionally requires
its `replayed-report` output not to exist, so rerun it from a fresh isolated copy
of this review folder, preserving this checkpoint. Python bytecode generation
should remain disabled to avoid writing imported helpers' directories:

```powershell
$env:PYTHONDONTWRITEBYTECODE = '1'
$env:PYTHONIOENCODING = 'utf-8'
python experiments/voxel-worlds-003/research/async-admission-report-peer-review001/review.py
```

The fresh-copy requirement is for evidence preservation, not hardware access.
The review script and reporter are entirely offline.
