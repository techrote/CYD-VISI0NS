"""Replay the proposed patch without writing any shared repository inputs."""
from pathlib import Path
import hashlib
import json
import subprocess
import tempfile

LAB = Path(__file__).resolve().parents[1]
ROOT = LAB.parents[2]


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    manifest = json.loads((LAB / 'evidence/source-inputs.json').read_text())
    base_commit = manifest['base_commit']
    replay = Path(tempfile.mkdtemp(prefix='.replay-', dir=LAB))
    assert replay.resolve().parent == LAB.resolve()
    subprocess.run(['git', 'init', '--quiet', str(replay)], check=True)
    base_files = sorted(p for p in (LAB / 'base').rglob('*') if p.is_file())
    for source in base_files:
        name = source.relative_to(LAB / 'base').as_posix()
        expected = subprocess.check_output(['git', 'show', base_commit + ':' + name], cwd=ROOT)
        assert source.read_bytes() == expected, ('base mismatch', name)
        target = replay / name
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(expected)
    subprocess.run(['git', '-c', 'core.autocrlf=false', 'apply', '--check',
                    str(LAB / 'amber003-integration.patch')], cwd=replay, check=True)
    subprocess.run(['git', '-c', 'core.autocrlf=false', 'apply',
                    str(LAB / 'amber003-integration.patch')], cwd=replay, check=True)
    changed = []
    for name, expected in manifest['candidate_sha256'].items():
        assert digest(LAB / 'candidate' / name) == expected, ('candidate changed', name)
        assert digest(replay / name) == expected, ('patch replay differs', name)
        old = LAB / 'base' / name
        if not old.exists() or digest(old) != expected:
            changed.append(name)
    assert digest(replay / 'src/population/amber003/engine.inc') == manifest['imported_engine_sha256']
    assert digest(replay / 'src/population/amber003/amber003.h') == manifest['imported_header_sha256']
    result = {'outcome': 'PASS', 'base_commit': base_commit,
              'base_files_verified_against_git': len(base_files),
              'candidate_files_verified': len(manifest['candidate_sha256']),
              'changed_or_new_files': changed,
              'patch_sha256': digest(LAB / 'amber003-integration.patch'),
              'engine_byte_identical': True, 'header_byte_identical': True,
              'scope': 'Native patch replay only; no shared edits, target link or hardware'}
    (LAB / 'evidence/patch-replay-001.json').write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(result, indent=2))


if __name__ == '__main__':
    main()
