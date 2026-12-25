"""Bind integrated native run and the narrowly corrected legacy roster tests."""
from pathlib import Path
import hashlib,json
HERE=Path(__file__).resolve().parent;ROOT=HERE.parents[3]
first=(HERE/'native-tests-001.log').read_text()
second=(HERE/'native-tests-002.log').read_text()
assert '1 tests failed out of 63' in first and 'FAIL Amber integration line38: sceneCount()==42' in first
assert '100% tests passed, 0 tests failed out of 2' in second
paths=['native-configure-001.log','native-build-001.log','native-tests-001.log','native-build-002.log',
       'native-tests-002.log','test-roster-correction.patch']
records={p:hashlib.sha256((HERE/p).read_bytes()).hexdigest() for p in paths}
tests={str(p.relative_to(ROOT)):hashlib.sha256(p.read_bytes()).hexdigest() for p in
       (ROOT/'tests/population/test_amber003.cpp',ROOT/'tests/population/test_stormglass_lmn.cpp')}
result=dict(outcome='PASS_AFTER_TEST_ROSTER_CORRECTION',scope='Native host; no physical FPS',
    firmware_source_commit='7d9446cfb691287efe4ccadb7727d6bf0a9dd15c',
    firmware_source_tree_sha256='718d1e7a1fec516cebc168ef272fd7afa08b12cbce1a44dea93b691e6a5e7410',
    initial=dict(tests=63,passed=62,failed=1,reason='Legacy Amber assertion hard-coded 42; gated lane deliberately has66 selections'),
    corrective=dict(tests=2,passed=2,failed=0,scope='Corrected Amber and additionally checked LMN roster/semantics'),
    distinct_checks_passing=64,firmware_changed_by_test_fix=False,evidence_sha256=records,test_input_sha256=tests)
out=HERE/'native-qualification-001.json';assert not out.exists()
out.write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8',newline='\n')
print('PASS64 distinct checks after explicit test-only roster correction; initial negative log retained')
