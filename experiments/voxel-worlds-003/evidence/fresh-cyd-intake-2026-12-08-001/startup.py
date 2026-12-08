"""One COM28 RTS reset for first boot, retained UART, then identity/liveness only."""
import argparse
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import sys
import time

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[3]
sys.path.insert(0,str(HERE))
import prepare_bootstrap as prepared
sys.path.insert(0,str(ROOT/'experiments/voxel-worlds-003/serial-ota-prototype'))
import qualify as q


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--physical',action='store_true')
    p.add_argument('--reset-once',action='store_true')
    p.add_argument('--output',type=Path,required=True)
    a=p.parse_args()
    if not a.physical:
        p.error('--physical required')
    install=json.loads((HERE/'install-002/receipt.json').read_text(encoding='utf-8'))
    if install['outcome']!='FLASH_VERIFIED_NOT_YET_APP_QUALIFIED' or install['expected_mac']!=prepared.NEW_MAC:
        raise ValueError('Verified new-board install required')
    output=a.output.resolve()
    if not output.is_relative_to(HERE) or output.exists():
        raise ValueError('Fresh local output required')
    output.mkdir()
    log=q.RawUartLog(output/'uart.jsonl')
    port=None
    data=dict(outcome='RUNNING',expected_mac=prepared.NEW_MAC,port='COM28',reset_once=a.reset_once,
              scope='Initial startup and telemetry liveness; not FPS, panel readback or pending-OTA self-test proof',
              started_utc=datetime.now(timezone.utc).isoformat())

    def save():
        (output/'receipt.json').write_text(json.dumps(data,indent=2)+'\n',encoding='utf-8',newline='\n')

    def check(snapshot):
        q.check_dual_slot_snapshot(snapshot,prepared.NEW_MAC,allow_bootstrap_state=True)
        s,o=snapshot['status'],snapshot['ota_status']
        expected=dict(chip='ESP32-D0WD-V3',cpu_mhz=240,lcd_hz=40000000,flash_hz=40000000,
                      flash_bytes=4194304,psram_bytes=0,width=320,height=240,ready=True)
        for field,value in expected.items():
            if type(s.get(field)) is not type(value) or s[field]!=value:
                raise ValueError('Unexpected live hardware field: '+field)
        if o['source_commit']!=prepared.COMMIT or o['source_tree_sha256']!=prepared.TREE:
            raise ValueError('Unexpected live firmware source')

    save()
    try:
        import serial
        port,reader=q.open_status_port(serial.Serial,'COM28',log)
        if a.reset_once:
            log.event('initial_boot_rts_reset',dtr=False,assert_ms=100)
            port._raw.rts=True
            time.sleep(.1)
            port._raw.rts=False
            # Retain all startup bytes from the existing connection.
            reader.read_until(port,lambda records: q.snapshot_from(records) is not None,timeout=12)
            data['boot_snapshot']=q.snapshot_from(reader.records)
        first=q.read_status(port,reader,timeout=8)
        check(first)
        data['initial_snapshot']=first
        time.sleep(2)
        after=q.read_status(port,reader,timeout=8)
        check(after)
        if after['status']['step']<=first['status']['step']:
            raise ValueError('Application did not advance')
        data.update(outcome='BOOTSTRAP_IDENTITY_AND_LIVENESS_PASS',final_snapshot=after,
                    startup_events=reader.records,
                    pending_ota_self_test=('NOT_ASSERTED_BY_READ_ONLY_CHECK_ALREADY_VALID'
                        if after['ota_status']['image_state']==2 else 'NOT_APPLICABLE_BOOTSTRAP_UNDEFINED'))
    except BaseException as error:
        data.update(outcome='FAILED_NO_AUTOMATIC_RETRY',error=f'{type(error).__name__}: {error}')
        raise
    finally:
        if port is not None:
            port.force_close()
        log.close()
        data['finished_utc']=datetime.now(timezone.utc).isoformat()
        data['uart_sha256']=hashlib.sha256((output/'uart.jsonl').read_bytes()).hexdigest()
        save()
    print(data['outcome']+'; COM28 closed')


if __name__=='__main__':
    main()
