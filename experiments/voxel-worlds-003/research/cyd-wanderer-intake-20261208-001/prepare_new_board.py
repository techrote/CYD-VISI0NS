"""Freeze the independently patched WANDERER OTA build for this mission board.

Offline only. The source checkout owns package admission; this does not change
VISI0NS' global target identity or its installed partition map.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys
import zipfile

HERE = Path(__file__).resolve().parent
SOURCE = Path('C:/cyd-diviner/reviews/cyd-wanderer-intake-20261208-001/exp-amber-rift-ota')
COMMIT = '8a5cab55e814993361ba0aa3724746eacaa110a4'
TREE = '3b75333361c2826498520ef2a18dd76845cc1bfa3039df050f2c4a949ace259e'
APP = 'b3d1c6150de5d8d716b009e31b24fcef4c80c5b12e6b45f55769395fc16fe4f2'
MAC = 'b4:a6:4a:7a:fd:a8'
ENV = 'cyd-serial-ota-wanderer-rift'


def sha(data):
    return hashlib.sha256(data).hexdigest()


def prepare(output: Path):
    output = output.resolve()
    if output.exists() or not output.is_relative_to(HERE):
        raise ValueError('A fresh local output directory is required')
    sys.path.insert(0, str(SOURCE / 'tools'))
    from source_tree_fingerprint import source_tree_sha256, source_tree_dirty, EXACT_PATHS, PREFIXES
    sys.path.insert(0, str(SOURCE / 'experiments/voxel-worlds-003/serial-ota-prototype'))
    import uploader
    actual_commit = subprocess.check_output(['git', '-C', str(SOURCE), 'rev-parse', 'HEAD'], text=True).strip()
    if (actual_commit, source_tree_sha256(SOURCE), source_tree_dirty(SOURCE)) != (COMMIT, TREE, True):
        raise ValueError('WANDERER source checkout no longer matches the reviewed build')
    original = SOURCE / 'out/new-board-rift-package-001/ota-app-only'
    old = json.loads((original / 'manifest.json').read_text(encoding='utf-8'))
    _, image, source, tree, dirty = uploader.checked_package(original, allow_dirty=True)
    if (source, tree, dirty, sha(image), len(image)) != (COMMIT, TREE, True, APP, 710928):
        raise ValueError('Reviewed candidate image or marker differs')
    # Bind the host manifest to the new specimen; keep compiled bytes identical.
    output.mkdir(parents=True)
    package = output / 'ota-app-only'
    shutil.copytree(original, package)
    (output / 'original-old-board-manifest.json').write_bytes((original / 'manifest.json').read_bytes())
    (output / 'original-old-board-README.md').write_bytes((original / 'README.md').read_bytes())
    old['target_mac'] = MAC
    old['lineage'] = {
        'candidate': 'CYD-WANDERER side-chasms #55 qualification-only dual-OTA bridge',
        'donor_commit': '69d3be9dae2cb960f6c99d2cdbf5acb4e69e5f3e',
        'base_visi0ns_commit': COMMIT,
        'build_environment': ENV,
        'application_optimization': 'O2',
        'target_rebinding_only': True,
        'physical_board_tested': False,
        'support_images_to_write': [],
    }
    (package / 'manifest.json').write_text(json.dumps(old, indent=2)+'\n', encoding='utf-8')
    (package / 'README.md').write_text(f'''# WANDERER Rift: new-board app-only qualification package

OFFLINE REVIEW ONLY until the retained-session install receipt passes.
Target: COM28, MAC `{MAC}`. Source `{COMMIT}` plus the archived dirty overlay;
input tree `{TREE}`. Environment `{ENV}`, O2, native320x240, CPU240/LCD40 MHz.
App710928 bytes SHA256 `{APP}`. This is not source244 firmware.

The original old-board manifest/README are retained one level above for lineage;
their operator commands are historical and must not be used for this board.

Use the scoped `install_reviewed_candidate.py` in this research directory.
Without flags it performs offline admission only. Its explicit physical path
requires the protected source244 App0 VALID and checks the receiver advertises
App1 0x190000/0x180000 before START, then captures first-frame PASS and VALID.
Root is sole serial owner and supplies software confirmation under the existing
mission authorization. No BOOT/RESET is required for this resident update.

The manifest's0x10000 offset is the inherited app-only protocol convention;
the receiver writes only its advertised inactive partition. This package contains
no bootloader, partition table, OTA seed or filesystem writes. Do not use stock
WANDERER flashing scripts, PlatformIO upload or the root source244 uploader:
the latter should reject this independent source tree. Matching isolated source
checkout and byte archive are recorded in the companion receipt.

Physical touch, FPS, visuals and route/steering behavior remain unqualified.
''', encoding='utf-8')
    checked = uploader.checked_package(package, allow_dirty=True)
    if checked[0]['target_mac'] != MAC or sha(checked[1]) != APP:
        raise ValueError('Rebound package admission failed')
    names = subprocess.check_output(['git','-C',str(SOURCE),'ls-files','-z','--cached','--others','--exclude-standard']).decode().split('\0')
    entries = []
    with zipfile.ZipFile(output/'source-inputs.zip', 'w', compression=zipfile.ZIP_DEFLATED) as archive:
        for name in sorted(set(names)):
            if name and (name.startswith(PREFIXES) or name in EXACT_PATHS):
                data = (SOURCE/name).read_bytes()
                archive.writestr(name, data)
                entries.append({'file':name,'bytes':len(data),'sha256':sha(data)})
    receipt = {
        'schema':1, 'outcome':'OFFLINE_PACKAGE_ADMITTED_NOT_INSTALLED',
        'source_checkout':str(SOURCE), 'source_commit':COMMIT,
        'source_tree_sha256':TREE,'source_dirty':True,'target_mac':MAC,
        'build_environment':ENV,'image_bytes':len(image),'image_sha256':APP,
        'package_manifest_sha256':sha((package/'manifest.json').read_bytes()),
        'source_archive_sha256':sha((output/'source-inputs.zip').read_bytes()),
        'source_inputs':entries,
        'scope':'New-MAC manifest and byte-preserved patched source archive; no hardware opened. Logical manifest offset is protocol convention; physical receiver must advertise inactive App1 0x190000.',
    }
    (output/'receipt.json').write_text(json.dumps(receipt,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({k:v for k,v in receipt.items() if k!='source_inputs'},indent=2))


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output',type=Path,required=True)
    prepare(parser.parse_args().output)
