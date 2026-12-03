# PR completion and research integration 001

Owner request, 2026-12-03: complete the repository's PR mergedown, comprehensive
documentation and a README linking screenshots of every test effect. This
explicit authorization supersedes earlier Draft/HOLD merge restrictions for
this consolidation. It does not convert missing physical tests into passes.

## Input ledger

These are the exact reviewed input heads. The integrated research tree keeps
the independent Foundation application and the physical-envelope firmware
lanes. Source archives, binaries, failed experiments and raw receipts retain
their original identities.

| PR | Input branch | Exact head | Disposition |
| --- | --- | --- | --- |
| [#9](https://github.com/techrote/CYD-VISI0NS/pull/9) | `mission/visions-foundation-001` | `dcedf8de0a88697f63e917a6f1498d986bf7b489` | Active source/evidence ancestry |
| [#10](https://github.com/techrote/CYD-VISI0NS/pull/10) | `lab/visions-physical-envelope-001` | `6f365d3208ccd9554582d96dd05c1834fe2a1b2d` | Active source/evidence ancestry |
| [#11](https://github.com/techrote/CYD-VISI0NS/pull/11) | `experiment/oilslick-001` | `3079136664aaa84b2d5f665c975796fd4e1c0bc6` | Active source/evidence ancestry |
| [#12](https://github.com/techrote/CYD-VISI0NS/pull/12) | `lab/oilslick-physical-001` | `20dc3aafe921455482ca889df9d8e634eac41312` | Active source/evidence ancestry |
| [#13](https://github.com/techrote/CYD-VISI0NS/pull/13) | `integration/visual-compute-renaissance-001` | `05f4b7d16cab00dacf7ae2753c6b3975b5840bd0` | Independent pinned alternative |
| [#14](https://github.com/techrote/CYD-VISI0NS/pull/14) | `lab/cyd-materials-001` | `32c947c5e2af850839770aad5ac444c78c8ebe0a` | Active source/evidence ancestry |
| [#15](https://github.com/techrote/CYD-VISI0NS/pull/15) | `lab/cyd-24fps-performance-001` | `f17c02618bed92b04cd3e4e1007af55d473da694` | Independent pinned alternative |
| [#17](https://github.com/techrote/CYD-VISI0NS/pull/17) | `lab/cyd-materials-perf-016` | `97948e16c15c9621502cda87eded677a219127ba` | Independent pinned alternative |
| [#18](https://github.com/techrote/CYD-VISI0NS/pull/18) | `lab/cyd-retro-perf-016` | `dec53e22f7e4af8137a5aa35514e5d426ceb49eb` | Active source/evidence ancestry |
| [#19](https://github.com/techrote/CYD-VISI0NS/pull/19) | `lab/cyd-retro-hq-001` | `b0e7ece0731534dedd19c3f685ec0c36ffd4569e` | Active source/evidence ancestry |
| [#20](https://github.com/techrote/CYD-VISI0NS/pull/20) | `lab/cyd-retro-hq32-001` | `b7635dd636153702f7b00680bc3c2e95ea92fed7` | Active source/evidence ancestry |
| [#23](https://github.com/techrote/CYD-VISI0NS/pull/23) | `lab/cyd-richer-effects-001` | `68c135034f8a12aaf6300a338bef11813f398caf` | Active source/evidence ancestry |

## Independent optimisation candidates

PRs 13, 15 and 17 branch from earlier oil/material source. Their implementations
compete with later evolution in the shared lab's main.cpp, renderer kernels
and transport controls. They are preserved as independent pinned experiments,
rather than overwriting later fullscreen/fixed-camera materials or the richer
gallery. See [alternatives](../experiments/alternatives/README.md) for source
archives, evidence and independent checkout/build instructions.

A merge commit retaining a candidate as an independent alternative records its
history; it does not mean its kernel was selected for the active richer image.
The archived source and original commits remain available for precise A/B work.

## Qualification boundaries

The Foundation candidate has host, embedded build and desktop evaluation
receipts; its physical CYD evaluation remains pending. Renaissance and material
optimisation candidates have their own native/build evidence and unmeasured
hardware hypotheses. The richer derivative cohort has valid target misses;
those misses are preserved. Touch gesture validation and exact-image full-lineup
qualification remain pending. See [current state](CURRENT-STATE.md) and
[performance](PERFORMANCE.md).

New integration checks validate the combined source and documentation. They do
not rebind old firmware measurements to the integrated source commit. Original
evidence packages are not rewritten to make historical absolute paths appear
portable: replay tools resolve retained images by path suffix and SHA-256.

## Completion validation

The final check record is [integration validation](INTEGRATION-VALIDATION-001.md).
The [FX atlas](fx-atlas/README.md) includes individual images, family coverage,
image hashes and provenance, with generated host previews labelled explicitly.
No board, serial-port, release or clock operation is part of this mergedown.
