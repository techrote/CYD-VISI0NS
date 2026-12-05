"""Freeze this overlay only; never rewrite older evidence."""
from pathlib import Path
import hashlib
import json
import platform
import sys

LAB = Path(__file__).resolve().parents[1]
ROOT = LAB.parents[2]


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    inputs = json.loads((LAB / 'evidence/source-inputs.json').read_text())
    for name, expected in inputs['candidate_sha256'].items():
        assert digest(LAB / 'candidate' / name) == expected, name
    retained = [LAB / name for name in ('.gitignore', '.gitattributes', 'CMakeLists.txt',
                                      'README.md', 'PLAN.md', 'amber003-integration.patch')]
    for directory in ('tools', 'tests', 'evidence'):
        retained.extend(p for p in (LAB / directory).rglob('*') if p.is_file()
                        and '__pycache__' not in p.parts and p.name != 'provenance.json')
    files = {p.relative_to(ROOT).as_posix(): digest(p) for p in sorted(set(retained))}
    executables = []
    for mode, names in (('on', ('amber_integration', 'lmn_baseline', 'amber_boot')),
                        ('off', ('amber_integration', 'lmn_baseline')),
                        ('normal', ('amber_integration', 'lmn_baseline'))):
        executables.extend(LAB / ('build-' + mode) / 'Release' / (name + '.exe') for name in names)
    artifacts = {p.relative_to(ROOT).as_posix(): digest(p) for p in executables}
    dependencies = {p.relative_to(ROOT).as_posix(): digest(p) for p in (
        LAB.parent / 'prototype-amber-kernel-003/candidate/amber003.cpp',
        LAB.parent / 'prototype-amber-kernel-003/include/amber003.h',
        LAB.parent / 'prototype-amber-kernel-003/evidence/provenance.json')}
    basis = {'files_sha256': files, 'artifacts_sha256': artifacts,
             'dependencies_sha256': dependencies, 'candidate_sha256': inputs['candidate_sha256']}
    fingerprint = hashlib.sha256(json.dumps(basis, sort_keys=True, separators=(',', ':')).encode()).hexdigest()
    receipt = {'outcome': 'FROZEN_NATIVE_INTEGRATION_ONLY', 'base_commit': inputs['base_commit'],
               'candidate_input_files': len(inputs['candidate_sha256']),
               'artifact_tree_sha256': fingerprint, **basis,
               'python': sys.version, 'host': platform.platform(),
               'scope': 'Generated source/native MSVC tests and patch replay only; target application link, physical timing and target startup NOT-RUN',
               'firmware_fingerprint': 'Not this artifact tree; integrated target package requires its own full firmware fingerprint'}
    (LAB / 'evidence/provenance.json').write_text(json.dumps(receipt, indent=2) + '\n')
    print('Frozen', len(files), 'retained files,', len(artifacts), 'native executables,',
          len(inputs['candidate_sha256']), 'candidate files; artifact tree', fingerprint)


if __name__ == '__main__':
    main()
