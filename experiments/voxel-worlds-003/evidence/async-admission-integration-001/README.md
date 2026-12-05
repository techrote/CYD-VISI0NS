# Async admission: shared-source integration gate

The reviewed admission-only overlay is applied to shared experimental source.
**It is not installed or physically qualified.** The CYD still runs D37 Amber.

The overlay derives from D37, patch SHA-256
`9ac9cea1a0e5e8f0957b3957b0c5c98a2e6811ed46a3b0b2cc79a63869949f65`.
All 24 applied files match after CRLF/LF normalization; an additional source
lineage records purpose. Dedicated `cyd-serial-ota-async-admission` gates the
command/private FreeRTOS producer. Ordinary behavior is unchanged.

## Integration checks

- Fresh shared Amber/LMN native build: 16/16 focused tests pass in 25.28 s.
  This tests app/display/worker/OTA/boot, not the target-only FreeRTOS producer.
- Frozen controller/actual-main non-OTA model replay: 67 full native frame0
  restorations and 11 failure/cleanup branches pass. The applied overlay
  matches; a complete build must separately compile applied target guards.
- Event bounds replay: begin/resource/end 708/268/1,125 B including LF;
  signed-zero/trailing-zero regression passes.
- Integrated main bound: status payload 1,476 B, finish batch 3,296 B, margin
  105 B. The longer restore-failure string adds four bytes versus D37's proof.
- Two permanent capacity unit tests and `git diff --check` pass.

Logs/model commands/bounds remain here. D37 evaluator is untouched; the new
native build uses `out/async-admission-native-001`.

## Next gates

Freeze/commit inputs, build/package full dedicated target with new complete
marker, then repeat resident install/first-frame PASS/selected-running VALID.
Use the independently reviewed physical rig for one quiet probe before repeats.
Never upload an isolated object or old dirty shadow image.

Prepared cache is not displayed. Restore retains saved scalar controls but
restarts frame0; no camera-time continuity. Post-probe `bench` reselects Scene,
so it cannot verify pixels left by restore. Real allocation/fragmentation,
stack, deferred cleanup and displayed async FPS remain unmeasured.
