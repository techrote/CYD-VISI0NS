Import('env')
import hashlib
from pathlib import Path

root = Path(env['PROJECT_DIR'])
paths = [root / 'platformio.ini', *sorted((root / 'src').glob('*')), root / 'tools/identity.py']
h = hashlib.sha256()
for p in paths:
    h.update(p.relative_to(root).as_posix().encode() + b'\0' + p.read_bytes())
env.Append(CPPDEFINES=[('VLAB_SOURCE_DIGEST', '\\"' + h.hexdigest() + '\\"')])
