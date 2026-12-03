"""Flash an application on the positively bound mission CYD; manual BOOT needed."""
import argparse
import hashlib
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
ESPTOOL_PYTHON = Path('C:/Users/_/AppData/Local/Programs/Python/Python312/python.exe')
p = argparse.ArgumentParser()
p.add_argument('--profile', choices=['O2', 'O3'], default='O2')
p.add_argument('--log', type=Path, required=True)
p.add_argument('--firmware', type=Path, help='Explicit reviewed application image; required for an oil environment')
a = p.parse_args()
image = a.firmware or ROOT / '.pio/build' / ('cyd-lab-' + a.profile.lower()) / 'firmware.bin'
image_bytes = image.read_bytes()
base = [str(ESPTOOL_PYTHON), '-m', 'esptool', '--chip', 'esp32', '--port', 'COM28', '--baud', '115200', '--before', 'no-reset', '--after', 'no-reset']
probe = subprocess.run(base + ['chip-id'], capture_output=True, text=True)
a.log.write_text('IMAGE,' + str(image.resolve()) + ',sha256=' + hashlib.sha256(image_bytes).hexdigest() + '\n' + probe.stdout + probe.stderr)
if probe.returncode or 'b8:bb:11:82:b2:24' not in probe.stdout.lower():
    raise SystemExit('Identity probe failed or unexpected board; no flash attempted. Inspect ' + str(a.log))
cmd = [str(ESPTOOL_PYTHON), '-m', 'esptool', '--chip', 'esp32', '--port', 'COM28', '--baud', '460800', '--before', 'no-reset', '--after', 'hard-reset', 'write-flash', '0x10000', str(image)]
result = subprocess.run(cmd, capture_output=True, text=True)
with a.log.open('a') as f: f.write(result.stdout + result.stderr)
print(result.stdout[-1400:])
raise SystemExit(result.returncode)
