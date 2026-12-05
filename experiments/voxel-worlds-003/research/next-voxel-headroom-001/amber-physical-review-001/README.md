# Amber003 physical and CI: independent audit

**PASS: 48 closed ABBA cohorts / 4,608 presents, with exact final native software
oracles.** Fresh strict replays exactly reproduce both analyses; independent
interval/FPS/work/memory arithmetic agrees. Original captures are unchanged.
No UART, PIO, shared source, root capture or earlier review was modified.

| Candidate | Fixed N1 / N4 P50 reduction | Ordinary cap-0 P50 reduction | Ordinary cap-0 average FPS |
|---|---:|---:|---:|
| Cache | −0.093% / −0.151% | −1.557% | 18.21690 |
| Math | 5.372% / 5.376% | 4.173% | 19.36575 |
| Worker | 20.143% / 21.258% | 20.426% | 23.07963 |

The ordinary reference averages 18.37079 FPS. Cache regresses P50/P95/P99/max
in both repeats of both profiles; math/worker improve them. Cache's best
ordinary sample is slightly faster despite worse means/tails. Peak alone
does not justify adoption. All 4,608 intervals meet 12 FPS; none reaches 28 FPS.
Fixed windows retain 5,760 contexts, ordinary windows 7,206. All ordinary arms
already use batching and record zero drops/clamps. Their different camera
endpoints have five native keys; fixed work has eight.

Exact source: `d37ada07f373afb637caaf85b8f28df4fee2aa23`, clean tree
`501db7c670e64a313c1cf9c655aed040c8476057d8e8e08def924d14530c6a48`, app
`1abe1bbb7624fb444f15a450f81ab1736612aa851fed24d5bbfb34816bdd735b`.
The 803,856-byte package, retained first-frame self-test and selected/running
VALID slot `0x190000` bind the results. Minimum sampled heap/largest block:
127,276/86,004 B; lifetime minimum 121,444 B; loop/worker stack high-water
minima 4,028/3,452 B remaining. Broader presets, motion, optical refresh,
touch, endurance and extra async allocation remain separate gates.

Reports: [fixed work](FIXED-REVIEW-001.md), [ordinary traces](TRACE-REVIEW-001.md),
[fixed receipt](fixed-review-001/review.json),
[trace receipt](trace-review-001/review.json), and
[standalone fresh-output recalculator](recalculate.py). The helper requires
terminal valid analysis, replays raw/native gates in a fresh directory,
recomputes statistics/repeat directions, and verifies original hashes afterward.
It never writes into captures or opens serial. Both reports give commands.

Both D37 CI workflows completed successfully:
[Foundation qualification](https://github.com/techrote/CYD-VISI0NS/actions/runs/47498948727)
and [Documentation / FX atlas](https://github.com/techrote/CYD-VISI0NS/actions/runs/47498948711).
All five Foundation jobs passed, including sanitizer/gated Amber regressions
and combined owner delivery. [Final connector receipt](ci-final.json) retains
the steps; intermediate receipts preserve their earlier incomplete status.
The ESP32 CI job builds default `cyd`, not the experimental resident image;
root's separate target build/install evidence covers that image. No CI failure,
rerun or source fix was needed. CI is software evidence, not physical timing.
