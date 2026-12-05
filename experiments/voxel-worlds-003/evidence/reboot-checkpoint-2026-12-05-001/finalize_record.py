"""Consolidate closed comparison evidence into reboot documentation; no UART."""
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
EVIDENCE = HERE.parent


def read(path):
    return json.loads(path.read_text(encoding='utf-8'))


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def write(path, content):
    for before, after in (
        ('The986112 B', 'The 986,112 B'), ('CPU240/LCD40', 'CPU 240/LCD 40'),
        ('native320', 'native 320'), ('source244', 'source 244'), ('source7d', 'source 7d'),
        ('all72', 'all 72'), ('All72', 'All 72'), ('all34', 'all 34'), ('All34', 'All 34'),
        ('all144', 'all 144'), ('All144', 'All 144'), ('all209', 'all 209'), ('All209', 'All 209'),
        ('treeab697', 'tree ab697'), ('SHA256a6bd', 'SHA256 a6bd'), ('MACb8:', 'MAC b8:'),
    ):
        content = content.replace(before, after)
    path.write_text(content, encoding='utf-8', newline='\n')


def replace_section(path, start, end, body):
    text = path.read_text(encoding='utf-8')
    a = text.index(start)
    b = text.index(end, a)
    write(path, text[:a] + body + '\n\n' + text[b:])


def main():
    comparison = EVIDENCE / 'pr-scenes-batch-comparison001'
    integration = EVIDENCE / 'pr-scenes-batch-integration001'
    smoke_path = comparison / 'smoke-analysis-001/analysis.json'
    fixed_path = comparison / 'fixed-analysis-001/analysis.json'
    runtime_path = integration / 'selected-runtime-001/results.json'
    smoke, fixed, runtime = map(read, (smoke_path, fixed_path, runtime_path))
    assert smoke['outcome'] == fixed['outcome'] == 'TIMING_AND_NATIVE_EVIDENCE_VALID'
    assert (smoke['cohorts'], smoke['samples']) == (2, 192)
    assert (fixed['cohorts'], fixed['samples']) == (32, 3072)
    assert runtime['outcome'] == 'AUDITION_CONFIGURED_AND_ADVANCING'
    assert smoke['package'] == fixed['package'] == runtime['package']
    assert fixed['installation'] == runtime['installation']
    pairs = fixed['comparisons']
    assert len(pairs) == 8
    assert all(p['final_steps_off'] == p['final_steps_on'] == [504, 504] for p in pairs)
    reductions = [p['interval_p50_off_to_on_reduction_percent'] for p in pairs]
    assert min(reductions) > 0
    table = ['| Pack / representative | Batch off P50 ms | Batch on P50 ms | Reduction |',
             '| --- | ---: | ---: | ---: |']
    for p in pairs:
        table.append(f"| PR{p['donor_pr']} `{p['scene']}` P{p['preset']} | "
                     f"{p['interval_p50_off_mean_us']/1000:.3f} | "
                     f"{p['interval_p50_on_mean_us']/1000:.3f} | "
                     f"{p['interval_p50_off_to_on_reduction_percent']:.2f}% |")
    table = '\n'.join(table)
    on_groups = [g for g in fixed['groups'] if g['batch_updates'] is True]
    resource_text = (
        f"Across these32 cohorts, sampled free heap/largest-block minima are "
        f"{min(g['min_heap_free'] for g in fixed['groups']):,}/"
        f"{min(g['min_largest_block'] for g in fixed['groups']):,} B. "
        f"Batch-on cohort average FPS spans {min(g['average_fps'] for g in on_groups):.3f}–"
        f"{max(g['average_fps'] for g in on_groups):.3f}. "
        f"P95 improves in {sum(p['interval_p95_on_max_us'] < p['interval_p95_off_max_us'] for p in pairs)}/8 "
        f"representatives and worst interval in "
        f"{sum(p['interval_max_on_max_us'] < p['interval_max_off_max_us'] for p in pairs)}/8. "
        "Per-cohort phase distributions and sample thresholds remain in groups.csv; "
        "nested phase medians must not be added as independent critical-path components.")
    result_text = (f"The installed source244 image passes **32 ABBA cohorts / 3,072 measured frames** "
                   f"across eight baseline-selected representatives. Equal N4 complete-interval P50 "
                   f"falls **{min(reductions):.2f}–{max(reductions):.2f}%**. All modes retain the same "
                   "504-step native final image/state endpoint. This is a same-image fixed-work "
                   "comparison; the new all72 ordinary playback is deferred.")
    batch_report = ('# Exact batching physical comparison\n\n' + result_text + '\n\n' + table + '\n\n' + resource_text +
                    '\n\nThe initial smoke adds two cohorts /192 samples and two native final pairs. '
                    'The closed total is34 cohorts /3,264 measured samples /34 final pairs. '
                    'Each cohort has30 warmup presents and96 measured presents, four supplied '
                    'contexts per present. Off/on/on/off gives two observations per mode for each '
                    'representative. The selected representatives are the slowest fixed-N1 P50 '
                    'entry per PR; this is not the distribution of all72 presets.\n\n'
                    'The optimization retains every supplied context and dynamic update, skipping '
                    'only intermediate image projection. No quality, native resolution, camera, '
                    'clock or display transport changed. Software endpoint/native equivalence '
                    'does not prove optical cadence or every intermediate panel frame.\n\n'
                    '[Strict fixed analysis](fixed-analysis-001/analysis.json), '
                    '[all comparisons](fixed-analysis-001/comparisons.csv), '
                    '[phase/resource groups](fixed-analysis-001/groups.csv), '
                    '[smoke analysis](smoke-analysis-001/analysis.json), '
                    '[fixed raw capture](fixed-run-001/results.json), '
                    '[fixed source freeze](fixed-tools-001/receipt.json), '
                    '[native endpoints](fixed-oracles-001/manifest.json).\n')
    report_path = comparison / 'PHYSICAL-RESULTS-001.md'
    assert not report_path.exists()
    write(report_path, batch_report)
    comparison_readme = comparison / 'README.md'
    text = comparison_readme.read_text(encoding='utf-8')
    write(comparison_readme, text.replace('# PR scene batch optimization comparison\n',
        '# PR scene batch optimization comparison\n\n'
        '**CLOSED:** [physical results](PHYSICAL-RESULTS-001.md) pass34 cohorts/3264 samples '
        'including smoke. All final software/native pairs match. All72 ordinary-enabled '
        'and optional ordinary ABBA are deferred until after the owner resumes.\n', 1))

    state = ('## Current image and owner-requested pause — 2026-12-05\n\n'
        'Physical testing is closed for the computer reboot. COM28 is released. The mission '
        'CYD/MAC `b8:bb:11:82:b2:24` runs clean source '
        '`244194ff7912dbb7edfe845def887e81677a584f`, input tree '
        '`ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b`, '
        'app SHA256 `a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da`. '
        'The986112 B app is selected/running VALID at0x10000, with retained first-frame PASS. '
        'Linked program/static RAM985753/42876 B; slot headroom586752 B. CPU240/LCD40 MHz, '
        'native320×240, noPSRAM, appO3/dependenciesO2. Native64/64 and target builds pass; '
        'all209 inputs and all8 linked overrides are audited. '
        '[Exact integration](../experiments/voxel-worlds-003/evidence/pr-scenes-batch-integration001/README.md).\n\n'
        + result_text + '\n\n'
        '[Comparison evidence](../experiments/voxel-worlds-003/evidence/pr-scenes-batch-comparison001/PHYSICAL-RESULTS-001.md) '
        'includes raw UART and prelaunch/post-run source snapshots; smoke adds192 samples. '
        'All34 final software/native pairs match.\n\n'
        'The historical source7d baseline is fully closed:144 cohorts/13824 samples/all144 final '
        'pairs PASS. FixedN1 preset averages10.812–21.740 FPS; ordinary accumulator '
        'averages3.764–12.469 FPS, with12262 measured dropped steps. These are separate '
        'workloads, not equal-work A/B. '
        '[Canonical baseline/atlases](../experiments/voxel-worlds-003/evidence/pr-scenes-028-036-physical001/report-baseline001/report-002/REPORT.md).\n\n'
        'Final liveness control leaves Aurora Fjords (`atlas-celestial` P0/palette2), '
        'batch1/prepare1/compute1/parallel1, window16, cap30, benchsteps1, HUDoff/damageoff, '
        'params(.5,.5), horizonauto, pausedfalse; its App step advances. This is a control '
        'observation, not a new FPS result. Runtime choices are volatile; power-on defaults '
        'remain Amber003 worker with batchoff. '
        '[Final status](../experiments/voxel-worlds-003/evidence/pr-scenes-batch-integration001/selected-runtime-001/results.json).\n\n'
        'The [reboot checkpoint](../experiments/voxel-worlds-003/evidence/reboot-checkpoint-2026-12-05-001/README.md) '
        'indexes all recent work and negatives. Resume only when the owner requests it, '
        'starting with non-reset source/tree/VALID identity; no BOOT/RESET is needed for '
        'resident application updates. Finite async display and Lumen Marsh remain unflashed. '
        'Optical cadence, broader controls/routes, physical touch and endurance remain separate.')
    replace_section(ROOT/'docs/CURRENT-STATE.md', '## Current PR28/30', '## Previous allocation-probe', state)

    handover = ROOT/'experiments/voxel-worlds-003/serial-ota-prototype/LUNA-HANDOVER.md'
    old_handover = handover.read_bytes()
    archive = HERE/'handover-before-wrap.md'
    assert not archive.exists()
    archive.write_bytes(old_handover)
    pointer = ('## Current resumption pointer — PAUSED 2026-12-05\n\n'
        'Owner requested comprehensive recording and a stop before reboot. All physical '
        'runs are closed, COM28 released, and no testing should resume automatically. '
        'Read [the reboot checkpoint](../evidence/reboot-checkpoint-2026-12-05-001/README.md) '
        'and [current board record](../../../docs/CURRENT-STATE.md) first.\n\n'
        'Installed source244194ff7912/treeab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b, '
        'app a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da, '
        '986112 B, selected/running0x10000 VALID, first-frame PASS. No reflash is needed. '
        'Mission COM28/MACb8:bb:11:82:b2:24; root is sole hardware owner; '
        'open serial with DTR=RTS=false. New subagents use Luna/max, offline only.\n\n'
        + result_text + '\n\n'
        'Original baseline144 cohorts/13824 samples/all144 finalpairs PASS; new candidate '
        'smoke2+fixed32/3264 samples/all34 finalpairs PASS. Exact source fingerprints, raw '
        'UART, native pixels, freezes, analyses and negative attempts are retained. '
        'Final runtime is AuroraFjords p0/palette2, batch1/prepare1/compute1/parallel1, '
        'window16/cap30/benchsteps1/HUDoff/damageoff, params(.5,.5)/horizonauto/unpaused '
        'and advancing. Power-on still defaults to Amber003 worker/batchoff.\n\n'
        'On owner resume: non-reset full status/OTA preflight first, then run '
        '`ordinary-enabled` through evidence/pr-scenes-batch-comparison001/run_frozen_capture.py '
        'with fresh output/freeze directories. Use the installed app-only package and '
        'retained install in evidence/pr-scenes-batch-integration001. Generate actual-final-step '
        'native references only after capture closes, using out/pr-scenes-batch-native001/Release/visions.exe; '
        'then strict analyze and peer replay. This native executable records dirty=true '
        'from unrelated host changes; target inputs remain clean and full commit/tree mustmatch. '
        'Existing smoke-oracles001 and smoke-run001 are immutable negative evidence. '
        'Do not reuse their paths. Native source7d evaluator must remain untouched.\n\n'
        'Full72 ordinary batching, optional ordinary ABBA, routes/motion, optical cadence, '
        'endurance and finite async displayed overlap are deferred. Keep Draft/HOLD PR29; '
        'donor PRs and main were not merged during this lane. '
        'The pre-wrap operational pointer is preserved in '
        '[handover-before-wrap.md](../evidence/reboot-checkpoint-2026-12-05-001/handover-before-wrap.md). '
        'All operational statements below are historical and superseded.\n')
    replace_section(handover, '## Current resumption pointer', '## Historical checkpoint archive', pointer)
    brief = ('### Closed exact-batching comparison and reboot pause\n\n' + result_text +
             '\n\nTesting is paused at the owner’s request, with COM28 closed. '
             '[Matched results](experiments/voxel-worlds-003/evidence/pr-scenes-batch-comparison001/PHYSICAL-RESULTS-001.md) '
             'and the [checkpoint](experiments/voxel-worlds-003/evidence/reboot-checkpoint-2026-12-05-001/README.md) '
             'retain the complete restart record.\n\n')
    path = ROOT/'README.md'
    text = path.read_text(encoding='utf-8')
    write(path, text.replace('### Previous allocation study', brief+'### Previous allocation study', 1))
    perf = ROOT/'docs/PERFORMANCE.md'
    text = perf.read_text(encoding='utf-8')
    insert = ('## Eight-PR baseline and exact final-projection comparison\n\n'+result_text+'\n\n'
              '[Full source-bound results](../experiments/voxel-worlds-003/evidence/pr-scenes-batch-comparison001/PHYSICAL-RESULTS-001.md), '
              '[historical baseline](../experiments/voxel-worlds-003/evidence/pr-scenes-028-036-physical001/report-baseline001/report-002/REPORT.md), '
              'and [implementation recipe](voxel-techniques/PR-PACKS-001.md) retain tails, phases, '
              'budgets, failures and proof limits. No all72 ordinary speedup is claimed yet.\n\n')
    write(perf, text.replace('## Display and memory budgets', insert+'## Display and memory budgets', 1))
    note = ROOT/'docs/voxel-techniques/PR-PACKS-001.md'
    text = note.read_text(encoding='utf-8')
    write(note, text+'\n## Subsequent physical comparison — closed before reboot\n\n'+result_text+
          '\n\n[Same-image report](../../experiments/voxel-worlds-003/evidence/pr-scenes-batch-comparison001/PHYSICAL-RESULTS-001.md) '
          'supersedes only the earlier unmeasured-timing status above; baseline and host proofs remain unchanged.\n')
    checkpoint = HERE/'README.md'
    write(checkpoint, checkpoint.read_text(encoding='utf-8')+'\n## Final bounded comparison\n\n'+result_text+
          '\n\n'+table+'\n\nSmoke adds2 cohorts/192 samples: total34/3264/all34 native finalpairs PASS. '
          'All captures and final liveness selection are closed; COM28 is released. '
          'See [final runtime](../pr-scenes-batch-integration001/selected-runtime-001/results.json).\n')
    inputs = [smoke_path, fixed_path, runtime_path, integration/'install-candidate-001/receipt.json',
              EVIDENCE/'pr-scenes-028-036-physical001/report-baseline001/report-002/manifest.json']
    record = dict(outcome='CLOSED_FOR_OWNER_REBOOT_PAUSE', recorded_utc=datetime.now(timezone.utc).isoformat(),
                  installed_package=fixed['package'], installed_receipt=fixed['installation'],
                  measured_candidate_cohorts=34, measured_candidate_samples=3264,
                  baseline_cohorts=144, baseline_samples=13824, full72_ordinary_candidate_deferred=True,
                  inputs={p.relative_to(ROOT).as_posix():dict(bytes=p.stat().st_size,sha256=sha(p)) for p in inputs})
    write(HERE/'checkpoint.json', json.dumps(record, indent=2)+'\n')
    base = 'https://github.com/techrote/CYD-VISI0NS/blob/lab/stormglass-v2ijk-001/'
    body = ('## Status: Draft/HOLD — recorded and paused for owner reboot\n\n'
        'This preserves Stormglass worlds, exact arithmetic/worker/DMA/batching improvements, '
        'resident serial updates, comprehensive technique documentation, and reviewed '
        'PR28/30–36 imports:24 families/72 presets in a gated lane. Donor PRs and main '
        'remain unchanged by this independent qualification.\n\n'
        '## Current installed image\n\n'
        'Mission COM28/MACb8:bb:11:82:b2:24; classic ESP32-D0WD-V3, CPU240/LCD40 MHz, '
        'native320×240, noPSRAM. Clean source244194ff7912dbb7edfe845def887e81677a584f, '
        'treeab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b, '
        'app SHA256a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da. '
        'BIN986112/program985753/static42876 B; slot headroom586752 B. AppO3/depsO2; '
        'selected/running0x10000 VALID, first-frame PASS. All209 firmware inputs and '
        'eight linked overrides audited; full native64/64 and target build pass. '
        f'[Integration]({base}experiments/voxel-worlds-003/evidence/pr-scenes-batch-integration001/README.md).\n\n'
        '## Completed PR scene campaign\n\n'
        'Historical source7d baseline:144 cohorts/13824 samples/all144 final native '
        'software image/state pairs PASS. FixedN1 preset averages10.812–21.740 FPS; '
        'ordinary accumulator averages3.764–12.469 FPS, with12262 measured dropped steps. '
        'Fixed and ordinary are distinct workloads. '
        f'[Full report/atlases]({base}experiments/voxel-worlds-003/evidence/pr-scenes-028-036-physical001/report-baseline001/report-002/REPORT.md).\n\n'
        + result_text + '\n\n'+table+'\n\n'
        'Smoke adds2 cohorts/192 samples: total34/3264/all34 final native pairs PASS. '
        'Every supplied context still advances simulation/particles/waves/occupancy/collision; '
        'only intermediate projection is skipped. No quality/resolution/clock reduction. '
        f'[Matched results]({base}experiments/voxel-worlds-003/evidence/pr-scenes-batch-comparison001/PHYSICAL-RESULTS-001.md).\n\n'
        '## Earlier independent findings retained\n\n'
        '- Amber arithmetic plus worker:96 cohorts/9216 intervals across two studies; '
        'fixed arithmetic5.38–5.58% lower, same-alias worker15.46–16.69% lower; '
        'all96 finalpairs exact. Combined reference→worker ordinary18.37→23.08 FPS '
        'belongs to that earlier image. Cache-only regression remains.\n'
        '- Original three-scene batching:72 cohorts/6912 presents; N4 complete medians '
        '31.56/53.00/38.65% lower. DMA preparation:24 cohorts/2304 samples, '
        '3.60–7.27% lower complete P50 on its own image.\n'
        '- Admission:14 jobs/42 contexts/126 resource phases; active heap/largest '
        '39648/14324 B, restored126996/86004 B. This did not display its prepared cache.\n'
        '- Finite async display integration is host/controller/target qualified, '
        'gated off/unflashed. Lumen Marsh remains a native unregistered prototype.\n\n'
        f'[Technique guide/retrieval index]({base}docs/voxel-techniques/README.md), '
        f'[performance ledger]({base}docs/PERFORMANCE.md), '
        f'[current board]({base}docs/CURRENT-STATE.md), '
        f'[reboot checkpoint]({base}experiments/voxel-worlds-003/evidence/reboot-checkpoint-2026-12-05-001/README.md).\n\n'
        '## Evidence and hold\n\n'
        'Raw UART, actual endpoint native pixels, source snapshots, strict typed replay, '
        'negative preparation attempts, exact binaries/source/ELF/map/compiler records '
        'and screenshot atlases are retained. The initial host status-schema and native '
        'dirty-flag mismatches were corrected without firmware changes; failures remain. '
        'Software endpoint hashes are not LCD GRAM, optical cadence or every-frame proof.\n\n'
        'Keep Draft/HOLD for new all72 ordinary batch-enabled timing, broader controls/routes, '
        'owner motion, physical touch, optical cadence and endurance. Do not multiply gains '
        'across images. COM28 is closed, the final AuroraFjords audition advances, and '
        'testing is paused at the owner request. Resident OTA needs no BOOT/RESET.\n')
    write(HERE/'pr29-body.md', body)
    print(result_text)


if __name__ == '__main__':
    main()
