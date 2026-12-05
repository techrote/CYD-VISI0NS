# Review of PR28 and PR30–36

The eight PRs are a linear source stack, ending at PR36. They contribute
24 scene families with three presets each: 72 new worlds. The physical lane
imports scenes, headers and dedicated tests while preserving the resident App,
display pipeline, touch handling and serial updater.

| PR | Pack | Exact reviewed head | Review |
| --- | --- | --- | --- |
| [28](https://github.com/techrote/CYD-VISI0NS/pull/28) | Atlas | `63206301349cf8a177858f4bbf87ba3475f703fa` | [A](agent-a/README.md) |
| [30](https://github.com/techrote/CYD-VISI0NS/pull/30) | Strata | `1d16bd7cd9af8682eb2338d37fbd5afc1f67e002` | [A](agent-a/README.md) |
| [31](https://github.com/techrote/CYD-VISI0NS/pull/31) | Volume | `6f49998d3d5bd9b43ebc9aca3939ca1e71e9710d` | [A](agent-a/README.md) |
| [32](https://github.com/techrote/CYD-VISI0NS/pull/32) | Kinetic | `60cf14aea9d004315f367162cea8a3aaa0145b9f` | [B](agent-b/FINAL-REVIEW.md) |
| [33](https://github.com/techrote/CYD-VISI0NS/pull/33) | Aether | `da539f625b7120abe6fd1323ebb758536d8bdb67` | [B](agent-b/FINAL-REVIEW.md) |
| [34](https://github.com/techrote/CYD-VISI0NS/pull/34) | Hydrosphere | `4a9e3046ae5a0edf4e09d3192f1298301ceb6339` | [B](agent-b/FINAL-REVIEW.md) |
| [35](https://github.com/techrote/CYD-VISI0NS/pull/35) | Nimbus | `b0d873fc3867c71d39e6c64fa90b8b879f2df48d` | [C](agent-c/BASELINE-IMPORT-001.json) |
| [36](https://github.com/techrote/CYD-VISI0NS/pull/36) | Radiance | `594f8a2c6170f828c1e77f1887ea476d6157981c` | [C](agent-c/BASELINE-IMPORT-001.json) |

No required scene correctness correction was found in the three source reviews.
The baseline retains renderer arithmetic. `integration-001.json` binds each
donor/adopted file; the renderer-file adaptation is the explicit
`VISIONS_PR_SCENES_028_036` compilation gate. Triplets remain adjacent and old
registry indices are preserved. Do not replace the lab registry or copy the
donor App's larger arena allocation.

The exact-head reviews collectively execute 294,912 route steps and 13,824
complete serial/parallel RGB565 and state comparisons. Classic ESP32 GCC8.4
O3 object probes and all72 source-bound previews are retained. These are host
and target-compilation findings. Physical performance belongs to the separate
[physical packet](../../evidence/pr-scenes-028-036-physical001/README.md).

The historical physically measured baseline is clean source
`7d9446cfb691287efe4ccadb7727d6bf0a9dd15c`, firmware-input tree
`718d1e7a1fec516cebc168ef272fd7afa08b12cbce1a44dea93b691e6a5e7410`,
app SHA256 `0e0c5e7d3d7263d8d329994496f3971fbfe13d6c3ccb7a8b5b1c5d111390fde4`.
It passed retained-session installation, first-frame confirmation and normal
VALID selection on COM28. All209 firmware input files equal HEAD bytes.

The initial integrated native run caught a legacy Amber test asserting a
42-scene roster; the gated lane has66 selections. Two roster fixtures now add24
only behind the new gate. The initial failure and corrective logs are retained:
64 distinct integrated checks pass after this test-only correction. Firmware
arithmetic and the packaged input fingerprint are unchanged.

[Optional Atlas/Strata/Volume batching](agent-a/optional-batch-001/README.md)
has host qualification and independent source review. It preserves every
simulation context and projects only the final image. It is separate from the
baseline. Root adopted the reviewed patches across all eight packs in source
`244194ff7912dbb7edfe845def887e81677a584f`, tree
`ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b`.
All eight adopted files and 201 unchanged inputs are verified by
[the adoption receipt](batch-integration-001.json). The new image passes 64/64
native checks, target build, retained install, first-frame self-test and VALID
selection. Its [integration packet](../../evidence/pr-scenes-batch-integration001/README.md)
and [matched comparison packet](../../evidence/pr-scenes-batch-comparison001/README.md)
keep new-image proof separate from the complete original baseline.

Newly commissioned agents use Luna with max reasoning, as requested by the
owner. Root alone accesses COM28; reviews and optimisations stay offline.
