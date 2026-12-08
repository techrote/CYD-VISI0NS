"""Restore the exact source244 baseline through WANDERER's resident receiver."""
import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import sys

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[3]
sys.path.insert(0,str(HERE))
import prepare_new_board as pin
sys.path.insert(0,str(ROOT/'experiments/voxel-worlds-003/serial-ota-prototype'))
import qualify as q

BASE_COMMIT='244194ff7912dbb7edfe845def887e81677a584f'
BASE_TREE='ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b'
BASE_APP='a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da'


def require(condition,message):
    if not condition:
        raise ValueError(message)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--physical',action='store_true')
    parser.add_argument('--commit',action='store_true')
    parser.add_argument('--output',type=Path)
    args=parser.parse_args()
    package=ROOT/'experiments/voxel-worlds-003/evidence/fresh-cyd-intake-2026-12-08-001/bootstrap-source244-001/ota-app-only'
    good=q.package_info(package,pin.MAC,fault=False)
    require((good['source_commit'],good['source_tree_sha256'],good['source_dirty'],good['image_sha256'])==
            (BASE_COMMIT,BASE_TREE,False,BASE_APP),'Unexpected source244 package')
    if not args.physical and not args.commit:
        print('PLAN PASS: exact source244 package admitted with current root source tree; no port opened')
        return
    require(args.physical and args.commit and args.output is not None,'--physical --commit --output required')
    output=args.output.resolve()
    require(output.is_relative_to(HERE) and not output.exists(),'Fresh local output required')
    installed=json.loads((HERE/'install-candidate-002/receipt.json').read_text(encoding='utf-8'))
    require(installed['outcome']=='PASS','Successful candidate startup receipt required')
    operation=argparse.Namespace(suite='wanderer-return-source244',port='COM28',expected_mac=pin.MAC,package=package,fault_package=None)
    receipt=q.Receipt(output,operation)
    receipt.data.update(scope='Normal retained-UART app-only return to exact source244 baseline; no support writes')
    receipt.save()
    try:
        import serial
        serial_class=serial.Serial
        before=q.prepare_physical(operation,serial_class,receipt,good,None)
        q.check_dual_slot_snapshot(before,pin.MAC)
        ota=before['ota_status']
        require((ota['source_commit'],ota['source_tree_sha256'],ota['running_offset'])==
                (pin.COMMIT,pin.TREE,0x190000),'Expected qualified WANDERER in App1')
        receipt.data['last_valid_snapshot']=before
        receipt.save()
        original=q.uploader.request_hello

        def hello(*a,**kw):
            frame=original(*a,**kw)
            mac,board,source,capacity,offset,tree=q.protocol.HELLO.unpack(frame.payload)
            require((mac.hex(),board.split(b'\0')[0],source.hex(),capacity,offset,tree.hex())==
                    (pin.MAC.replace(':',''),b'ESP32-2432S028R',pin.COMMIT,0x180000,0x10000,pin.TREE),
                    'Return receiver HELLO differs; no START sent')
            return frame

        q.uploader.request_hello=hello
        try:
            result=q.commit_package_case(serial,serial_class,operation,good,receipt,fault=False,
                                         case_name='source244-return-retained-first-frame')
        finally:
            q.uploader.request_hello=original
        q.check_dual_slot_snapshot(result['snapshot_after'],pin.MAC)
        require(result['snapshot_after']['ota_status']['running_offset']==0x10000,'Return is not in App0')
        receipt.data.update(outcome='PASS',last_valid_snapshot=result['snapshot_after'])
    except BaseException as error:
        receipt.data.update(outcome='FAIL',failure=f'{type(error).__name__}: {error}')
        raise
    finally:
        receipt.data['finished_utc']=datetime.now(timezone.utc).isoformat()
        receipt.save()
    print('PASS: source244 restored in App0 VALID, first-frame self-test retained; COM28 closed')


if __name__=='__main__':
    main()
