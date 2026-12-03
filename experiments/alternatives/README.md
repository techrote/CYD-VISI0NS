# Independent oil and material optimisation candidates

These are complete source alternatives retained during the 2026-12-03 research
mergedown. They do not replace the later lab renderers or installed richer
candidate 004. Their original commits are ancestors of the consolidated tree,
and the archives provide convenient offline source extraction.

| Candidate | Scope | Source and provenance | Original evidence |
| --- | --- | --- | --- |
| [PR #13](https://github.com/techrote/CYD-VISI0NS/pull/13) | Reference / Exact / Fast / Rich oil, core-0 worker, owner evaluator | [source.zip](pr-13/source.zip), [receipt](pr-13/provenance.json) | [Renaissance host comparisons](../physical-envelope-001/evidence/visual-compute-renaissance-001/) |
| [PR #15](https://github.com/techrote/CYD-VISI0NS/pull/15) | Exact Ice/Lava/Mercury, completion accounting, optional BLOCK2 | [source.zip](pr-15/source.zip), [receipt](pr-15/provenance.json) | [Recovered qualification and BLOCK2](../physical-envelope-001/evidence/cyd-24fps-performance-001/), [host kernel study](../physical-envelope-001/evidence/material-performance-001/) |
| [PR #17](https://github.com/techrote/CYD-VISI0NS/pull/17) | Exact 26-effect caches, row invariants, optional direct DMA | [source.zip](pr-17/source.zip), [receipt](pr-17/provenance.json) | [candidate 001](../physical-envelope-001/evidence/material-perf-016-candidate-001/README.md), [candidate 002](../physical-envelope-001/evidence/material-perf-016-candidate-002/README.md) |

The ZIPs contain original experiment sources, tools, PlatformIO file and
research Markdown, excluding evidence and package directories. Extract into a
new directory; the project is inside experiments/physical-envelope-001. Read
that candidate's platformio.ini and guides before building. Historical absolute
helper paths may need reviewed adaptation for another computer.

For a complete checkout, including original evidence and CI definitions:

```powershell
git worktree add ../cyd-renaissance-001 05f4b7d16cab00dacf7ae2753c6b3975b5840bd0
git worktree add ../cyd-material-exact-001 f17c02618bed92b04cd3e4e1007af55d473da694
git worktree add ../cyd-material-perf-016 97948e16c15c9621502cda87eded677a219127ba
```

The [manifest](manifest.json) records archive byte lengths and SHA-256 values.
Git's archive comment binds each ZIP to its original commit. Regenerate with
`python tools/archive_merge_alternatives.py` from the repository root.

PR13 Fast and PR15 BLOCK2 intentionally change image detail; they are explicit
variants. PR17 exactness refers to its frozen 26-effect baseline, not every
later fullscreen/smoke evolution. Host ratios are not ESP32 measurements.
Physical qualification of these exact alternatives remains open. Preserved
packages and negative results are research deliverables rather than a release.
