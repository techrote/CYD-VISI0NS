# Integration validation record

Source/host/build checks for the 2026-12-03 consolidation; no serial port was
opened or firmware installed. Historical physical evidence retains its own
image identity. Clean hosted status is recorded in [PR #24](https://github.com/techrote/CYD-VISI0NS/pull/24).

| Scope | Result | Evidence |
| --- | --- | --- |
| Foundation GCC ASan/UBSan CTest | 19/19 PASS | [native](integration-001/completion-foundation-native.log) |
| Foundation Python | 57 PASS Linux | [tools](integration-001/completion-foundation-linux-python-tests.log) |
| Lab Python | 72/72 PASS, including 252-case compositor regression and portable receipts | [tools](integration-001/completion-linux-python-tests-final.log) |
| Richer GCC O2/O3 sanitizers | 114 scenes, 228 dispatch, 684 tile, 42 motion per profile; SRAM equality/fallback PASS | [native](integration-001/completion-gcc-native.log) |
| Retained richer packages 001–004 | PASS | [identity](integration-001/completion-package-checks.json) |
| Foundation CYD target | PASS, 40,732 B RAM, 520,405 B program flash in local build | [build](integration-001/integration-foundation-target.log) |
| Richer O2/O3 targets | PASS, 53,576 B RAM, O3 601,105 B program flash | [build](integration-001/integration-target-build.log) |
| Repaired lab/materials O3 targets | Both PASS | [build](integration-001/integration-lab-material-build.log) |
| Recovered optical O2/O3 targets | Both PASS, O3 24,480 B RAM, 397,769 B program flash | [build](integration-001/integration-optical-target.log) |
| Eight material modules GCC O2/O3 sanitizers | PASS, 624 gallery frames, 72 Python checks | [native](integration-001/completion-materials-native.log) |
| Artist packs/HoloCraft GCC O2/O3 sanitizers | 1,536 variants per profile and geometry checks PASS | [native](integration-001/completion-artists-native.log) |

Repairs cover typed wire-order submission, hash-checked relocated image
resolution, packaged helper imports, clean-CI dependencies, Windows long
paths, deterministic Foundation negative tests, Acid's stale pre-redesign
golden fixture, and current 26-effect material gallery linking. Production
parser validation was not weakened.

Local target builds occurred while docs and independent recovery were being
completed. Their source identity and dirty-state metadata belong to those
builds; clean hosted jobs bind specific integration commits. Initial failed
CI cohorts remain visible; fixes are rechecked before merge.

Run `python tools/check_repository_docs.py` to check navigation and atlas links.
The [FX atlas](fx-atlas/README.md) retains native-image provenance and hashes.
The [merge ledger](MERGEDOWN-001.md) preserves reviewed input heads and the
three independently buildable alternatives. [Current state](CURRENT-STATE.md)
retains pending physical touch, endurance and FPS-target work.
