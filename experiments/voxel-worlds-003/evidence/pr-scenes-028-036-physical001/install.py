"""Root-only clean PR scene resident update; retained first-frame/VALID qualification.

No port is opened without --physical --commit. Fixed COM28/mission MAC, no ROM
or hardware reset. Reuses the already-qualified retained-session updater.
"""
import argparse
import json
from datetime import datetime, timezone
from pathlib import Path
import sys
import types
sys.path.insert(0,str(Path(__file__).resolve().parent.parent/'async-admission-physical001'))
import admission_rig as rig

MAC='b8:bb:11:82:b2:24'

def load_candidate(path):
    package=rig.core.load_package(path)
    metadata=json.loads((Path(package['path'])/'manifest.json').read_text(encoding='utf-8'))['build']
    rig.demand(package['source_dirty'] is False,'clean PR scene image required')
    rig.demand(metadata.get('environment')=='cyd-serial-ota-pr-scenes-028-036','PR scene lane required')
    for flag in ('-DVISIONS_PR_SCENES_028_036=1','-DVISIONS_STORMGLASS_LMN_EXPERIMENT=1',
                 '-DVISIONS_AMBER003_EXPERIMENT=1','-DVISIONS_AMBER003_BOOT_SELF_TEST=1'):
        rig.demand(flag in metadata.get('resolved_build_flags',[]),'missing build flag '+flag)
    rig.demand(metadata.get('optimization')=='O3' and metadata.get('dependency_optimization')=='O2','application O3/dependency O2 required')
    image=(Path(package['path'])/'firmware/firmware.bin').read_bytes()
    marker=f"VISIONS_BUILD:{package['source_commit'][:12]}:clean:{package['source_tree_sha256']}"
    rig.demand(image[:1]==b'\xe9' and marker.encode() in image,'ESP image/full source marker mismatch')
    return package

def check_install_identity(bundle,package):
    # The retained updater snapshots correlate status+ota_status, not the
    # capture rig's four-row quartet. Do not invent resource/touch records.
    rig.core.verify_identity(bundle,package)
    status=bundle['status']
    marker=f"VISIONS_BUILD:{package['source_commit'][:12]}:{'dirty' if package['source_dirty'] else 'clean'}:{package['source_tree_sha256']}"
    rig.demand(status.get('source')==package['source_commit'][:12] and status.get('build_identity')==marker,
               'retained install full source/tree marker differs')
    rig.demand(status.get('failure')=='' and status.get('touch_ready') is True,'retained install application not healthy')

def arguments(argv=None):
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--physical',action='store_true')
    p.add_argument('--commit',action='store_true')
    p.add_argument('--package',type=Path,required=True)
    p.add_argument('--baseline-package',type=Path,required=True)
    p.add_argument('--baseline-install-receipt',type=Path,required=True)
    p.add_argument('--output',type=Path,required=True)
    args=p.parse_args(argv)
    if not (args.physical and args.commit):
        p.error('No UART or update without both --physical and --commit')
    return args

def main():
    args=arguments()
    package=load_candidate(args.package)
    rig.demand(package['source_dirty'] is False,'freeze/commit source and build a clean image first')
    baseline=rig.core.load_package(args.baseline_package)
    baseline_install=rig.core.verify_install(args.baseline_install_receipt,baseline)
    ota=rig.ROOT/'experiments/voxel-worlds-003/serial-ota-prototype'
    sys.path.insert(0,str(ota))
    q=rig.base.load('admission_retained_qualification',ota/'qualify.py')
    good=q.package_info(args.package,MAC,False) # Current complete input tree/image admission.
    import serial
    serial_class=serial.Serial
    operation=types.SimpleNamespace(suite='install-only-retained-session',port='COM28',
        expected_mac=MAC,package=args.package,fault_package=None)
    receipt=q.Receipt(args.output,operation)
    receipt.data.update(expected_baseline_package=baseline,expected_baseline_installation=baseline_install,
        good_package={k:good[k] for k in ('path','source_commit','source_tree_sha256','source_dirty','image_sha256','image_bytes')},
        tool_sha256={str(path.relative_to(rig.ROOT)):rig.core.digest(path) for path in
            (Path(__file__).resolve(),Path(rig.__file__).resolve(),ota/'qualify.py',ota/'uploader.py',ota/'protocol.py')})
    try:
        before=q.prepare_physical(operation,serial_class,receipt,good,None)
        check_install_identity(before,baseline)
        receipt.data.pop('baseline_good_package',None) # The helper's label describes candidate, not running baseline.
        receipt.data['last_valid_snapshot']=before
        receipt.save()
        result=q.commit_package_case(serial,serial_class,operation,good,receipt,fault=False,
            case_name='commit-valid-retained-self-test')
        check_install_identity(result['snapshot_after'],package)
        rig.demand(result['snapshot_after']['status']['scene']=='amber003-worker','new image did not run worker startup')
        rig.demand(result['snapshot_after']['status']['compute'] is True,'worker startup disabled')
        rig.demand(result['snapshot_after']['status']['step']>=1,'worker startup step absent')
        receipt.data.update(last_valid_snapshot=result['snapshot_after'],outcome='PASS')
    except Exception as error:
        receipt.data.update(outcome='FAIL',error=f'{type(error).__name__}: {error}')
        raise
    finally:
        receipt.data['finished_utc']=datetime.now(timezone.utc).isoformat()
        receipt.save()
    print('PASS: retained first-frame self-test, exact source/tree and normal VALID PR-scene image worker startup; COM28 closed')

if __name__=='__main__':
    main()
