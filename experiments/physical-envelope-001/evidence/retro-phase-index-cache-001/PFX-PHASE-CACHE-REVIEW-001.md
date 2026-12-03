# PFX phase-index cache pre-install review 001

## Summary

The packaged O2/O3 image digests and the full firmware source digest match the current worktree and `.pio` build outputs. The cache is selected only for the serial-controlled PFX scene; its four coordinate tables account for 13,440 bytes in internal DRAM BSS. Fresh host O2/O3 equivalence checks and the A/B report unit tests pass. The package itself correctly says it is not installed and makes no performance claim.

I found one correctness qualification blocker for the cache's unconditional “exact” claim: both the reference and cached renderers use signed addition on a phase that can approach the signed 32-bit limit. A targeted UBSan probe detects signed overflow in both paths at high ticks. Ordinary O2/O3 host runs happened to return equal frames at those ticks, but undefined behavior does not establish portable or compiler-stable equivalence. This does not affect the low tick values used by the proposed immediate benchmark, but the test plan should address it before claiming exactness across the live `uint32_t` tick domain.

The physical A/B report tool also has two ways to accept a comparison whose build profile or per-workload transport is not actually matched. Fix those before treating its output as qualification evidence. No COM port was opened and no hardware action was taken.

## Findings

### Correctness: signed overflow at high live ticks

In [the reference renderer](../../src/retro_param_lab.cpp), the coordinate terms and `static_cast<int>(phase)` are added as signed `int` before the result is cast to `uint32_t` (around lines 120-126). In the cached renderer, the phase and per-layer/harmonic offsets are also added as signed `int` before masking (around lines 170-176). With speed 8, scale 1024 and the high-complexity tuple, a temporary UBSan probe reported:

```text
retro_param_lab.cpp:123:53: runtime error: signed integer overflow: 2560 + 2147483264 cannot be represented in type 'int'
retro_param_lab.cpp:172:50: runtime error: signed integer overflow: 2147483520 + 142 cannot be represented in type 'int'
```

The first occurs in the uncached reference call; the second occurs when calling the cached renderer alone. The checked-in tick-wrap case uses `tick=0xfffffff0`, speed 8, which wraps the phase close to zero and does not exercise the `INT32_MAX` boundary. Uninstrumented O2 and O3 builds matched at ticks `0x0ffffff0` through `0x10000002`, but that observation does not remove the language-level undefined behavior. Recommended before asserting full-domain exactness: make phase/offset additions explicitly unsigned and modular in both paths, then compare around the signed boundary and the `uint32_t` wrap. This is a long-running edge; at 30 live frames/s and speed 8 the phase reaches this region after roughly 104 days.

### A/B report can mislabel unmatched inputs

In [the report generator](../../tools/compare_pfx_cache_ab.py), `parse_identity()` removes the `opt` field, and the unit test explicitly expects O2 and O3 identities to compare equal. Default packaged SHA checks prevent substituting a different O2 image, but `--allow-unexpected-digests` bypasses that guard and can then report an O2/O3 comparison as matched. Keep optimization profile in the identity comparison unless the report is explicitly classifying an optimization sweep.

The tool also compares the *set* of transport configurations on each side, while `aggregate()` groups results only by parameter tuple and discards the per-summary transport value. With multiple input directories, baseline and candidate can use the same transport set but assign transports to different tuples and still be grouped as a matched comparison. Bind transport to each tuple/workload and require the corresponding baseline/candidate values to match. The existing transport test covers only a one-tuple mismatch, so it does not detect this crossed-assignment case.

The generator trusts `summary.json` metadata for receipts, benchmark status and GRAM `fnv32`; it does not recompute RX SHA from `serial-rx.bin` or snapshot RGB565/PNG hashes from the files. Its table can show a GRAM metadata comparison, but it does not independently validate the panel-readback artifacts. The physical evidence capture/validation tools may supply that independent check; the A/B report should either perform it or state clearly that it trusts those summaries.

### Manifest and test-scope discrepancy

The manifest [claims exhaustive scale values](build-manifest.json) of `[64, 128, 256, 384, 512]`. The actual exhaustive loop in [the native checker](../../tools/retro_param_lab_check.cpp) uses `[64, 256, 512, 768, 1024]`. The eight representative cases add other scale values, but do not change which five values the 128-tuple exhaustive loop uses. Correct the manifest field before citing the scale sweep.

Coverage is slightly narrower than a broad reading of the README might suggest: all 128 layer/detail/blend combinations plus one wrap case receive full-frame equality checks; the 4/8/16-row tile checks, offset tile, determinism, motion and palette-diversity checks are applied to the eight hand-picked cases. The `129` total is accurate, but tiled/offset coverage is not repeated over all 129 tuples.

The packager writes `equivalence.status = PASS` as a fixed value and does not run the native checker. The firmware digest inputs do not include the checker, packager, report generator or its tests. The current source and binary digests verify the firmware inputs and artifacts, but they do not cryptographically bind the reported equivalence result to the exact checker version or its output. Include a checker-source hash and captured result (or make packaging invoke and gate on the check) for fully reproducible validation provenance. The packager also copies any existing `.pio` image without proving that it was built from the source digest it records; the documented `pio run` then package order is important.

## Checks performed

- Recomputed the combined source digest from all manifest inputs: `13086e686ac757f927293992b79af8108ca2d2420d5106fc38d6c37f96c09bde`. Every per-file SHA-256 in the manifest matched the current file contents. The worktree is at base commit `a499899ccf2b83107a1b841c86dccaf8c8cc1e72`, but the cache source changes are uncommitted; the source digest, rather than that base commit alone, identifies the candidate contents.
- Independently recomputed image SHA-256 and MD5 for `firmware-o2.bin` and `firmware-o3.bin`; both match the manifest and the respective `.pio/build/.../firmware.bin`. The baseline O3 hash also matches the referenced PFX control-rig manifest. Candidate O3 is 597,872 bytes (+3,072 bytes versus the 594,800-byte baseline).

  | Image | Bytes | SHA-256 | MD5 |
  | --- | ---: | --- | --- |
  | Candidate O2 | 586,128 | `11baa490e0485eb50707ee8db4fa2bddb68ab16a5c65e2ef1022f70577234465` | `dfde33454f183aca23bd5afaf000c85e` |
  | Candidate O3 | 597,872 | `52d133b5deeecc62055486b33f9717d7befe1a171006ce2b39035083c06ae7cd` | `6bfe330fb9c0a2c554098adf68596444` |
  | Baseline O3 | 594,800 | `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb` | `e6e0a6448d335461735a252963c699c1` |

- Inspected O3 link maps and ran `xtensa-esp32-elf-size`: the cache tables occupy `0x0f00 + 0x0780 + 0x0a00 + 0x1400 = 13,440` bytes of BSS at internal DRAM addresses. Compared with baseline O3, ELF BSS rises from 23,833 to 37,273 bytes; data is 246,352 bytes in both, a net data+BSS increase of 13,440 bytes.
- Freshly compiled the checked-in native checker against the current sources with Linux GCC 13.3 at O2 and O3, both reference and `VLAB_RETRO_PFX_PHASE_CACHE=1` builds. All four runs passed. The two cached runs each reported `PFX_CACHE_EQUIVALENCE,PASS,tuples=129` and `PFX_CHECK_RESULT,PASS`.
- Ran `python -m unittest -v test_compare_pfx_cache_ab`: all 3 tests passed. These are synthetic report-tool tests; they do not exercise the identified optimization-profile or crossed-transport cases, raw-hash validation, or packaging.
- Ran temporary UBSan probes outside the repository around ticks `0x0ffffff0`–`0x10000002`; signed-overflow diagnostics above were reproduced. Plain O2 and O3 builds matched pixel output for these samples.

## Readiness

The source and image hashes are internally consistent, the candidate builds are present, and the captured map/ELF sizes show no immediate static-memory limit. Runtime heap effects after installation remain unmeasured. The candidate is not physically installed, and there is no measured performance improvement yet. Low-tick physical A/B timing can test the proposed near-term workload, but qualify the high-tick overflow and fix the A/B matching/provenance gaps before using the report as a general exactness or matched-configuration claim. No firmware/source edits, flash, serial access or physical tests were performed for this review.
