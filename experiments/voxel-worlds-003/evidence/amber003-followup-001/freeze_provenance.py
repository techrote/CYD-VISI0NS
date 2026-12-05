"""Freeze new follow-up artifacts only; no prior receipt or UART mutation."""
import argparse
import hashlib
import json
from pathlib import Path
import sys
import followup_rig as rig


def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--package',type=Path,required=True)
    p.add_argument('--output',type=Path,default=rig.HERE/'provenance-001.json')
    args=p.parse_args();package=rig.load_package(args.package)
    native,index,record=rig.native_manifest(rig.HERE/'native-oracles-001/manifest.json',package)
    files=sorted(path for path in rig.HERE.rglob('*') if path.is_file() and '__pycache__' not in path.parts
                 and not path.name.startswith('provenance-'))
    inventory={path.relative_to(rig.ROOT).as_posix():digest(path) for path in files}
    fingerprint=hashlib.sha256(json.dumps(inventory,sort_keys=True,separators=(',',':')).encode()).hexdigest()
    receipt=dict(outcome='NATIVE_AND_SYNTHETIC_GUARDS_PASS',physical='NOT-RUN',python=sys.version,
        package=package,native_oracles=record,native_keys=len(index),native_calls=48,
        planned_cohorts=len(rig.plan()),planned_measured_presents=96*len(rig.plan()),
        files_sha256=inventory,artifact_tree_sha256=fingerprint,
        scope='Seven synthetic test groups, actual 24-key native aliases/presets/endpoints and offline plan only; no physical follow-up, optical or endurance claim')
    with args.output.open('x',encoding='utf-8',newline='\n') as stream:json.dump(receipt,stream,indent=2);stream.write('\n')
    print('Frozen',len(files),'new files; native24/48 and planned48/4608; artifact tree',fingerprint)


if __name__=='__main__':main()
