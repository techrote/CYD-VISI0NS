#!/usr/bin/env python3
"""Offline published receipt audit. Not a firmware control or lease timer."""
import json,sys
SRC='e17f005369fea167f882cbb3eb4d90b88bc69881'
TAG='retro32-aqua-interference'
ORACLE='ec1b24bf'
def req(ok,why):
    if not ok:raise ValueError(why)
def fields(line):
    words=line.split(',')
    data=dict(w.split('=',1) for w in words[1:] if '=' in w)
    req(len(data)==len([w for w in words[1:] if '=' in w]),'duplicate field')
    return data
def audit(doc):
    req(doc['source']==SRC and doc['device']=='COM14','source/board')
    req(doc['complete'] and doc['qualification_reused'] and doc['probe'] is None,'incomplete or not reused')
    req(doc['id']==112 and doc['dual'] is False,'case/core')
    req([r['mhz'] for r in doc['rows']]==[40,80,40],'clock order')
    for i,r in enumerate(doc['rows']):
        c=r['receipts']
        req(len(c)==7,'incomplete transcript')
        req([x.split(',')[0] for x in c]==['BENCH_CLOCK','BEGIN','BENCH_RESULT','BENCH_HEAP','BENCH_ORACLE','END','RETRO_EXACTNESS'],'transcript protocol order')
        clk,start,res,heap,oracle,end,ex=map(fields,c)
        req(clk=={'write_hz':str(r['mhz']*1000000),'dual_rows':'0'},'observed clock/core')
        fixed=dict(scenes='1',rows='16',samples='40',repetitions='3',warmups='3',transfer='stream',pipe='1',interval_timing='task_yield',frame_timing='render_plus_dma_submit_pipelined',target_p95_us='31250')
        req(all(start.get(k)==v for k,v in fixed.items()) and c[1].startswith('BEGIN,BENCH32,'),'workload/control mismatch')
        req(c[5]=='END,BENCH32','missing exact end')
        req(res['id']=='112' and res['target']=='32' and r['fx']==res['name']==TAG,'FX identity')
        req(r['n']==int(start['samples'])*int(start['repetitions'])==120,'sample count')
        req(heap['integrity']=='1','heap check failed')
        req(r['frame17']==oracle['frame17']==ex['serial4']==ex['runtime']==ORACLE and ex['pass']=='1' and ex['scene']==oracle['scene']=='112','frame oracle')
        req(int(res['interval_p50_us'])==r['p50_us'] and int(res['interval_p95_us'])==r['p95_us'] and 0<r['p50_us']<=r['p95_us'],'interval summary')
        floor=1228800/(r['mhz'])
        req(r['p50_us']>=floor and r['p95_us']<=31250 and res['target_pass_p95']=='1','timing out of stated window')
    expect=dict(write_hz='40000000',qualified='1',lease_ms='0',dual_rows='0',rows='16',pipe='1',transfer='stream')
    req(doc['restored']==expect,'restoration not witnessed')
    return 'PASS: 3 exact workload receipts; 360 firmware intervals; restored 40 MHz'
if __name__=='__main__':print(audit(json.load(open(sys.argv[1]))))
