# Amber003 integration: independent immutable-base review

**PASS.** Frozen patch `a8691e5c1dd8e4c342c8959bd9b128411161c4cbe62d2b48f7ec708c515b1bc0`
applies to a fresh full native/test archive of clean 6802b11. All 146 proposed
candidate files match the integration receipt byte-for-byte. Shared source was
not edited. Later root integration/lineage/CI changes are a separate checkpoint.

The actual proposed ROOT CMake, rather than only the specimen CMake, configured
and built the three focused test executables. All 5 tests pass: existing LMN,
Amber aliases, actual-main normal startup, worker failure and heap failure.
The imported engine/header are unchanged Amber003 inputs. Metadata/default
seed/capability and exact native App batching, pause, horizon, route/eye,
palette and partial-span semantics remain covered. Only worker advertises
parallel update. Registry literals now enter the unchanged capacity scanner:
status 1,470 < 1,535 bytes, finish 3,290 <= 3,401, margin 111 bytes.

The new environment inherits the qualified application O3 / dependency O2 resident lane.
The isolated boot flag selects worker, joins one update before ready and the
first displayed frame, and disables HUD. Failure remains not-ready without
LCD submissions. The patch does not change DMA ownership, receiver protocol,
slot layout or deferred first-frame rollback confirmation. The host startup
model does not execute the actual OTA path; retained on-device installation
is still required. No target link, SRAM admission or FPS result is claimed.

Evidence: [review and 146-file hashes](review.json), [configuration](configure-on.log),
[build](build-on.log), [5/5 tests](tests-on.log), [capacity](capacity.json), and
[reviewed patch](../../../prototype-amber-integration-001/amber003-integration.patch).
The ignored tree/build/archive folders are disposable reproductions, not new
source inputs. Recreate the tree using `git archive 6802b11` of CMakeLists,
platformio.ini, include/src/cmake/tests/tools, then `git apply` the frozen patch
with `--directory` pointing to that owned tree. Configure the proposed root
with both `VISIONS_STORMGLASS_LMN_EXPERIMENT=ON` and
`VISIONS_AMBER003_EXPERIMENT=ON`, build `amber003_integration_tests`,
`amber003_boot_tests` and `stormglass_lmn_tests`, then run CTest with
`-R "^(amber003|stormglass_lmn)"`.

Existing gate-off 39/32 roster tests are retained in the integration specimen;
this independent replay focuses on the actual new enabled-root wiring. Source
identity and physical evidence belong to the later complete root image.
