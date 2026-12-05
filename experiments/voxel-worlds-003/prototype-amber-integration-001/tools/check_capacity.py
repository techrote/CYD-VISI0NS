"""Run the immutable base telemetry checker against generated Amber inputs."""
from contextlib import redirect_stdout
import hashlib
from io import StringIO
import json
from pathlib import Path
import re
import subprocess
import types

LAB = Path(__file__).resolve().parents[1]
ROOT = LAB.parents[2]
BASE = json.loads((LAB / 'evidence/source-inputs.json').read_text())['base_commit']
code = subprocess.check_output(['git', 'show', BASE + ':tests/display/check_telemetry_capacity.py'], cwd=ROOT)
checker = types.ModuleType('frozen_capacity_checker')
checker.__file__ = str(ROOT / 'tests/display/check_telemetry_capacity.py')
exec(compile(code, checker.__file__, 'exec'), checker.__dict__)
checker.ROOT = LAB / 'candidate'
checker.MAIN = checker.ROOT / 'src/platform/esp32/main.cpp'
checker.TELEMETRY = checker.ROOT / 'src/platform/esp32/telemetry.h'
registry = (checker.ROOT / 'src/population/population.cpp').read_text()
ids = re.findall(r'^\s*,?\{"([a-z][a-z0-9-]*)",', registry, re.M)
assert set(('amber003-cache', 'amber003-math', 'amber003-worker')).issubset(ids)
capture = StringIO()
with redirect_stdout(capture):
    checker.main()
receipt = json.loads(capture.getvalue())
receipt['base_checker_sha256'] = hashlib.sha256(code).hexdigest()
receipt['amber_aliases_detected'] = [name for name in ids if name.startswith('amber003-')]
(LAB / 'evidence/telemetry-capacity-001.json').write_text(json.dumps(receipt, indent=2) + '\n')
print('PASS all Amber aliases visible to unchanged capacity scanner; finish bytes=' +
      str(receipt['finish_batch_bytes']) + ', admission=' + str(receipt['finish_free_greater_than'] + 1))
