# Finite async display source integration

This checkpoint applies the independently reviewed finite display overlay to
the resident-updater worktree. It has not been flashed. COM28 still runs source
`3c8744f8eab50fea86a4654105c34ef2fd539aea` and its admission-only image.

`integration-source-001.json` binds the frozen patch and the 26 applied files;
their bytes match after CRLF/LF normalization. The additional fingerprinted
`src/platform/esp32/async_display/lineage.json` records adoption provenance.
Fresh focused native qualification passes 16/16 in `native-tests-001.log`.
`host-replay001/results.json` records the actual controller/main replay:
27 controller cases, 111 displayed software frames, 27 restores and eight
failure branches. These are host results, not physical overlap or FPS evidence.

The next source task is the owner's requested review, integration and physical
benchmark of scenes from PRs 28, 30, 31, 32, 33, 34, 35 and 36. The display
experiment remains separately gated and is not required by that scene lane.
Preserve this checkpoint and the installed admission image's evidence.
