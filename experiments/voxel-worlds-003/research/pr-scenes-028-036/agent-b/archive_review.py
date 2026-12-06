"""Preserve the already-completed review artifacts without rebuilding donors."""
from pathlib import Path
import hashlib
import json
import shutil

HERE = Path(__file__).resolve().parent
WORK = Path('C:/cyd-diviner/CYD-VISI0NS-pr-review-b')

def identity(path):
    data = path.read_bytes()
    return {'bytes': len(data), 'sha256': hashlib.sha256(data).hexdigest()}

def main():
    archived = {}
    for number in (32, 33, 34):
        source = WORK / f'pr-{number}'
        ledger = json.loads((source / 'SNAPSHOT-INPUTS.json').read_text())
        for name, expected in ledger['files'].items():
            assert identity(source / name) == expected, (number, name)
        output = HERE / 'qualification-001' / f'pr-{number}'
        names = ['SNAPSHOT-INPUTS.json', 'configure-001.log', 'build-001.log',
                 'ctest-scenes-001.log', 'build-native/Testing/Temporary/LastTest.log']
        names += [p.relative_to(source).as_posix()
                  for p in sorted((source / 'review/target-001').iterdir()) if p.is_file()]
        for name in names:
            destination = output / name
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(source / name, destination)
            assert identity(destination) == identity(source / name)
            archived[destination.relative_to(HERE).as_posix()] = identity(destination)
        log = (output / 'ctest-scenes-001.log').read_text()
        assert '100% tests passed, 0 tests failed out of 9' in log
        print(f'PASS PR{number}: {len(ledger["files"])} snapshot files unchanged; nine CTests; logs/target artifacts byte-preserved')
    peer = HERE.parent / 'agent-a/optional-batch-001'
    reviewed = [f'candidate/src/population/{stem}_voxel.cpp' for stem in ('atlas','strata','volume')]
    reviewed += ['tip36-exact-batch.patch', 'inputs.json', 'test_batch.cpp',
                 'evidence/native-002.json', 'evidence/target-001/same-abi-comparison.json',
                 'evidence/peer-review-001.md']
    # These bind the source/coverage reviewed, not a new independent execution.
    peer_inputs = {name: identity(peer / name) for name in reviewed}
    receipt = {'scope': 'Archival verification only; no new native/target/hardware execution',
               'qualification': archived, 'optional_a_source_review': peer_inputs,
               'verdict': 'PASS exact-head artifacts preserved; optional A source/test gate reviewed with no blocker'}
    (HERE / 'qualification-archive-001.json').write_text(json.dumps(receipt, indent=2)+'\n')

if __name__ == '__main__':
    main()
