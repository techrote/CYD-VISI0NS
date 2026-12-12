import copy,json
from audit import audit
x=json.load(open('actual.json'));print(audit(x))
def replace(d,row,line,string):
 d['rows'][row]['receipts'][line]=string
tests={
 'missing end':lambda d:d['rows'][1]['receipts'].pop(5),
 'stale scene':lambda d:replace(d,1,4,'BENCH_ORACLE,scene=110,frame17=ec1b24bf'),
 'wrong runtime hash':lambda d:replace(d,1,6,'RETRO_EXACTNESS,scene=112,serial4=ec1b24bf,runtime=deadbeef,pass=1'),
 'silent 40 MHz fallback':lambda d:replace(d,1,0,'BENCH_CLOCK,write_hz=40000000,dual_rows=0'),
 'uncleared lease':lambda d:d['restored'].update(lease_ms='9000'),
 'copied wrong sample count':lambda d:d['rows'][1].update(n=121),
 'cached wrong p95':lambda d:d['rows'][1].update(p95_us=15410),
 'inadvertent dual routing':lambda d:replace(d,1,0,'BENCH_CLOCK,write_hz=80000000,dual_rows=1'),
 'duplicate field':lambda d:replace(d,1,0,'BENCH_CLOCK,write_hz=40000000,write_hz=80000000,dual_rows=0'),
 'restoration absent':lambda d:d.pop('restored'),
}
for label,change in tests.items():
 d=copy.deepcopy(x);change(d)
 try:audit(d)
 except (ValueError, KeyError) as e:print(label, 'REJECTED',e)
 else:raise AssertionError(label)
