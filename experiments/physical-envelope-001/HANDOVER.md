# PHYSICAL-ENVELOPE-001 — Luna handover

The current graphics laboratory is installed on COM28. Seven procedural
compositors, ARGB1555, both requested RGB222 coverage interpretations, masked
invert and actual 1/2/4/8 packed 1bpp modifier planes are implemented. Eleven
LCD-GRAM screenshots match their full native reference frames exactly.
The final repeat/endurance checks and offline report replay are complete.
Firmware is idle, COM28 is released and physical work is paused for owner review.
PR10 remains Draft/HOLD.

## Target and exact installed image

- Checkout: `C:\cyd-diviner\CYD-VISI0NS-physical-envelope-001`.
- Branch: `lab/visions-physical-envelope-001`; lab: `experiments/physical-envelope-001`.
- Only COM28 is authorized: ESP32-D0WD-V3 rev3.1, MAC `b8:bb:11:82:b2:24`,
  CH340 VID:PID1A86:7523, USB instance ending `6&3AF0F9CE&0&7`.
- CPU240 MHz, crystal40 MHz, flash4 MiB/40 MHz, JEDECc8:4016.
- ILI9341 configuration: landscape5, SPI2 SCLK14/MOSI13/MISO12/DC2/CS15/BL21,
  writes40 MHz/reads4 MHz, 320x240 RGB565.
- Do not open/reset COM12/16/21/24/27. No audio, networking, PSRAM initialization,
  overclocking, eFuse changes or invasive modifications were used.

| Provenance | Exact value |
| --- | --- |
| Source freeze | `6fcfcf1470aae4e7e2391f145627c8aab01de56e` |
| Source digest | `d136faace0b60c40c7de20b3c447ae7ef69446bde3f3b8c358dac4abe252ed0d` |
| Installed environment | `cyd-lab-o3`, application-only O3 |
| Image bytes | 453488 |
| SHA256 | `defa46cb7a1e567a10c057b9b23b79f0ee683f451e1adf880e699b713300bcdd` |
| Runtime MD5 | `b228bfee0fa8b5eb89b94a55cf97f9d1` |
| Static RAM | 25264 bytes |
| O2 comparison SHA256 | `b071ed4a9e564ed6e84768641839e1a0c8f7f3227bf5205d5cf0f03e5338d135` |

[Build manifest](evidence/build-manifest.json), [frozen archive](evidence/core-masks-image/),
[installed package](package/cyd-lab-o3.zip) and [flash log](evidence/install-graphics-core-masks-o3.log)
bind source, binary and installation. Later documentation commits do not change
these source inputs. Do not substitute a timestamp-changed rebuild into a capture.
The current O2 image is built/native-qualified; current new features were
physically exercised with O3 only. Earlier C7 O2/O3 comparisons remain separate.

PlatformIO6.2.0, espressif32@7.1.3, Arduino ESP32 2.0.17/IDF4.4.7-dirty,
Xtensa GCC8.4.0+2021r2-patch5 and LovyanGFX1.2.32 are pinned. Framework/library
objects remain O2; application-instantiated inline/template code follows app
flags. Whole-library O3 hit a retained compiler internal error.

## Resume after review

```powershell
Set-Location C:\cyd-diviner\CYD-VISI0NS-physical-envelope-001\experiments\physical-envelope-001
.\GO.ps1
```

GO defaults to O3/MODE5/ROWS8 for the original four scenes and MODE3/ROWS8 for
compositors and masks. It runs identity/selfchecks, finite kernel/LCD/frame
comparisons, 420 s compositing, 240 s masks and 600 s original-scene stress, with
final checks, dated raw evidence and analysis. Finite suites add substantial
time. Parameters Profile, Mode, Rows, CompositeMode, CompositeStressSeconds,
MaskStressSeconds and StressSeconds affect execution. Each stress accepts1..7200 s.
The combined launcher was syntax checked; constituent sequences were exercised
separately. GO selects the preserved tested image in evidence/core-masks-image by default, so a fresh checkout does not need .pio build output. Use -Firmware only to select a separately reviewed image; runtime MD5 must still match. GO never flashes. It checks model/profile/exact runtime MD5, holds
DTR/RTS inactive and releases serial after STOP. Close serial monitors first.

A short non-flashing check, using a new output directory:

```powershell
& C:\cyd-diviner\.venv\Scripts\python.exe tools\capture.py --profile O3 `
  --firmware evidence\core-masks-image\firmware-o3.bin `
  --output evidence\luna-resume-check `
  --commands REBOOT 'MODE 3' 'ROWS 8' ID SELFTEST VERIFY COMPCHECK MASKCHECK MEM
```

Keep failed/incomplete receipts and raw events. STOP interrupts stress; finite
commands run synchronously. Future flashing needs manual BOOT/reset entry on
this same CYD and MAC-checking tools/flash.py. Owner permission is COM28-only.

Offline report reproduction never opens serial; use ordinary Python, not -O:

```powershell
& C:\cyd-diviner\.venv\Scripts\python.exe tools\reproduce_reports.py
```

## Read first and practical limits

- [Current graphical results/budgets](GRAPHICS-FINDINGS.md).
- [Initial C7 envelope](FINDINGS.md), separately bound to older binaries.
- [Compositors](COMPOSITING.md), [1bpp bitplane modifiers](MASKS.md),
  [kernel contracts](KERNELS.md), [test suite](TEST-SUITE.md).
- [Next-days roadmap](ROADMAP.md), [research/comments](RESEARCH.md).
- [Eleven actual LCD memory screenshots](evidence/lcd-shots-core/README.md).

C7 passed three boots per selected O2/O3 configuration and a30-minute O3 run
with 56238 frames. This qualifies that image, not the current revision by proxy.
Current qualification has its own receipts/durations. Native O2/O3 ASan/UBSan
oracles cover pixels, rounding, tails, aliases and state ordering. Each target
COMPCHECK covers 2688000 pixels and MASKCHECK1536000 pixels.

Screenshots are controller GRAM readbacks, not camera photos or optical scanout.
Completion FPS includes scheduling/yield. Compute and submission/wait spans are
wall times, not CPU utilization; mask fill is included in compute. Busy-wait is
not idle CPU. No optical tearing or scrolling qualification is claimed. Owner
separately accepted the original static feedback reference.

Two DMA tiles reserve20480 B even atROWS8. Each full mask plane needs9600 B.
Capability heap views overlap. Largest observed contiguous block 110580 B rejected
a153600 B full framebuffer. PSRAM API0 means unavailable/uninitialized here,
not independently verified package absence.

Crypto remains a deterministic-PRNG follow-up only. research/prng-candidate
passes host vectors/sanitizers but is not linked into this image. Hardware
AES/RNG speed, SRAM and setup costs are NOT RUN. Dithering and the owner's
experimental moirémapping/bitplane-shader synthesis remain research/precalculation
until their target experiments run. No automation continues after the pause.

Keep [PR10](https://github.com/techrote/CYD-VISI0NS/pull/10) Draft/HOLD. Do not
merge or modify Foundation/Astra integration. Adopt portable kernels/contracts
without imposing this lab's command architecture.

## Final qualification closeout

Current O3 MODE3/ROWS8 completed COMPSTRESS840:24,693 frames in 840.024446 s, all 7scenes twice; MASKSTRESS240:7,120 frames in 240.024743 s, all 1/2/4/8plane cases. Full postchecks pass. Released internal8bit heap returns to 248,472 B and largest block remains 110,580 B. The8-plane stress minute is roughly 27.8 FPS vs finite 28.572 FPS; cause is unmeasured and the roadmap retains that question.

A separate fresh boot at MODE5/ROWS8 completed original SCENES (120 pipeline samples per scene, about31.25 FPS each), then240 seconds/7,499 frames across plasma/interference/cellular/feedback and all final checks. Released heap again248,472 B/largest110,580 B. [Receipt](evidence/graphics-post-endurance/receipt.json). Feedback working state remains allocated at STRESS_END and is released before the following MEM view; compare like allocation phases.

Final offline reproduction passes:62 complete raw-hash-verified captures bound to 11 preserved images, no incomplete accepted captures. [Replay log](evidence/reproduce-final.log), [audit](evidence/audit-final.json), [graphics resources/qualification](evidence/graphics-qualification-report/report.md). Twenty-one host validator/decoder tests pass normally and under Python -O; native O2/O3 oracles and both builds pass. Current debug ELF/maps are preserved in evidence/core-masks-image/debug-symbols.zip with hashes. These are finite specimen/workload results, not a universal stability guarantee.

The final closeout metadata is evidence/closeout.json:62 accepted captures use7 distinct image hashes, checked against the11-image preserved catalog. Preparation diagnostics remain separate. Research provenance and host tool versions are also recorded there.
