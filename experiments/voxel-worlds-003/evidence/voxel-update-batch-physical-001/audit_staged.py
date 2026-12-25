"""Verify byte-preserved staged evidence and frozen prototype inventories offline."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[4]
sys.path.insert(0, str(ROOT / 'tools'))
from source_tree_fingerprint import source_tree_dirty, source_tree_sha256

def sha(data):
    return hashlib.sha256(data).hexdigest()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    assert not args.output.exists(), 'Use a fresh output path'
    tree = source_tree_sha256(ROOT)
    assert tree == '141fe681bd9f6e523c5728072998ceb5fb9de5349d63db30d355851fdf41145b'
    assert not source_tree_dirty(ROOT), 'Installed-image inputs must remain frozen'
    names = subprocess.check_output(['git', 'diff', '--cached', '--name-only', '-z'], cwd=ROOT).decode().split('\0')
    # These archives explicitly disable text normalization. Ordinary handover
    # prose follows the repository's normal LF policy and is outside this gate.
    prefixes = tuple('experiments/voxel-worlds-003/' + path for path in (
        'evidence/', 'prototype-amber-kernel-003/',
        'prototype-voxel-double-index-001/', 'research/next-voxel-headroom-001/'))
    names = [name for name in names if name.startswith(prefixes)]
    raw = subprocess.run(['git', 'cat-file', '--batch'], cwd=ROOT,
                         input=''.join(':' + name + '\n' for name in names).encode(),
                         stdout=subprocess.PIPE, check=True).stdout
    staged = {}
    offset = 0
    for name in names:
        end = raw.index(b'\n', offset)
        header = raw[offset:end].split()
        assert len(header) == 3 and header[1] == b'blob', name
        size = int(header[2])
        blob = raw[end + 1:end + 1 + size]
        assert raw[end + 1 + size:end + 2 + size] == b'\n', name
        offset = end + 2 + size
        data = (ROOT / name).read_bytes()
        assert data == blob, 'Staged artifact bytes differ: ' + name
        staged[name] = sha(data)
    assert offset == len(raw), 'Unexpected batch output'
    checks = {}
    amber = json.loads((ROOT / 'experiments/voxel-worlds-003/prototype-amber-kernel-003/evidence/provenance.json').read_text())
    for label in ('files_sha256', 'shared_helpers_sha256'):
        for name, expected in amber[label].items():
            assert sha((ROOT / name).read_bytes()) == expected, name
        checks['amber_' + label] = len(amber[label])
    async_lab = ROOT / 'experiments/voxel-worlds-003/prototype-voxel-double-index-001'
    receipt = json.loads((async_lab / 'evidence/host-004/results.json').read_text())
    for name, expected in receipt['source_sha256'].items():
        assert sha((async_lab / name).read_bytes()) == expected, name
    checks['async001_host004_source_inputs'] = len(receipt['source_sha256'])
    result = {'outcome': 'PASS', 'scope': 'Offline staged byte equality and frozen input SHA checks; no hardware or new speed measurement',
              'installed_source_commit': '6802b11316588576eb86d6a4c81a35572256b740',
              'firmware_source_tree_sha256': tree, 'source_dirty': False,
              'staged_artifact_count': len(staged), 'inventory_checks': checks, 'staged_artifacts_sha256': staged}
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with args.output.open('x', encoding='utf-8', newline='\n') as output:
        json.dump(result, output, indent=2)
        output.write('\n')
    print(json.dumps({key: value for key, value in result.items() if key != 'staged_artifacts_sha256'}, indent=2))

if __name__ == '__main__':
    main()
