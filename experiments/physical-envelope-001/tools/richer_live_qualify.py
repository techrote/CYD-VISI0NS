"""Guarded continuous 114-scene tour, status/control and memory evidence."""
import argparse,hashlib,json,time
from pathlib import Path
from richer_campaign import RichCapture,unique_record,require

def verify(directory):
    r=json.loads((directory/'receipt.json').read_text())
    require(r.get('status')=='complete' and r.get('mode')=='continuous_gallery','incomplete or wrong capture mode')
    require(r.get('port')=='COM28','unexpected port')
    require(hashlib.sha256(Path(r['firmware_path']).read_bytes()).hexdigest()==r['firmware_sha256'],'firmware mismatch')
    raw=(directory/'serial-rx.bin').read_bytes()
    require(hashlib.sha256(raw).hexdigest()==r['serial_rx_sha256'],'raw serial hash mismatch')
    events=[json.loads(line) for line in (directory/'events.jsonl').read_text().splitlines()]
    require([e['rx'] for e in events if 'rx' in e]==raw.decode().splitlines(),'raw/event mismatch')
    require('mac=b8:bb:11:82:b2:24' in r.get('richer_id',''),'mission MAC mismatch')
    observations=r['observations'];previous=-1
    for item in observations:
        status=item['status'];tick=int(status['tick'])
        require(status['active']=='1' and status['gallery']=='1' and status['polar_sram']=='1','renderer state changed')
        require(tick>previous,'tick stalled or restarted');previous=tick
    require('HEAP_INTEGRITY,all=1' in r['memory_before'] and 'HEAP_INTEGRITY,all=1' in r['memory_after'],'heap integrity failed')
    require(r['final_status']['active']=='1' and r['end_state']=='richer_gallery_12s','wrong final state')
    return dict(result='PASS',observations=len(observations),elapsed_seconds=r['elapsed_seconds'],serial_rx_sha256=r['serial_rx_sha256'])

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--firmware',type=Path);p.add_argument('--output',type=Path);p.add_argument('--verify',type=Path)
    p.add_argument('--seconds',type=int,default=360);p.add_argument('--plan-only',action='store_true')
    a=p.parse_args()
    if a.verify:print(json.dumps(verify(a.verify),indent=2));return
    require(a.firmware is not None and a.output is not None,'firmware and output required')
    require(a.firmware.is_file(),'firmware missing');require(30<=a.seconds<=3600,'seconds30..3600')
    if a.plan_only:print(json.dumps(dict(port='COM28',seconds=a.seconds,gallery_seconds=3,opens_serial=False)));return
    c=RichCapture(a.firmware,'O3',a.output);c.receipt['mode']='continuous_gallery';complete=False;observations=[]
    try:
        c.start();c.set_transport('stream',16,1)
        c.transact('RICH LUT 1','END,RICH')
        before=c.transact('MEM','END,MEMORY')
        c.transact('RICH GALLERY 3','END,RICH')
        started=time.monotonic();previous_tick=None
        while time.monotonic()-started<a.seconds:
            c.hold_live(min(20,a.seconds-(time.monotonic()-started)))
            status=unique_record(c.transact('RICH STATUS','END,RICH'),'RICH_STATUS')
            require(status.get('active')=='1' and status.get('gallery')=='1','gallery stopped')
            require(status.get('polar_sram')=='1','SRAM mode lost')
            tick=int(status['tick'])
            if previous_tick is not None:require(tick>previous_tick,'frame tick stalled or restarted')
            observations.append(dict(elapsed_seconds=time.monotonic()-started,status=status))
            previous_tick=tick
            # A small reversible live deformation, without resetting the tour.
            amount=144 if len(observations)%2 else 128
            ack=c.transact(f'RICH SET amount {amount}','END,RICH')
            require(any(s.startswith('OK,RICH_SET,') for s in ack),'live modulation failed')
            c.receipt.update(observations=observations,elapsed_seconds=time.monotonic()-started);c.save()
        after=c.transact('MEM','END,MEMORY')
        require('HEAP_INTEGRITY,all=1' in before and 'HEAP_INTEGRITY,all=1' in after,'heap integrity failed')
        c.transact('RICH SET amount 128','END,RICH');c.transact('RICH GALLERY 12','END,RICH')
        final=unique_record(c.transact('RICH STATUS','END,RICH'),'RICH_STATUS')
        require(final.get('active')=='1','final gallery inactive')
        c.receipt.update(status='complete',memory_before=before,memory_after=after,final_status=final,
                         observations=observations,elapsed_seconds=time.monotonic()-started)
        complete=True
    except Exception as exc:c.receipt.update(status='incomplete',error=str(exc));raise
    finally:
        c.close(complete)
        if complete:c.receipt['end_state']='richer_gallery_12s';c.save()
    (a.output/'summary.json').write_text(json.dumps(c.receipt,indent=2)+'\n')
    print(json.dumps(dict(status='complete',observations=len(observations),end_state='richer_gallery_12s')))
if __name__=='__main__':main()
