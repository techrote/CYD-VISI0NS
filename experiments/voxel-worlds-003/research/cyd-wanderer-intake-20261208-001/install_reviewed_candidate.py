"""Retained-UART, app-only qualification of the pinned WANDERER rift build.

No port opens unless --physical --commit are supplied. The matching isolated
checkout's unmodified package/source admission and protocol helpers are used.
"""
from __future__ import annotations

import argparse
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import prepare_new_board as pin

BASE_COMMIT = '244194ff7912dbb7edfe845def887e81677a584f'
BASE_TREE = 'ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b'


def require(condition, message):
    if not condition:
        raise ValueError(message)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--physical',action='store_true')
    parser.add_argument('--commit',action='store_true')
    parser.add_argument('--output',type=Path)
    args=parser.parse_args()
    sys.path.insert(0,str(pin.SOURCE/'experiments/voxel-worlds-003/serial-ota-prototype'))
    import qualify as q
    package=HERE/'new-board-rift-candidate-002/ota-app-only'
    frozen=json.loads((package.parent/'receipt.json').read_text(encoding='utf-8'))
    require(hashlib.sha256((package/'manifest.json').read_bytes()).hexdigest()==frozen['package_manifest_sha256'],
            'Manifest differs from frozen admission receipt')
    good=q.package_info(package,pin.MAC,fault=False)
    require((good['source_commit'],good['source_tree_sha256'],good['source_dirty'],good['image_sha256'],good['image_bytes'])==
            (pin.COMMIT,pin.TREE,True,pin.APP,710928), 'Unexpected candidate identity')
    print(f'Offline admission PASS: {pin.COMMIT} dirty tree {pin.TREE}; app {pin.APP}, 710928 bytes')
    if not args.physical and not args.commit:
        print('PLAN ONLY: require A6 VALID App0; HELLO App1; retained first-frame PASS and VALID. No port opened.')
        return
    require(args.physical and args.commit and args.output is not None,
            '--physical --commit --output are all required for hardware')
    output=args.output.resolve()
    require(output.is_relative_to(HERE) and not output.exists(), 'Fresh local output required')
    operation=argparse.Namespace(suite='wanderer-rift-candidate-first-frame',port='COM28',expected_mac=pin.MAC,
                                package=package,fault_package=None)
    receipt=q.Receipt(output,operation)
    receipt.data.update(scope='Qualification-only dual-OTA WANDERER bridge; app-only, no support-image writes',
                        candidate_provenance=frozen,
                        operator='Root; owner-authorized mission development update')
    receipt.save()
    try:
        import serial
        serial_class=serial.Serial
        before=q.prepare_physical(operation,serial_class,receipt,good,None)
        q.check_dual_slot_snapshot(before,pin.MAC)
        ota=before['ota_status']
        require((ota['source_commit'],ota['source_tree_sha256'],ota['running_offset'],ota['inactive_offset'])==
                (BASE_COMMIT,BASE_TREE,0x10000,0x190000), 'Expected protected A6 baseline in App0')
        profile=before['status']
        require((profile['width'],profile['height'],profile['cpu_mhz'],profile['lcd_hz'],profile['flash_bytes'])==
                (320,240,240,40000000,4194304),'Board profile changed')
        receipt.data['last_valid_snapshot']=before
        receipt.save()
        original_hello=q.uploader.request_hello

        def guarded_hello(*positional,**keywords):
            frame=original_hello(*positional,**keywords)
            mac,board,source,capacity,offset,tree=q.protocol.HELLO.unpack(frame.payload)
            require((mac.hex(),board.split(b'\0')[0],source.hex(),capacity,offset,tree.hex())==
                    (pin.MAC.replace(':',''),b'ESP32-2432S028R',BASE_COMMIT,0x180000,0x190000,BASE_TREE),
                    'Receiver HELLO does not match current App0/source/MAC/target; no START sent')
            return frame

        q.uploader.request_hello=guarded_hello
        try:
            result=q.commit_package_case(serial,serial_class,operation,good,receipt,fault=False,
                                         case_name='wanderer-rift-retained-first-frame')
        finally:
            q.uploader.request_hello=original_hello
        q.check_dual_slot_snapshot(result['snapshot_after'],pin.MAC)
        require(result['snapshot_after']['ota_status']['running_offset']==0x190000,'Candidate is not in App1')
        # Re-run source admission after the retained session has closed.
        q.package_info(package,pin.MAC,fault=False)
        receipt.data.update(outcome='PASS',last_valid_snapshot=result['snapshot_after'])
    except BaseException as error:
        receipt.data.update(outcome='FAIL',failure=f'{type(error).__name__}: {error}')
        raise
    finally:
        receipt.data['finished_utc']=datetime.now(timezone.utc).isoformat()
        receipt.save()
    print('PASS: WANDERER App1, retained first-frame self-test and VALID; COM28 closed')


if __name__=='__main__':
    main()
