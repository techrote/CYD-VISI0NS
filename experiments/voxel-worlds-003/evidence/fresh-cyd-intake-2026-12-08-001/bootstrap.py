"""Explicit one-board bootstrap. Default is offline plan; never relax old guards."""
import argparse
from datetime import datetime, timezone
import hashlib
import hmac
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
sys.path.insert(0, str(HERE))
import prepare_bootstrap as prepared
MAC = prepared.NEW_MAC
TABLE_SHA = '8edc409c4d09a6ac4cb2b3029ad9aaf2edcd2c5e0e89137861b1018a7d21ee15'
BACKUP_SHA = '28cc552e78e33db41fa58816cc28e2d04b01cb1458366f021a2e6750809acb5f'
BACKUP = Path('C:/Users/_/AppData/Local/CYD-private/fresh-cyd-b4a64a7afda8-20261208-001/full-flash-private.bin')
PACKAGE = HERE / 'bootstrap-source244-001'
ESPTOOL = Path.home()/'.platformio/packages/tool-esptoolpy/esptool.py'
ESPTOOL_SHA = '7e6833367b891629474c7717eb1689178377c1b13be286016ef72ee2c4e269a9'

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def admit():
    if not ESPTOOL.is_file() or sha(ESPTOOL) != ESPTOOL_SHA:
        raise ValueError('Pinned esptool entry changed or missing')
    manifest, images = prepared.evaluate.checked_installation(PACKAGE, full=True)
    if not manifest['target_mac'] == MAC:
        raise ValueError('Admission guard failed')
    if not (manifest['source_commit'] == prepared.COMMIT and manifest['source_tree_sha256'] == prepared.TREE):
        raise ValueError('Admission guard failed')
    if not (manifest['source_dirty'] is False and manifest['qualification_fault'] is False):
        raise ValueError('Admission guard failed')
    if not set(manifest['files']) == set(prepared.EXPECTED):
        raise ValueError('Admission guard failed')
    for name, digest in prepared.EXPECTED.items():
        if not sha(PACKAGE / name) == manifest['files'][name]['sha256'] == digest:
            raise ValueError(name)
    if not (prepared.source_tree_sha256(ROOT) == prepared.TREE and (not prepared.source_tree_dirty(ROOT))):
        raise ValueError('Admission guard failed')
    if not BACKUP.resolve().is_relative_to(Path('C:/Users/_/AppData/Local/CYD-private').resolve()):
        raise ValueError('Admission guard failed')
    if not (BACKUP.stat().st_size == 4194304 and sha(BACKUP) == BACKUP_SHA):
        raise ValueError('Admission guard failed')
    if not hashlib.sha256(BACKUP.read_bytes()[32768:36864]).hexdigest() == TABLE_SHA:
        raise ValueError('Admission guard failed')
    return (manifest, images)

def validate_rom_mac(command, text):
    observed = re.findall(r'MAC:\s*((?:[0-9a-fA-F]{2}:){5}[0-9a-fA-F]{2})', text)
    if command == 'read_mac' and not observed:
        raise ValueError('Explicit ROM identity probe returned no MAC')
    if any(mac.lower() != MAC for mac in observed):
        raise ValueError('ROM MAC mismatch')

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--execute', action='store_true')
    parser.add_argument('--owner-authorized', action='store_true')
    parser.add_argument('--output', type=Path)
    a = parser.parse_args()
    manifest, images = admit()
    plan = dict(outcome='OFFLINE_PLAN_ONLY', port='COM28', expected_mac=MAC, original_factory_table_sha256=TABLE_SHA, backup_sha256=BACKUP_SHA, app_sha256=prepared.APP, source_commit=prepared.COMMIT, writes=[dict(offset=hex(offset), file=path.relative_to(HERE).as_posix(), sha256=sha(path)) for offset, path in images], scope='One-time replace factory bootloader/table/OTA seed/app; no eFuse or full-chip erase; old guard unchanged')
    plan.update(pinned_esptool_path=str(ESPTOOL), pinned_esptool_entry_sha256=ESPTOOL_SHA,
                pinned_esptool_version='4.11.0', package_manifest_sha256=sha(PACKAGE/'manifest.json'))
    if not a.execute:
        if a.owner_authorized or a.output:
            parser.error('--owner-authorized/--output require --execute')
        print(json.dumps(plan, indent=2))
        return
    if not a.owner_authorized or a.output is None:
        parser.error('execution requires owner authorization and fresh --output')
    output = a.output.resolve()
    if not (output.is_relative_to(HERE) and (not output.exists())):
        raise ValueError('Admission guard failed')
    output.mkdir()
    receipt = dict(plan, outcome='PREPARING', started_utc=datetime.now(timezone.utc).isoformat(), owner_authorized=True, commands=[])

    def save():
        (output / 'receipt.json').write_text(json.dumps(receipt, indent=2) + '\n', encoding='utf-8', newline='\n')

    def rom(*args):
        if sha(ESPTOOL) != ESPTOOL_SHA:
            raise ValueError('Pinned esptool changed during operation')
        command = [sys.executable, str(ESPTOOL), '--chip', 'esp32', '--port', 'COM28', '--baud', '460800', '--before', 'no_reset', '--after', 'no_reset', *args]
        result = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, cwd=ROOT)
        log = output / f"{len(receipt['commands']):02d}-{args[0]}.log"
        log.write_bytes(result.stdout)
        receipt['commands'].append(dict(argv=command, exit_code=result.returncode, log=log.name, sha256=sha(log)))
        save()
        if not result.returncode == 0:
            raise ValueError('ROM command failed; no automatic retry')
        text = result.stdout.decode('utf-8', errors='replace')
        validate_rom_mac(args[0], text)
        return text
    save()
    try:
        rom('read_mac')
        flash = rom('flash_id')
        if not 'Detected flash size: 4MB' in flash:
            raise ValueError('Admission guard failed')
        current_table = output / 'factory-table-before-write.bin'
        rom('read_flash', '0x8000', '0x1000', str(current_table))
        if not sha(current_table) == TABLE_SHA:
            raise ValueError('Observed factory table changed; refuse migration')
        staged = output / 'staged'
        staged.mkdir()
        selected = []
        for offset, path in images:
            target = staged / path.name
            shutil.copyfile(path, target)
            if not sha(target) == prepared.EXPECTED['firmware/' + path.name]:
                raise ValueError('Admission guard failed')
            selected.append((offset, target))
        confirmation = f'INSTALL {MAC} {prepared.APP} {BACKUP_SHA} {TABLE_SHA} {sha(PACKAGE / "manifest.json")} {json.dumps(str(BACKUP.resolve()))}'
        receipt.update(outcome='AWAITING_SOFTWARE_CONFIRMATION', required_confirmation=confirmation)
        save()
        print(json.dumps(plan, indent=2), flush=True)
        print(confirmation, flush=True)
        if not hmac.compare_digest(input('Confirm fresh-board install: ').strip(), confirmation):
            raise ValueError('Confirmation mismatch')
        admit()
        if sha(PACKAGE/'manifest.json') != plan['package_manifest_sha256']:
            raise ValueError('Package manifest changed after confirmation')
        table_recheck = output/'factory-table-after-confirmation.bin'
        rom('read_flash', '0x8000', '0x1000', str(table_recheck))
        if sha(table_recheck) != TABLE_SHA:
            raise ValueError('Factory table changed after confirmation')
        rom('read_mac')
        for _, path in selected:
            if not sha(path) == prepared.EXPECTED['firmware/' + path.name]:
                raise ValueError('Admission guard failed')
        receipt['outcome'] = 'WRITING'
        save()
        arguments = [value for offset, path in selected for value in (hex(offset), str(path))]
        rom('write_flash', *arguments)
        rom('verify_flash', *arguments)
        receipt['outcome'] = 'FLASH_VERIFIED_NOT_YET_APP_QUALIFIED'
        print('Flash verified; app startup/self-test still requires reset and qualification.', flush=True)
    except BaseException as error:
        receipt.update(outcome='FAILED_NO_AUTOMATIC_RETRY', error=f'{type(error).__name__}: {error}')
        raise
    finally:
        receipt['finished_utc'] = datetime.now(timezone.utc).isoformat()
        save()
if __name__ == '__main__':
    main()
