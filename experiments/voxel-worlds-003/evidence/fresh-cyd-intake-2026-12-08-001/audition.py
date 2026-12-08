"""New-board Aurora Fjords controls and liveness, with no benchmark or reset."""
from datetime import datetime,timezone
import argparse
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
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output',type=Path,default=HERE/'audition-001')
    args=parser.parse_args()
    prior=json.loads((HERE/'resident-qualification-001/receipt.json').read_text(encoding='utf-8'))
    if prior['outcome']!='PASS' or prior['expected_mac']!=prepared.NEW_MAC:
        raise ValueError('New-board resident qualification PASS required')
    out=args.output.resolve()
    if not out.is_relative_to(HERE) or out.exists():
        raise ValueError('Fresh local output required')
    out.mkdir()
    log=q.RawUartLog(out/'uart.jsonl')
    data=dict(outcome='RUNNING',port='COM28',expected_mac=prepared.NEW_MAC,commands=[],
              started_utc=datetime.now(timezone.utc).isoformat(),scope='Control and software liveness only; no FPS or panel-readback claim')
    port=None
    expected={}
    def save():
        (out/'receipt.json').write_text(json.dumps(data,indent=2)+'\n',encoding='utf-8',newline='\n')
    try:
        import serial
        port,reader=q.open_status_port(serial.Serial,'COM28',log)
        def command(text,changes=None):
            rid=97000+len(data['commands'])
            start=len(reader.records)
            port.write(f'@{rid} {text}\n'.encode('ascii'));port.flush()
            reader.read_until(port,lambda records:len([r for r in records[start:] if r.get('request_id')==rid and r.get('type') in ('status','touch_status','resource_status','ota_status')])==4,timeout=10)
            rows=[r for r in reader.records[start:] if r.get('request_id')==rid]
            if len(rows)!=4 or len({r.get('type') for r in rows})!=4:
                raise ValueError('Incorrect status quartet')
            bundle={r['type']:r for r in rows}
            q.check_dual_slot_snapshot(bundle,prepared.NEW_MAC)
            if bundle['ota_status']['source_commit']!=prepared.COMMIT or bundle['ota_status']['source_tree_sha256']!=prepared.TREE:
                raise ValueError('Source mismatch')
            if changes:expected.update(changes)
            for key,value in expected.items():
                if type(bundle['status'].get(key)) is not type(value) or bundle['status'][key]!=value:
                    raise ValueError('Control/status differs: '+key)
            data['commands'].append(dict(request_id=rid,command=text,status=bundle))
            save();return bundle
        data['initial_status']=command('status')
        settings=(('scene atlas-celestial',dict(scene='atlas-celestial',preset=0,seed=1096043587)),
                  ('preset 0',dict(preset=0)),('palette 2',dict(palette=2)),
                  ('hud 0',dict(hud=False)),('damage 0',dict(damage=False)),
                  ('transport window',dict(transport='window')),('pipeline 16',dict(strip_rows=16)),
                  ('compute 1',dict(compute=True)),('parallel 1',dict(parallel=True)),
                  ('prepare 1',dict(prepare_before_wait=True)),('batch 1',dict(batch_updates=True)),
                  ('benchsteps 1',dict(bench_steps=1)),('cap 30',dict(cap_fps=30)),
                  ('horizon auto',dict(horizon_override_row=-1)),
                  ('params 0.5 0.5',dict(x=.5,y=.5)),('pause 0',dict(paused=False)))
        for text,changes in settings:before=command(text,changes)
        time.sleep(2)
        after=command('status')
        if after['status']['step']<=before['status']['step']:
            raise ValueError('No App advancement')
        data.update(outcome='AUDITION_CONFIGURED_AND_ADVANCING',final_status=after)
    except BaseException as error:
        data.update(outcome='FAILED_NO_AUTOMATIC_RETRY',error=f'{type(error).__name__}: {error}')
        raise
    finally:
        if port is not None:port.force_close()
        log.close()
        data['finished_utc']=datetime.now(timezone.utc).isoformat()
        data['uart_sha256']=hashlib.sha256((out/'uart.jsonl').read_bytes()).hexdigest()
        save()
    print(data['outcome']+'; COM28 closed')


if __name__=='__main__':main()
