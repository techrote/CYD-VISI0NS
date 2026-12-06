# PR #29 mergedown reconciliation — 2026-12-06

Reconciliation source commit: `fc55d70d312b0831af0f7197eace0b3bad8a04c3`.

This receipt records the deliberate convergence of the cumulative Stormglass/performance branch with independently reviewed PRs #28 and #30–#36.

## Mainline scene contract

Atlas, Strata, Volume, Kinetic, Aether, Hydrosphere, Nimbus and Radiance remain ordinary mainline catalogue entries. The temporary `VISIONS_PR_SCENES_028_036` registration wrappers used for isolated comparison have been removed from their production sources, registry metadata, factory indexes and default qualification tests.

The legacy define remains available only for retained benchmark/research tooling compatibility.

## Batch projection contract

The reviewed exact batching changes are retained for those eight scene implementations. Every supplied fixed-step context still advances simulation state; only intermediate cached projections are omitted, followed by one final projection. Default ESP32 `batch_updates` remains disabled unless explicitly selected.

## Donor authority

The independently merged donor versions of the population registry qualification and current evaluator/gallery tooling are authoritative over stale copies that predated the scene expansions.

## Experimental boundaries

Stormglass LMN, Amber003, async-admission and async-display remain behind their existing dedicated compile-time/PlatformIO experiment gates. This reconciliation does not promote them into the default firmware configuration.

## Qualification scale

The broad native correctness/sanitizer job is allowed 90 minutes and the generic visual/gallery job 60 minutes. Focused test limits remain unchanged. This corrects the obsolete 20-minute whole-job ceiling that cancelled later cumulative scene runs despite successful preceding tests.

The resulting exact head must pass hosted qualification before merge. Physical claims remain bound to their original retained evidence and are not broadened by this reconciliation.
