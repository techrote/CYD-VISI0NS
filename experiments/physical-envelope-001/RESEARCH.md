# Follow-up investigations

Requested subagent findings are conversation comments on
[Draft/HOLD PR10](https://github.com/techrote/CYD-VISI0NS/pull/10). They distinguish
physical measurements, static/documented capability, and **NOT RUN** proposals.

| Investigation | Repository comment | Scope |
| --- | --- | --- |
| LX6-DSP | [Findings](https://github.com/techrote/CYD-VISI0NS/pull/10#issuecomment-7287495130) | MAC16, fixed-point, packed pixels, Boolean Life and assembly candidates |
| LX6-FPU | [Findings](https://github.com/techrote/CYD-VISI0NS/pull/10#issuecomment-7287719812) | Scalar FPU, measured oscillator/fields, unmeasured instruction latency and iterative-math proposals |
| DUALCORE | [Findings](https://github.com/techrote/CYD-VISI0NS/pull/10#issuecomment-7287770151) | Work partition, next-state prefetch, contention and independently checked pooled results |
| DMA-PIPELINE | [Findings](https://github.com/techrote/CYD-VISI0NS/pull/10#issuecomment-7287823970) | Tile geometry, asynchronous source typing, conversion blocking, SPI limits and buffer scheduling |
| TFT-OFFLOAD | [Findings](https://github.com/techrote/CYD-VISI0NS/pull/10#issuecomment-7287918350) | Controller-native scrolling, rotation constraints and partial updates |
| EXOTIC-COMPUTE | [Findings](https://github.com/techrote/CYD-VISI0NS/pull/10#issuecomment-7288127937) | AES/SHA/RSA/RNG capabilities, fixed-function constraints and proposed graphical mappings |
| MEMORY-ARCHITECTURE | [Findings](https://github.com/techrote/CYD-VISI0NS/pull/10#issuecomment-7288234495) | IRAM placement, cache behavior, alignment and bandwidth |
| LUT-CONTROL | [Findings](https://github.com/techrote/CYD-VISI0NS/pull/10#issuecomment-7288694143) | Hardware multiplication for parameter interpolation, palette effects and control batches |
| DITHERING | [Findings](https://github.com/techrote/CYD-VISI0NS/pull/10#issuecomment-7290649757), [design note](research/DITHERING.md) | Ordered/blue-noise/diffusion candidates, source-format contracts, tile/worker state and next-session qualification; NOT RUN |
| BITPLANE-SHADERS | [Findings](https://github.com/techrote/CYD-VISI0NS/pull/10#issuecomment-7291020559), [design/precalculation](research/BITPLANE-SHADERS.md) | Ordered Boolean modifiers; exact host-verified 2KB/4KB channel LUT candidates, sampling critique; target NOT RUN |
| MOIREMAPPING | [Findings](https://github.com/techrote/CYD-VISI0NS/pull/10#issuecomment-7291289443), [three-round host study](research/MOIREMAPPING.md) | User-proposed synthesis, exact aliases, Boolean demodulation, phase averaging, supersampled controls and temporal differences; no Moiré-specific target run |

The dual-core reviewer hash-verified relevant O2/O3 MODE2/3/5 captures and all six
selected repeat captures. Direct aggregation matched pooled medians, means and
counts. The DMA reviewer matched relevant installed LovyanGFX files to tag1.2.32,
commit `e2cc321544fd4e2b6d02f613f3b8555210d2c690`, after newline normalization.

Two independent ESP-DSP reviews are preserved in
[ESP-DSP-APPLICABILITY.md](ESP-DSP-APPLICABILITY.md) and
[research/ESP-DSP-STATIC-REVIEW.md](research/ESP-DSP-STATIC-REVIEW.md).
No ESP-DSP candidate was added to or benchmarked by the lab firmware.

Upstream inspected commit `3c8ac0fdfec83740b783e200862c8d0c056de0ad` is distinct
from v1.8.2 at `7a0f3edf86dd530f7a7f42a4b54eb04a0cd57384`. The installed SDK
bundles `9b4a8b42b98f2f7cd614e47bb4d159acbe500bee`; match its headers and archive
ABI. A linker LOAD entry does not prove all archive functions are present/called.
Classic `_ae32`, S3 `_aes3` and P4 `_arp4` implementations are different targets.
Upstream cycle benchmarks exclude this lab's display, RTOS and conversion work.

Longer separable filters, phase-continuous oscillators, temporal biquads, geometry
and spectral fields are bounded follow-on candidates, requiring numeric oracles
and complete-frame timing. Current Boolean Life and RGB565 lane blend already
suit portable integer operations. Static concerns and alignment/rounding/tail
contracts in the reviews were not physically reproduced on the CYD.
