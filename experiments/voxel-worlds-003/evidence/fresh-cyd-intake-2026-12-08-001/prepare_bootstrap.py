"""Prepare a new-board-scoped copy of preserved firmware; no hardware access."""
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import shutil
import sys
HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
sys.path.insert(0, str(ROOT / 'tools'))
import evaluate
from source_tree_fingerprint import source_tree_sha256, source_tree_dirty
NEW_MAC = 'b4:a6:4a:7a:fd:a8'
OLD_MAC = 'b8:bb:11:82:b2:24'
COMMIT = '244194ff7912dbb7edfe845def887e81677a584f'
TREE = 'ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b'
APP = 'a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da'
EXPECTED = {'firmware/bootloader.bin': '3d234a7471f67b013686dabd4dee7c1fa915c9928463616a94bc9297acf1abf8', 'firmware/partitions.bin': 'ab7a19ebb0ea19e684687802f2d8f199225a270c6b7dd72d73e8a8876f382e73', 'firmware/boot_app0.bin': 'f94c5d786a7a8fab06ac5d10e33bf37711a6697636dc037559ea19cc410a17f0', 'firmware/firmware.bin': APP, 'partitions-dual-ota.csv': '79b5ddf11d975662d8a7a3ceb4297bcd7d3afeca04caed09cce293d781929f73'}

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def save(path, value):
    path.write_text(json.dumps(value, indent=2) + '\n', encoding='utf-8', newline='\n')

def main():
    if not (source_tree_sha256(ROOT) == TREE and (not source_tree_dirty(ROOT))):
        raise ValueError('Admission guard failed')
    original = HERE.parent / 'pr-scenes-batch-integration001/candidate-image-001'
    manifest, _ = evaluate.checked_installation(original, full=True)
    if not (manifest['source_commit'] == COMMIT and manifest['source_tree_sha256'] == TREE):
        raise ValueError('Admission guard failed')
    if not (manifest['target_mac'] == OLD_MAC and manifest['source_dirty'] is False):
        raise ValueError('Admission guard failed')
    if not set(manifest['files']) == set(EXPECTED):
        raise ValueError('Admission guard failed')
    for name, digest in EXPECTED.items():
        if not sha(original / name) == manifest['files'][name]['sha256'] == digest:
            raise ValueError(name)
    destination = HERE / 'bootstrap-source244-001'
    destination.mkdir(exist_ok=False)
    for name in EXPECTED:
        target = destination / name
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(original / name, target)
    (destination / 'original-manifest.json').write_bytes((original / 'manifest.json').read_bytes())
    manifest['target_mac'] = NEW_MAC
    manifest['onboarding'] = dict(scope='New-board-specific host admission only; all firmware bytes unchanged', source_package=str(original.relative_to(ROOT)).replace('\\', '/'), original_manifest_sha256=sha(original / 'manifest.json'), original_target_mac=OLD_MAC, new_target_mac=NEW_MAC, new_board_physical_qualification='NOT_RUN', flashing_authorization='REQUIRED_BEFORE_ANY_WRITE')
    save(destination / 'manifest.json', manifest)
    companion = destination / 'ota-app-only'
    (companion / 'firmware').mkdir(parents=True)
    shutil.copyfile(original / 'ota-app-only/firmware/firmware.bin', companion / 'firmware/firmware.bin')
    app_manifest = json.loads((original / 'ota-app-only/manifest.json').read_text(encoding='utf-8'))
    if not (app_manifest['target_mac'] == OLD_MAC and app_manifest['source_commit'] == COMMIT):
        raise ValueError('Admission guard failed')
    app_manifest['target_mac'] = NEW_MAC
    app_manifest['onboarding'] = manifest['onboarding']
    save(companion / 'manifest.json', app_manifest)
    admitted, images = evaluate.checked_installation(destination, full=True)
    if not (admitted == manifest and len(images) == 4):
        raise ValueError('Admission guard failed')
    if not sha(companion / 'firmware/firmware.bin') == APP:
        raise ValueError('Admission guard failed')
    (destination / 'README.md').write_text('# Fresh CYD bootstrap — awaiting owner authorization\n\nTarget COM28/MAC `' + NEW_MAC + '`; classic ESP32-D0WD-V3 rev3.1, identified4MiB flash.\n\nThis copies preserved source `' + COMMIT + '` firmware without rebuilding or altering binary bytes. Only host target-MAC admission metadata changes. Old board packages and receipts remain unchanged. Original manifest is retained. No qualification on this new board is claimed.\n\nProposed one-time writes: bootloader0x1000, table0x8000, OTA seed0xe000, application0x10000. No full-chip erase or eFuse changes. Require owner approval, new-board MAC recheck, private complete4MiB backup and original layout review before writing. Then verify flash/readback and first-frame/live serial identity. Later application updates use only ota-app-only through the resident serial loader.\n', encoding='utf-8', newline='\n')
    save(HERE / 'bootstrap-preparation-001.json', dict(outcome='PREPARED_NOT_FLASHED_AWAITING_OWNER_AUTHORIZATION', prepared_utc=datetime.now(timezone.utc).isoformat(), target_mac=NEW_MAC, old_target_mac=OLD_MAC, source_commit=COMMIT, source_tree_sha256=TREE, original_manifest_sha256=sha(original / 'manifest.json'), new_manifest_sha256=sha(destination / 'manifest.json'), images=EXPECTED, full_install_offline_validation='PASS', original_package_unchanged=True))
    print('PASS: new-board package prepared; firmware bytes unchanged; no hardware access or flash')
if __name__ == '__main__':
    main()
