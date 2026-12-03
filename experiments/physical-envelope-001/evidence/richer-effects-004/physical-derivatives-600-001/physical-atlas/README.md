# Physical richer-effects atlas

**PASS** — 6/6 requested scenes captured; campaign state `complete`.

These images are native 320×240 LCD controller GRAM readbacks, not photographs. The contact sheet preserves each image at native size and places labels outside it. A static readback establishes pixel output, not animation quality or optical panel cadence.

![Native LCD GRAM contact sheet](atlas-6-lcd-gram.png)

Source firmware SHA-256: `5925309058dff7abb1dda5fc644e9803363117658bcb81f647667b0acb3e5294` (verified against retained app image).

Each captured raw image, FNV-32, PNG, PNG pixel conversion and metadata hash is checked. Every displayed image must also match a receipt snapshot entry and a complete, checksum-verified SNAP block in raw serial. Running captures retain only completed blocks; inflight tails and images without established membership remain pending. A byte-exact host comparison is performed only when the capture's receipt has the full default Rich parameters and its snapshot tick equals the reference tick. Other settings are reported as skipped.

Host comparisons: {'PASS': 6}. Full hashes and mismatch pixel counts: [comparison-report.json](comparison-report.json).

| ID | Scene | Frame | LCD RGB565 SHA-256 | Host comparison |
| ---: | --- | ---: | --- | --- |
| 108 | [aurora-throne](../snapshots/scene-108-kernel-2-tick-17.png) | 17 | `9c9531278d418a95774f78aa8bed086f59f5b7447b9f51c74dc36247be834f89` | PASS |
| 109 | [ecliptic-crown](../snapshots/scene-109-kernel-2-tick-17.png) | 17 | `cd85c39456c43ddfe0e2ea65016d12dc3d0c876efaec1b6913dfe8c59aff22f7` | PASS |
| 110 | [ringed-world](../snapshots/scene-110-kernel-2-tick-17.png) | 17 | `3584b4da3dbff6936eba4b8c1a9f0df3cc3637969d0f10659afd500091fd8d20` | PASS |
| 111 | [supercell-strike](../snapshots/scene-111-kernel-2-tick-17.png) | 17 | `b94d45eb3adc59052b1ec5e3b76e2af139374d3c03165bd12114fb25c6b7e82d` | PASS |
| 112 | [lensing-crown](../snapshots/scene-112-kernel-2-tick-17.png) | 17 | `27840358824b3efb1806158267d945e36c2cd7f6cd500a4bcf3cdf1729e77072` | PASS |
| 113 | [silkstorm-vortex](../snapshots/scene-113-kernel-2-tick-17.png) | 17 | `f0dfebaacba98c8b7c02f10534e640ecf85f0d374b3152219190fa9f39d9a3b9` | PASS |

Capture [receipt](../receipt.json), source [host references](../../lineup-host/frames-manifest.json). Rerun this tool as snapshots accumulate; no ports are opened.
