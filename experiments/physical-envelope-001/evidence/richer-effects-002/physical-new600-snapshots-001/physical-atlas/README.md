# Physical richer-effects atlas

**PASS** — 36/36 requested scenes captured; campaign state `complete`.

These images are native 320×240 LCD controller GRAM readbacks, not photographs. The contact sheet preserves each image at native size and places labels outside it. A static readback establishes pixel output, not animation quality or optical panel cadence.

![Native LCD GRAM contact sheet](atlas-36-lcd-gram.png)

Source firmware SHA-256: `70493ac8d9136df384b106c5d18f1e4b1e821fb5176f3c8fd74b6483ddab9648` (verified against retained app image).

Each captured raw image, FNV-32, PNG, PNG pixel conversion and metadata hash is checked. Every displayed image must also match a receipt snapshot entry and a complete, checksum-verified SNAP block in raw serial. Running captures retain only completed blocks; inflight tails and images without established membership remain pending. A byte-exact host comparison is performed only when the capture's receipt has the full default Rich parameters and its snapshot tick equals the reference tick. Other settings are reported as skipped.

Host comparisons: {'PASS': 36}. Full hashes and mismatch pixel counts: [comparison-report.json](comparison-report.json).

| ID | Scene | Frame | LCD RGB565 SHA-256 | Host comparison |
| ---: | --- | ---: | --- | --- |
| 0 | [silk-lagoon](../snapshots/scene-0-kernel-2-tick-17.png) | 17 | `55e646eaadd6aeb89e13735692e29e0c633547b751a95ff884f2b7fc5d9f663a` | PASS |
| 1 | [iridescent-chevron](../snapshots/scene-1-kernel-2-tick-17.png) | 17 | `93ae90cbdac29e24ddf1bf9937fb001d39c5216456acf5a6f20e17a3ee2b306d` | PASS |
| 2 | [velvet-caustics](../snapshots/scene-2-kernel-2-tick-17.png) | 17 | `26408e7643e55cdf775d62fbef58928a65b0300a45a0fd595dae4c1672a59277` | PASS |
| 3 | [woven-titanium](../snapshots/scene-3-kernel-2-tick-17.png) | 17 | `b38bdd824a7632cb4cd5313366031e6f77c03566e0a62339f7dc45d2cae528fd` | PASS |
| 4 | [prism-macrocells](../snapshots/scene-4-kernel-2-tick-17.png) | 17 | `850651685c839bc3f230574cc81e7886d3cc16d8e5fd819e7d3098224d174a99` | PASS |
| 5 | [lenticular-folds](../snapshots/scene-5-kernel-2-tick-17.png) | 17 | `1639afbf364ff83ef6597a1804a9f979a8399f435e42a6c2009262628b7f7de2` | PASS |
| 6 | [contour-aurora](../snapshots/scene-6-kernel-2-tick-17.png) | 17 | `b5042ef10a9f8ccf0eb9dfbf44bbd27bd81f27ab3c4cc9e2da3f4767f751e7de` | PASS |
| 7 | [diamond-veins](../snapshots/scene-7-kernel-2-tick-17.png) | 17 | `9216f18e117d30259935a4dfb920f14a71e9c949c0bfa9f760b0fade5ec6b061` | PASS |
| 8 | [liquid-tartan](../snapshots/scene-8-kernel-2-tick-17.png) | 17 | `c175e1fa38f5af16e829dd67c3c7074b27b9afc64b58c2ac42824615ca94dd14` | PASS |
| 9 | [aperture-spiral](../snapshots/scene-9-kernel-2-tick-17.png) | 17 | `025b90f57f429d777129d65d0ffd1666a5683cb9beb4ddf8d441755cf5515e4c` | PASS |
| 10 | [concentric-membrane](../snapshots/scene-10-kernel-2-tick-17.png) | 17 | `5fc050d6fcacad077538ab3b6028465f9c9760d0b8ea12049e97a356bf99c363` | PASS |
| 11 | [phase-crystals](../snapshots/scene-11-kernel-2-tick-17.png) | 17 | `231317d78b8f8cbca0177e3aa7c9d6ec2fb4156296d2d26305de119a6c8f750a` | PASS |
| 12 | [ribbon-garden](../snapshots/scene-12-kernel-2-tick-17.png) | 17 | `063a82a95de3280c8acf95b79c36366f09f2483205c7a3dd197916c884b4cb8e` | PASS |
| 13 | [magnetic-weave](../snapshots/scene-13-kernel-2-tick-17.png) | 17 | `434dece9442f3782142858a9ecb2605f5ba9e3c40c0f95feb5b827f6f69ee924` | PASS |
| 14 | [relief-chrome](../snapshots/scene-14-kernel-2-tick-17.png) | 17 | `bcd90e4abe2737bcb11f49fd70fbded0a6ae148e4d3abc1f87cac771746c7bd3` | PASS |
| 15 | [opal-dunes](../snapshots/scene-15-kernel-2-tick-17.png) | 17 | `6dac664310cfbb72baf35fd7359256b488bccd0c0f6a1fddeec3ac120cde618f` | PASS |
| 16 | [ember-brocade](../snapshots/scene-16-kernel-2-tick-17.png) | 17 | `8a24d95d7b2df9d318266370156ec4ce1eab934cab3f3bac802eb9bc7feeed18` | PASS |
| 17 | [chromatic-petals](../snapshots/scene-17-kernel-2-tick-17.png) | 17 | `dd40a2b3381b92574abfc037eba2343f52b7e21c0dadcd073626792a88d68341` | PASS |
| 18 | [liquid-glass](../snapshots/scene-18-kernel-2-tick-17.png) | 17 | `c1f55d3ce1bd2f42262dbfdc664ccd058ba5502fce5901b24138518dade95da1` | PASS |
| 19 | [abyss-caustics](../snapshots/scene-19-kernel-2-tick-17.png) | 17 | `6f06eedc8cc0aa376183f0c5642b630b7ea39a90cda146676ec11925e25f9d55` | PASS |
| 20 | [opal-silk](../snapshots/scene-20-kernel-2-tick-17.png) | 17 | `b7ee7ffa32098e02e1372547a5ea5f6257bf4e11edeb687d227f17302e30759a` | PASS |
| 21 | [molten-chrome](../snapshots/scene-21-kernel-2-tick-17.png) | 17 | `1ec45fd93cc8314a460b8fd4fe9a271cd198a3eb469218179a4b783c4644b438` | PASS |
| 22 | [petrol-marble](../snapshots/scene-22-kernel-2-tick-17.png) | 17 | `f3a6da6fa6a276b73530c8c1113985fc6fdd37c893d67a7dc148d924f1df2c1f` | PASS |
| 23 | [cobalt-eddies](../snapshots/scene-23-kernel-2-tick-17.png) | 17 | `1cb7fe1172e64e66f7ecf3274474b4844cbdce066d2c317e8cf82c918f482fd9` | PASS |
| 24 | [aurora-volume](../snapshots/scene-24-kernel-2-tick-17.png) | 17 | `836ce527923c06445c58d3dd16a6a53a678ddedd99fa4605f0c0d803e103fa07` | PASS |
| 25 | [jade-cells](../snapshots/scene-25-kernel-2-tick-17.png) | 17 | `147a3f323beb6e953923d7f7c99e7f81c333f3ef9db10c9f44ac84d40a6a77fe` | PASS |
| 26 | [ember-continents](../snapshots/scene-26-kernel-2-tick-17.png) | 17 | `685647991591d421ae2fb3309447ea99e768cc468deb9f943b0386ab2e5b2370` | PASS |
| 27 | [glacial-fracture](../snapshots/scene-27-kernel-2-tick-17.png) | 17 | `c17d2a077ece271a03bcf907530292fb8d01e0e7db3797e842961d948cf3b60b` | PASS |
| 28 | [velvet-smoke](../snapshots/scene-28-kernel-2-tick-17.png) | 17 | `452d7152465d798d4d91532ac7372f929cdded482e0b3476140f0da91e19c5fc` | PASS |
| 29 | [steam-organza](../snapshots/scene-29-kernel-2-tick-17.png) | 17 | `37ecfbe29d7c4dc722aa9d5b2b8896f35f5fb3657373711c1fcd3e6db19d93fe` | PASS |
| 30 | [copper-braid](../snapshots/scene-30-kernel-2-tick-17.png) | 17 | `dfd263c27ad324f5fa10cb6a11d87066eda1046ae0c2024822cde41dddb0848b` | PASS |
| 31 | [mercury-tide](../snapshots/scene-31-kernel-2-tick-17.png) | 17 | `8949c20b86dfb666cbcf70f28f5b1f1b68f7f393594e847bd655c138bfb331a7` | PASS |
| 32 | [pearl-shell](../snapshots/scene-32-kernel-2-tick-17.png) | 17 | `76ea9f08de506d3338adea35a6ec74405bf1560968e48fdf5bca8b2896e7e609` | PASS |
| 33 | [acid-pools](../snapshots/scene-33-kernel-2-tick-17.png) | 17 | `c13cbedb9ad7090a4fa99279970f658e479b5e691c53215b7f94670e2425d474` | PASS |
| 34 | [solar-convection](../snapshots/scene-34-kernel-2-tick-17.png) | 17 | `8d34240fcbdd9ed1f18f7e7369e071c864e5527f961e0eae7691074dce7720bf` | PASS |
| 35 | [biolum-current](../snapshots/scene-35-kernel-2-tick-17.png) | 17 | `a435785299beb5d7bf1eac4f4fa68b899e47f519b38d8457e27c64e83817ac98` | PASS |

Capture [receipt](../receipt.json), source [host references](../../../richer-effects-001/lineup-host/frames-manifest.json). Rerun this tool as snapshots accumulate; no ports are opened.
