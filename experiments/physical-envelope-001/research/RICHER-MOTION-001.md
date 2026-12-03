# Richer motion 001: preserve half-rate phase across wraps

**Host qualification: PASS. Physical qualification: not run for this fix.**
The `aperture-spiral` field (local/global ID 9) had a visual discontinuity even
when frame service times were stable. Its second carrier uses `t >> 1` for a
half-rate sine. Masking `t` to 1023 first made that carrier jump from phase 511
back to phase 0 at each wrap. That is approximately a half turn, not a smooth
continuation.

The fix keeps eleven time bits (`t & 2047`) in both coordinate preparation and
the draw function. Individual full-rate sine lookups continue to mask their
indices to 1023. The half-rate lookup therefore advances through its full
1024-entry cycle before the retained time wraps. This changes no precision,
image resolution or quality setting.

## Frozen baseline and independent comparison

The pre-fix source was copied into scratch and compared byte-for-byte with
`src/richer_fields.cpp` inside the preserved candidate-002 `source-inputs.zip`.
Both have SHA-256
`13fd06e2b201ce9bb2f499e4389c672af68661bb23a9eaba4b02d3d2f19ad054`.
The fixed source SHA-256 at qualification is
`bf11cd9280445c12696643dd0f041559be4e2a548f55af15e6b6b84f7c95489e`.
Candidate-001 and candidate-002 packages were not modified.

`tools/richer_motion_check.cpp` links a separately renamed frozen renderer
object alongside the fixed renderer. An independent aperture expression
evaluates both masking rules without the renderer's cache or draw template.
It compares RGB565 output exactly against those expressions, then decodes
adjacent images into RGB8 and calculates mean absolute channel difference.
This visual difference metric is independent of frame-service timestamps.

Default speed is 2. Values below are RGB8 channel differences averaged across
all 230,400 channels in each native 320×240 frame pair:

| Adjacent ticks | Frozen mean difference | Fixed mean difference | Frozen changed pixels | Fixed changed pixels |
| --- | ---: | ---: | ---: | ---: |
| 510 → 511 | 0.649366 | 0.649366 | 20,136 | 20,136 |
| 511 → 512: old phase wrap | 72.299870 | 0.654931 | 76,151 | 20,099 |
| 512 → 513 | 0.676775 | 0.652869 | 20,882 | 20,013 |
| 1023 → 1024: new two-turn wrap | 72.299870 | 0.670378 | 76,151 | 20,642 |
| UINT32_MAX → 0 | 72.299870 | 0.670378 | 76,151 | 20,642 |
| 0 → 1, phase=65408, speed=2 | 72.299870 | 0.654931 | 76,151 | 20,099 |
| 1022 → 1023, phase=64, speed=1 | 72.319948 | 0.464245 | 76,149 | 14,455 |
| 2046 → 2047, phase=64, speed=1 | 72.319948 | 0.467062 | 76,149 | 14,615 |

The old global jump is removed. The fixed distribution still contains isolated
large channel differences: the maximum channel change at 511→512 is 247,
although mean change is 0.654931. Those local cyclic-palette crossings are
recorded honestly; this fix does not claim every individual pixel is smooth.

## Regression coverage

GNU Windows O2 and O3 with `-Wall -Wextra -Werror` passed, as did GNU Windows
`-O2 -fsanitize=undefined -fsanitize-undefined-trap-on-error` for both the old
and fixed renderer objects. The same values above were observed in each build.

The check establishes:

- All eighteen fields match their frozen candidate-002 output at ticks 17 and
  120: 36 byte-exact comparisons.
- All eighteen tick-17 outputs match retained candidate-001 native RGB565 host
  references directly. No PNG re-quantization is used for this check.
- 126 boundary/parameter cases match full frames to 4/8/16-row splits and an
  offset 37×9 rectangle, with output canaries.
- All seventeen other fields remain byte-identical to the old renderer at
  ticks 511, 512, 513, 1023, 1024 and UINT32_MAX: 102 comparisons.
- All eighteen fields freeze across the entire tick domain when speed=0.
- Maximum phase, scale, speed, hue and amount are exercised with tick wrap.

The other half-rate expression is Scene 11's triangular phase term. Its
triangle is periodic modulo 256, so the old 512-step reduction at a wrap was
already an exact multiple of that period. Boolean plane selection in Scene 13
is also invariant under an additional 1024 time steps. Other expressions feed
time through 1024-period sine lookups or 256-period triangles. The direct old
and fixed boundary comparisons independently confirm these invariances for the
sampled cases.

The eighteen surface studies and preserved HQ packs are separate translation
units and are unchanged by this source fix. The integrating build should still
run its full 108-scene host reference checks before packaging.

## Reproduction

From the repository root, extract only the frozen source into scratch:

```powershell
New-Item -ItemType Directory -Force experiments/physical-envelope-001/.work/richer-motion
python -c "import pathlib,zipfile; p=pathlib.Path('experiments/physical-envelope-001'); z=zipfile.ZipFile(p/'evidence/richer-effects-002/source-inputs.zip'); (p/'.work/richer-motion/richer_fields_before.cpp').write_bytes(z.read('src/richer_fields.cpp'))"
```

Then compile the frozen renderer with renamed public symbols and link it with
the current renderer and independent check. Replace `g++` with the local GNU
compiler path as required:

```powershell
g++ -std=c++17 -O3 -Wall -Wextra -Werror `
  -Iexperiments/physical-envelope-001/src `
  -DrenderRicherFields=renderRicherFieldsOld -DricherFieldsName=richerFieldsNameOld `
  -c experiments/physical-envelope-001/.work/richer-motion/richer_fields_before.cpp `
  -o experiments/physical-envelope-001/.work/richer-motion/old.o
g++ -std=c++17 -O3 -Wall -Wextra -Werror `
  experiments/physical-envelope-001/tools/richer_motion_check.cpp `
  experiments/physical-envelope-001/src/richer_fields.cpp `
  experiments/physical-envelope-001/src/hq_tables.cpp `
  experiments/physical-envelope-001/.work/richer-motion/old.o `
  -o experiments/physical-envelope-001/.work/richer-motion/check.exe
./experiments/physical-envelope-001/.work/richer-motion/check.exe `
  experiments/physical-envelope-001/evidence/richer-effects-001/lineup-host
```

The expected final line is:

```text
MOTION_CHECK=PASS,archived_tick17=18,old_new17_120=36,tiling_boundary=126,non_aperture_boundary_unchanged=102,speed0=18
```

This regression evidence should accompany the subsequent candidate-003 target
build. Existing candidate-002 physical timing and images retain their original
provenance and must not be relabelled as physical qualification of candidate 003.
