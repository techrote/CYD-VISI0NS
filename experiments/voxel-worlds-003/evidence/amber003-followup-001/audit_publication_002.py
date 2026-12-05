"""Offline byte/provenance/navigation checks for the closed follow-up publication."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
from urllib.parse import unquote, urlsplit

ROOT = Path(__file__).resolve().parents[4]
sys.path.insert(0, str(ROOT / 'tools'))
from source_tree_fingerprint import source_tree_sha256, source_tree_dirty, PREFIXES, EXACT_PATHS

def sha(data):
    return hashlib.sha256(data).hexdigest()

def read(path):
    return json.loads(path.read_text(encoding='utf-8'))

def git(*args):
    return subprocess.check_output(['git', *args], cwd=ROOT)

def check_report(path):
    manifest = read(path / 'report-manifest.json')
    assert manifest['outcome'] == 'VERIFIED_OFFLINE_REPORT'
    checks = 0
    for key in ('input_sha256', 'reporter_sha256'):
        for name, digest in manifest[key].items():
            assert sha(Path(name).read_bytes()) == digest, name
            checks += 1
    for name, digest in manifest['output_sha256'].items():
        assert sha((path / name).read_bytes()) == digest, name
        checks += 1
    return checks

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    assert not args.output.exists(), 'Use fresh output'
    here = Path(__file__).resolve().parent
    initial = here.parent / 'amber003-physical-001'
    package = initial / 'installed-image-001/ota-app-only'
    manifest = read(package / 'manifest.json')
    tree = source_tree_sha256(ROOT)
    assert tree == manifest['source_tree_sha256'] and not source_tree_dirty(ROOT)
    image = (package / 'firmware/firmware.bin').read_bytes()
    assert sha(image) == manifest['files']['firmware/firmware.bin']['sha256']
    assert len(image) == manifest['files']['firmware/firmware.bin']['bytes']
    staged = [n for n in git('diff', '--cached', '--name-only', '-z').decode().split('\0') if n]
    source = [n for n in git('ls-files', '-z', '--cached', '--others', '--exclude-standard').decode().split('\0') if n and (n.startswith(PREFIXES) or n in EXACT_PATHS)]
    names = sorted(set(staged + source))
    data = subprocess.run(['git', 'cat-file', '--batch'], cwd=ROOT,
        input=''.join(':' + n + '\n' for n in names).encode(), stdout=subprocess.PIPE, check=True).stdout
    offset = 0
    checked = {}
    for name in names:
        end = data.index(b'\n', offset)
        header = data[offset:end].split()
        assert len(header) == 3 and header[1] == b'blob', name
        size = int(header[2])
        blob = data[end + 1:end + 1 + size]
        offset = end + 2 + size
        assert (ROOT / name).read_bytes() == blob, name
        checked[name] = sha(blob)
    assert offset == len(data)
    analysis = read(here / 'fixed-abba-001/analysis.json')
    assert analysis['outcome'] == 'TIMING_AND_NATIVE_EVIDENCE_VALID'
    assert analysis['cohorts'] == 48 and analysis['samples'] == 4608
    for name, key in [('results.json', 'results_sha256'), ('uart.jsonl', 'uart_sha256')]:
        assert sha((here / 'fixed-abba-001' / name).read_bytes()) == analysis[key]
    assert analysis['package']['source_tree_sha256'] == tree
    assert analysis['package']['image_sha256'] == sha(image)
    assert len(analysis['comparisons']) == 12 and len(analysis['groups']) == 24
    reports = {str(path.relative_to(ROOT)): check_report(path) for path in
               (initial / 'fixed-report-001', initial / 'trace-report-001', here / 'report-001')}
    grain = here.parents[1] / 'prototype-amber-grain-lut-001'
    grain_inventory = read(grain / 'evidence/provenance.json')
    assert grain_inventory['result'] == 'PASS' and grain_inventory['file_count'] == 108
    for name, record in grain_inventory['files'].items():
        payload = (grain / name).read_bytes()
        assert sha(payload) == record['sha256'] and len(payload) == record['bytes'], name
    # The original preparation README changed after completion. Prove its named
    # 64-file checkpoint against Git, rather than silently rewriting the inventory.
    prefix = here.relative_to(ROOT).as_posix() + '/'
    preparation = read(here / 'provenance-001.json')
    for name, digest in preparation['files_sha256'].items():
        name = name.replace('\\', '/')
        # Original inventory paths are repository-relative.
        repo_name = name if name.startswith('experiments/') else prefix + name
        assert sha(git('show', '74ad1ef:' + repo_name)) == digest, name
    # This frozen generated report was copied deeper after the first figure
    # failed inspection. Its original relative links are historical bytes.
    archived_copy = here / 'report-tools/superseded/report-001-label-overlap/REPORT.md'
    documents = [ROOT / 'README.md', ROOT / 'docs/CURRENT-STATE.md', ROOT / 'docs/PERFORMANCE.md',
                 *sorted((ROOT / 'docs/voxel-techniques').glob('*.md')),
                 here.parents[1] / 'serial-ota-prototype/LUNA-HANDOVER.md',
                 *(path for path in sorted(here.rglob('*.md')) if path != archived_copy)]
    local_links = 0
    for path in documents:
        text = re.sub(r'```.*?```', '', path.read_text(encoding='utf-8'), flags=re.S)
        for target in re.findall(r'!?\[[^\]]*\]\(([^)]+)\)', text):
            target = target.strip().strip('<>')
            if not target or target.startswith(('#', 'https:', 'http:', 'mailto:', 'codex:')):
                continue
            resolved = (path.parent / unquote(urlsplit(target).path)).resolve()
            assert resolved.exists(), (str(path), target)
            local_links += 1
    result = dict(outcome='PASS', scope='Offline publication byte/report/source/navigation proof; no new timing or optical claim',
        source_commit=manifest['source_commit'], source_tree_sha256=tree, source_dirty=False,
        app_sha256=sha(image), firmware_input_count=len(source), staged_file_count=len(staged),
        report_binding_checks=reports, grain_inventory_files=len(grain_inventory['files']),
        original_preparation_checkpoint='74ad1ef', original_preparation_files=len(preparation['files_sha256']),
        navigation_documents=len(documents), local_file_links=local_links,
        excluded_archived_navigation=[str(archived_copy.relative_to(ROOT))], staged_and_source_sha256=checked)
    with args.output.open('x', encoding='utf-8', newline='\n') as output:
        json.dump(result, output, indent=2)
        output.write('\n')
    print(json.dumps({k:v for k,v in result.items() if k != 'staged_and_source_sha256'}, indent=2))

if __name__ == '__main__':
    main()
