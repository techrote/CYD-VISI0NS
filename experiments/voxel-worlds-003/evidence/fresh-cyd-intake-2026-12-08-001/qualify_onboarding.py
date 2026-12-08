"""Single normal resident commit with retained first-frame/VALID proof on new CYD."""
import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import sys

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[3]
sys.path.insert(0,str(HERE))
import prepare_bootstrap as prepared
sys.path.insert(0,str(ROOT/'experiments/voxel-worlds-003/serial-ota-prototype'))
import qualify as q


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--physical',action='store_true')
    p.add_argument('--commit',action='store_true')
    p.add_argument('--output',type=Path,required=True)
    a=p.parse_args()
    if not a.physical or not a.commit:
        p.error('--physical --commit required')
    initial=json.loads((HERE/'startup-001/receipt.json').read_text(encoding='utf-8'))
    if initial['outcome']!='BOOTSTRAP_IDENTITY_AND_LIVENESS_PASS':
        raise ValueError('Successful new-board startup required')
    package=HERE/'bootstrap-source244-001/ota-app-only'
    good=q.package_info(package,prepared.NEW_MAC,fault=False)
    if (good['source_commit'],good['source_tree_sha256'],good['image_sha256'],good['source_dirty']) != (
            prepared.COMMIT,prepared.TREE,prepared.APP,False):
        raise ValueError('Unexpected qualified image identity')
    output=a.output.resolve()
    if not output.is_relative_to(HERE) or output.exists():
        raise ValueError('Fresh local output required')
    operation=argparse.Namespace(suite='fresh-board-one-normal-commit',port='COM28',expected_mac=prepared.NEW_MAC,
                                package=package,fault_package=None)
    receipt=q.Receipt(output,operation)
    receipt.data.update(scope='One normal resident update/first-frame/VALID; no fault, rollback, timing or optical claim',
                        owner_authorization='Authorize installation and startup qualification')
    receipt.save()
    try:
        import serial
        serial_class=serial.Serial
        before=q.prepare_physical(operation,serial_class,receipt,good,None)
        if (before['ota_status']['source_commit'],before['ota_status']['source_tree_sha256'],
                before['ota_status']['running_offset'])!=(prepared.COMMIT,prepared.TREE,0x10000):
            raise ValueError('Initial bootstrap source or slot differs')
        receipt.data['last_valid_snapshot']=before
        receipt.save()
        result=q.commit_package_case(serial,serial_class,operation,good,receipt,fault=False,
                                     case_name='normal-commit-retained-first-frame')
        q.check_dual_slot_snapshot(result['snapshot_after'],prepared.NEW_MAC)
        receipt.data.update(outcome='PASS',last_valid_snapshot=result['snapshot_after'])
    except BaseException as error:
        receipt.data.update(outcome='FAIL',failure=f'{type(error).__name__}: {error}')
        raise
    finally:
        receipt.data['finished_utc']=datetime.now(timezone.utc).isoformat()
        receipt.save()
    print('PASS: resident update, retained first-frame self-test and selected/running VALID; COM28 closed')


if __name__=='__main__':
    main()
