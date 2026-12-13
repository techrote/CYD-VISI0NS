# Vault Expansion #38 · COM14 stock 40 MHz

Application-only install of source `4345d25513edc88698c50f9f855a6c9c3b0607a9`. The compatible blob SHA-256 is `f4b09cc763322f7ce2e314e9297139d22d1d17d13ecb41702844152c00a98273`, 968,704 bytes. ROM identification, selected app0, prior resident image and live partition map matched the guard. Readback MD5 `010a19fc689a56cc164b98171e23cf4f`; bootloader, partition table, NVS and OTA data unchanged through the flash. No full backup taken per owner instruction. COM13 not reset or flashed. Exact hosted app vs compatible-build details are in the [reconciliation preflight](https://github.com/techrote/CYD-VISI0NS/blob/d6af0a815389d24397caf39cfbbeecdc4498c1e9/docs/RENDERER-EVIDENCE-2026-12-13.md#com14-app-only-preparation).

Runtime confirmed: classic ESP32, native 320×240, LCD 40 MHz, CPU 240 MHz, flash 40 MHz. Eight windows of 48 timed frames after 30 warmups each, 384 timed frames total; 8-row windows, full-screen transfer, no cap/HUD/damage, one fixed simulation step per present. Column notation: row rendering / projection compute worker.

| Scene:preset | Parallel / compute | Presents/s | Median ms | P95 ms | End hashes |
|---|---:|---:|---:|---:|---|
| vault-depths:0 | 0/0 | 8.743 | 114.104 | 115.143 | reference |
| vault-depths:0 | 1/0 | 8.743 | 114.118 | 115.143 | exact |
| vault-kinetic-machina:1 | 0/0 | 7.498 | 133.856 | 136.937 | reference |
| vault-kinetic-machina:1 | 1/0 | 7.500 | 133.798 | 136.906 | exact |
| vault-dynamic-expeditions:2 | 0/0 | 7.999 | 128.603 | 130.308 | reference |
| vault-dynamic-expeditions:2 | 1/0 | 8.002 | 128.603 | 130.336 | exact |
| vault-kinetic-machina:1 | 1/0 | 7.500 | 133.797 | 136.903 | reference |
| vault-kinetic-machina:1 | 1/1 | 12.063 | 83.049 | 84.620 | exact |

The dual row renderer alone did not materially improve these scenes. Shutter Reactor `vault-kinetic-machina:1` at the same row settings: enabling the projection worker cut median complete interval by **37.9%**, raised observed present rate **7.500→12.063/s**, and retained the same final state/frame hash. This is a matched sample, not a production setting change. Minimum heap 128,428 B across worker runs, largest free block 86,004 B, loop stack watermark 4,092 B; worker watermark 3,232 B at projection-on. No unexpected serial commands or telemetry drops.

No hands-on touch during the run. The status maximum poll gap reached 487,939 µs over the lifetime of the capture, including scene changes; zero logged queue drops does not qualify touch response. No optical refresh or endurance qualification. Owner panel/touch acceptance and default promotion remain separate. [Sanitized interval rows](samples.json) and [compact per-window result](summary.json) contain no board identifiers.
