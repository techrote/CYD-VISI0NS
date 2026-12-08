# Closed WANDER bridge evidence

Read [PHYSICAL-RESULTS-001.md](PHYSICAL-RESULTS-001.md) for the bounded trial
outcomes and [publication-index-002.json](publication-index-002.json) for the
machine-readable inventory, including hashes for both session receipts and raw
UART logs. The index preserves the original 17-file package inventory and adds
the source-preservation archives and closed physical evidence.

`artifact-index.json` and `checksums.sha256` remain unchanged package-time
history. In particular, the old `physical_board_tested: false` field describes
that package-time snapshot; see the new index for the later completed trials.

The evidence supports only WANDER pending first-frame startup and two returns
to the retained VISIONS source244 App0: one via serial `b`, and one via an
adapter-driven 100 ms RTS reset. It does not qualify gameplay, exploration or
FPS, physical touch, visual presentation, save recovery, or endurance. The
partition-table digest is device-side evidence, not a host flash readback.

For the complete closed packet, consult the index paths from this folder:
`trial-b-001/`, `trial-rts-001/`, `source-preservation-002.json`,
`raw-build-inputs.zip`, and `source-history.bundle`.

Verify the new publication references with
[`publication-checksums-002.sha256`](publication-checksums-002.sha256); it
supplements the original package-time checksum list without replacing it.
