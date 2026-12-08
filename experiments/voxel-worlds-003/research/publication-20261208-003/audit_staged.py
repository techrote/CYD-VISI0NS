"""Audit staged evidence bytes without opening hardware or changing the index."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import sys


def sha(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    root = next(p for p in Path(__file__).resolve().parents if (p / '.git').exists())
    output = args.output.resolve()
    if output.exists():
        raise ValueError('Use a fresh output path')
    sys.path.insert(0, str(root / 'tools'))
    from source_tree_fingerprint import source_tree_dirty, source_tree_sha256
    tree = source_tree_sha256(root)
    expected = 'ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b'
    if tree != expected or source_tree_dirty(root):
        raise ValueError('Root firmware inputs drifted from preserved source244')
    names = subprocess.check_output(
        ['git', 'diff', '--cached', '--name-only', '-z'], cwd=root,
    ).decode('utf-8').split('\0')
    prefixes = ('experiments/voxel-worlds-003/evidence/',
                'experiments/voxel-worlds-003/research/')
    names = [n for n in names if n.startswith(prefixes)]
    if not names:
        raise ValueError('No scoped evidence staged')
    raw = subprocess.run(
        ['git', 'cat-file', '--batch'], cwd=root,
        input=''.join(':' + n + '\n' for n in names).encode('utf-8'),
        stdout=subprocess.PIPE, check=True,
    ).stdout
    offset = 0
    files = []
    for name in names:
        end = raw.index(b'\n', offset)
        header = raw[offset:end].split()
        if len(header) != 3 or header[1] != b'blob':
            raise ValueError('Staged blob unavailable: ' + name)
        size = int(header[2])
        blob = raw[end + 1:end + 1 + size]
        if raw[end + 1 + size:end + 2 + size] != b'\n':
            raise ValueError('Invalid git batch delimiter: ' + name)
        offset = end + 2 + size
        data = (root / name).read_bytes()
        if data != blob:
            raise ValueError('Staged evidence bytes differ: ' + name)
        if '__pycache__' in name or name.endswith(('.pyc', 'full-flash-private.bin')):
            raise ValueError('Generated/private artifact staged: ' + name)
        if size >= 100 * 1024 * 1024:
            raise ValueError('Artifact exceeds GitHub file limit: ' + name)
        files.append({'file': name, 'bytes': size, 'sha256': sha(data)})
    if offset != len(raw):
        raise ValueError('Unexpected bytes after git batch output')
    report = {
        'schema': 1,
        'outcome': 'PASS',
        'scope': 'Staged byte-evidence equality; no hardware action or new measurement',
        'root_firmware_inputs_sha256': tree,
        'root_firmware_inputs_dirty': False,
        'root_input_scope': 'Source244 checkout inputs, not the currently installed comparison variant',
        'head_before_publication': subprocess.check_output(
            ['git', 'rev-parse', 'HEAD'], cwd=root, text=True).strip(),
        'audit_script_sha256': sha(Path(__file__).read_bytes()),
        'staged_evidence_count': len(files),
        'files': files,
        'receipt_scope': 'This receipt is added to the index after the audited set',
    }
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open('x', encoding='utf-8', newline='\n') as stream:
        json.dump(report, stream, indent=2)
        stream.write('\n')
    print(json.dumps({k: v for k, v in report.items() if k != 'files'}, indent=2))


if __name__ == '__main__':
    main()
