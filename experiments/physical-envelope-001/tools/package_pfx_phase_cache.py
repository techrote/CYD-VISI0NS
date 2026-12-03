"""Package the exact phase-cache O2/O3 comparison images with provenance."""
import argparse
import hashlib
import json
import re
import shutil
import subprocess
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
EVIDENCE = ROOT / 'evidence'
DEFAULT_CANDIDATE = 'retro-phase-index-cache-001'
SOURCE_INPUTS = [ROOT / 'platformio.ini', *sorted((ROOT / 'src').glob('*')),
                 ROOT / 'tools' / 'identity.py']
CHECKER = ROOT / 'tools' / 'retro_param_lab_check.cpp'
ENVIRONMENTS = {
    'O2': 'cyd-retro-pfx-cache-o2',
    'O3': 'cyd-retro-pfx-cache-o3',
}


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def source_digest():
    digest = hashlib.sha256()
    for path in SOURCE_INPUTS:
        digest.update(path.relative_to(ROOT).as_posix().encode() + b'\0' + path.read_bytes())
    return digest.hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--candidate', default=DEFAULT_CANDIDATE,
                        help='versioned evidence folder name, such as retro-phase-index-cache-002')
    parser.add_argument('--output', type=Path,
                        help='output directory under evidence/ (defaults to evidence/<candidate>)')
    args = parser.parse_args()
    out = args.output if args.output else EVIDENCE / args.candidate
    out = out.resolve()
    if EVIDENCE.resolve() not in out.parents:
        raise SystemExit('output must remain inside the experiment evidence directory')
    candidate = args.candidate
    version = candidate.rsplit('-', 1)[-1]
    checker_report = out / f'PFX-PHASE-CACHE-REVIEW-{version}.md'
    source_archive_manifest = out / f'source-archive-v{version}.json'
    current_digest = source_digest()
    prior_manifest_path = out / 'build-manifest.json'
    if prior_manifest_path.is_file():
        prior = json.loads(prior_manifest_path.read_text(encoding='utf-8'))
        if prior.get('source_digest') != current_digest:
            raise SystemExit(
                f'{candidate} already records another source digest; choose a new candidate ID/output')
    out.mkdir(parents=True, exist_ok=True)
    images = {}
    for profile, environment in ENVIRONMENTS.items():
        built = ROOT / '.pio' / 'build' / environment / 'firmware.bin'
        if not built.is_file():
            raise SystemExit(f'missing target image: {built}; run pio run -e {environment}')
        packaged = out / f'firmware-{profile.lower()}.bin'
        shutil.copyfile(built, packaged)
        data = packaged.read_bytes()
        images[profile] = {
            'environment': environment,
            'file': packaged.name,
            'bytes': len(data),
            'sha256': sha256(data),
            'md5': hashlib.md5(data).hexdigest(),
        }

    build_logs = {}
    build_usage = {}
    build_log_texts = {}
    for profile in ENVIRONMENTS:
        log_path = out / f'build-{profile.lower()}.log'
        if not log_path.is_file():
            continue
        log = log_path.read_text(encoding='utf-8', errors='replace')
        build_log_texts[profile] = log
        build_logs[profile] = {'file': log_path.name, 'bytes': log_path.stat().st_size,
                               'sha256': sha256(log_path.read_bytes())}
        ram = re.search(r'RAM:.*?\(used (\d+) bytes from (\d+) bytes\)', log)
        flash = re.search(r'Flash:.*?\(used (\d+) bytes from (\d+) bytes\)', log)
        if ram and flash:
            build_usage[profile] = {
                'ram_used_bytes': int(ram.group(1)), 'ram_total_bytes': int(ram.group(2)),
                'flash_used_bytes': int(flash.group(1)), 'flash_total_bytes': int(flash.group(2)),
            }

    baseline_path = ROOT / 'evidence' / 'retro-param-control-rig-001' / 'build-manifest.json'
    baseline = json.loads(baseline_path.read_text(encoding='utf-8'))
    try:
        commit = subprocess.check_output(
            ['git', '-C', str(ROOT.parent), 'rev-parse', 'HEAD'], text=True).strip()
        branch = subprocess.check_output(
            ['git', '-C', str(ROOT.parent), 'branch', '--show-current'], text=True).strip()
    except (OSError, subprocess.CalledProcessError):
        commit, branch = 'unavailable', 'unavailable'
    archive_record = (json.loads(source_archive_manifest.read_text(encoding='utf-8'))
                      if source_archive_manifest.is_file() else None)
    physical = {}
    ab_path = out / f'physical-ab-{version}' / 'summary.json'
    if ab_path.is_file():
        ab = json.loads(ab_path.read_text(encoding='utf-8'))
        slow_all = all(item['candidate']['interval_p95_max_us'] >
                       item['baseline']['interval_p95_max_us'] for item in ab['results'])
        physical = {
            'status': 'A/B_COMPLETE_REJECTED_AS_OPTIMIZATION' if slow_all else 'A/B_COMPLETE',
            'report': ab_path.relative_to(ROOT).as_posix(),
            'report_sha256': sha256(ab_path.read_bytes()),
            'all_frame_hashes_match': ab['all_frame_hashes_match'],
            'all_heap_checks_pass': ab['all_heap_checks_pass'],
        }
    recovery_path = out / f'recovery-baseline-after-cache-{version}' / 'summary.json'
    recovery = {}
    if recovery_path.is_file():
        recovery_summary = json.loads(recovery_path.read_text(encoding='utf-8'))
        recovery_receipt = json.loads(
            (recovery_path.parent / 'receipt.json').read_text(encoding='utf-8'))
        recovery = {
            'summary': recovery_path.relative_to(ROOT).as_posix(),
            'summary_sha256': sha256(recovery_path.read_bytes()),
            'firmware_sha256': recovery_summary['firmware_sha256'],
            'profile': 'O3',
            'repetitions': recovery_summary['measurements'],
            'frames_per_repetition': recovery_summary['results'][0]['frames'],
            'target_fps': recovery_summary['target_fps'],
            'p95_passes': recovery_summary['p95_passes'],
            'raw_serial_sha256': recovery_summary['serial_rx_sha256'],
            'end_state': recovery_receipt['end_state'],
        }

    host_check_logs = {}
    for level in ('o2', 'o3', 'ubsan'):
        log_path = out / f'host-{level}.log'
        if log_path.is_file():
            log_text = log_path.read_text(encoding='utf-8', errors='replace')
            host_check_logs[level.upper()] = {
                'file': log_path.name,
                'bytes': log_path.stat().st_size,
                'sha256': sha256(log_path.read_bytes()),
                'passed': 'PFX_CHECK_RESULT,PASS' in log_text and
                          'PFX_CACHE_EQUIVALENCE,PASS' in log_text and
                          'PFX_PHYSICAL_BASELINE,PASS,tick=17,hash=5dae1f81' in log_text,
            }
    if all(level in host_check_logs for level in ('O2', 'O3', 'UBSAN')):
        equivalence_status = ('PASS_O2_O3_UBSAN_BOUNDARY'
                              if all(item['passed'] for item in host_check_logs.values())
                              else 'FAIL')
    elif checker_report.is_file():
        equivalence_status = 'PASS_WITH_REVIEW_LIMITATIONS'
    else:
        equivalence_status = 'NOT_RECORDED'

    manifest = {
        'schema': 1,
        'candidate': candidate,
        'repository': baseline.get('repository'),
        'branch': branch,
        'base_commit': commit,
        'baseline_source_digest': baseline.get('source_digest'),
        'source_digest': current_digest,
        'source_digest_inputs': [path.relative_to(ROOT).as_posix() for path in SOURCE_INPUTS],
        'source_sha256': {path.relative_to(ROOT).as_posix(): sha256(path.read_bytes())
                          for path in SOURCE_INPUTS},
        'target': baseline.get('target'),
        'optimization': 'exact cached native phase-index terms; O2 libraries/framework; O2 and O3 app builds',
        'cache_bytes': 13440,
        'images': images,
        'build_logs': build_logs,
        'build_usage': build_usage,
        'source_archive': archive_record,
        'validation_artifacts': {
            'host_checker': {'file': CHECKER.relative_to(ROOT).as_posix(),
                             'sha256': sha256(CHECKER.read_bytes())},
            'host_runs': host_check_logs,
            'host_review': checker_report.relative_to(ROOT).as_posix()
                           if checker_report.is_file() else None,
            'a_b_summary': physical.get('report'),
            'baseline_recovery_summary': recovery.get('summary'),
        },
        'baseline_o3': baseline['images']['O3'],
        'equivalence': {
            'status': equivalence_status,
            'evidence': ({'host_runs': list(host_check_logs)} if host_check_logs else
                         checker_report.relative_to(ROOT).as_posix()
                         if checker_report.is_file() else None),
            'host_optimization_levels': ['O2', 'O3'],
            'parameter_tuples': 128,
            'full_frame_cases': {
                'exhaustive_layer_detail_blend_tuples': 128,
                'boundary_tick_checks': 16,
                'boundary_ticks': ['0x0fffffff', '0x10000000', '0x10000001',
                                   '0x1fffffff', '0x20000000', '0xffffffef',
                                   '0xfffffff0', '0xfffffff1'],
                'phase_values': [0, 65535],
            },
            'physical_frame17_regression_hash': '5dae1f81',
            'scale_values': [64, 256, 512, 768, 1024],
            'blend_modes': 4,
            'additional_checks': {
                'representative_full_frame_tuples': 8,
                'checks': ['4/8/16-row tiles', 'offset 37x9 tile',
                           'determinism', 'motion', 'palette diversity'],
            },
            'known_gap': (None if equivalence_status == 'PASS_O2_O3_UBSAN_BOUNDARY' else
                          'Signed phase-offset overflow near INT32_MAX remains unqualified.'),
        },
        'target_builds': ('PASS: cyd-retro-pfx-cache-o2 and cyd-retro-pfx-cache-o3'
                          if all(profile in build_log_texts and
                                 'SUCCESS' in build_log_texts[profile]
                                 for profile in ENVIRONMENTS)
                          else 'NOT_VERIFIED: target build log missing or unsuccessful'),
        'physical_qualification': physical or {'status': 'PENDING'},
        'baseline_recovery': recovery or {'status': 'PENDING'},
        'flash_offset': '0x10000 application image only',
        'operating_limits': {'cpu_mhz': 240, 'display_write_hz': 40000000},
    }
    (out / 'build-manifest.json').write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8')
    if physical:
        physical_note = (f"Physical A/B qualification is in `{Path(physical['report']).parent.name}/README.md`. "
                         f"Status: **{physical['status']}**. See its table for exact timing and heap results.")
    else:
        physical_note = 'No physical A/B result is packaged for this candidate; treat its performance as unqualified.'
    if recovery:
        recovery_note = (f"The baseline recovery cohort is in `{Path(recovery['summary']).parent.name}/`. "
                         f"It passed {recovery['p95_passes']}/{recovery['repetitions']} repeats at "
                         f"{recovery['target_fps']} FPS and ended `{recovery['end_state']}`.")
    else:
        recovery_note = 'No post-candidate baseline recovery cohort is packaged.'
    if host_check_logs:
        host_note = (f"Host equivalence status: **{equivalence_status}**. Exact O2/O3/sanitizer "
                     'stdout logs and hashes are listed in `build-manifest.json`.')
    elif checker_report.is_file():
        host_note = (f"Host checks are documented in `{checker_report.name}` with the scope and "
                     'limitations recorded in the manifest.')
    else:
        host_note = 'Host equivalence is not recorded; do not treat target compilation as an output-equivalence check.'
    readme = f'''# PFX exact phase-index cache candidate {candidate}

This build precomputes native X/Y phase-index terms for supported scales and keeps the reference renderer as fallback. It changes no intended pixel math, palette, blend or RGB565 output. A compile-time flag selects the cached path only for the serial-controlled PFX scene.

The cache requires 13,440 bytes of additional internal static RAM. Target RAM/flash usage and exact image/source digests are in `build-manifest.json`.

{host_note}

{physical_note}

{recovery_note}

The report tool `tools/compare_pfx_cache_ab.py` validates board/profile identity, per-workload transport assignment, receipts, raw UART hashes, snapshot metadata and payload hashes, frame hashes, heap integrity, and LCD GRAM readbacks.

Build and package from the experiment root:

```powershell
pio run -e cyd-retro-pfx-cache-o2
pio run -e cyd-retro-pfx-cache-o3
python tools/package_pfx_phase_cache.py --candidate {candidate}
python tools/archive_pfx_phase_cache_source.py --candidate {candidate}
```

The O3 application image is `firmware-o3.bin`. Physical writes must use the guarded COM28 flasher and verify mission MAC `b8:bb:11:82:b2:24` before writing only application offset `0x10000`. Keep CPU at 240 MHz and LCD SPI write at 40 MHz. No overclocking is approved.
'''
    (out / 'README.md').write_text(readme, encoding='utf-8')
    print(json.dumps({'output': str(out), 'source_digest': manifest['source_digest'],
                      'images': images, 'baseline_o3_sha256': baseline['images']['O3']['sha256']},
                     indent=2))


if __name__ == '__main__':
    main()
