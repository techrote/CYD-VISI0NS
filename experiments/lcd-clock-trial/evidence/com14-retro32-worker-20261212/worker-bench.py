r"""Dedicated COM14 worker. Caller must hold Global\CYD-Test-COM14."""
import argparse,json,re,serial,time
from pathlib import Path
cli=argparse.ArgumentParser()
cli.add_argument("fx",type=int);cli.add_argument("report",type=Path)
cli.add_argument("--after-reboot",action="store_true",help="Permit one exact probe if a confirmed reboot cleared qualification")
cli.add_argument("--dual",action="store_true",help="Only when an existing serial result shows a reason")
a=cli.parse_args()
if not 0<=a.fx<140 or a.report.exists():raise SystemExit("invalid FX ID or existing evidence path")
b=json.loads(Path(__file__).with_name('build.json').read_text(encoding='utf-8'))
def kv(s):return dict(x.split("=",1) for x in s.split(",")[1:] if "=" in x)
s=serial.Serial();s.port='COM14';s.baudrate=115200;s.timeout=.25;s.dtr=False;s.rts=False
def command(cmd,last,secs=15):
    s.write((cmd+'\n').encode('ascii'));s.flush();end=time.monotonic()+secs;rows=[]
    while time.monotonic()<end:
        line=s.readline().decode('ascii',errors='replace').strip()
        if not line:continue
        if line.startswith('ERROR,'):raise RuntimeError(line)
        rows.append(line)
        if line.startswith(last):return rows
    raise TimeoutError(cmd)
report={}
with s:
    d=kv(command('RETRO STATUS','RETRO_STATUS,')[-1])
    assert d['commit']==b['source_commit'] and d['identity']==f"VISIONS_BUILD:{b['source_commit'][:12]}:clean:{b['source_tree_sha256']}"
    assert (d['running_offset'],d['ota_state'],d['state_result'],d['qualification_scope'])==('65536','2','0','boot')
    initial=kv(command('LCD STATUS','LCD_STATUS,')[-1])
    assert (initial['rows'],initial['pipe'],initial['transfer'])==('16','1','stream')
    probe=None
    if initial['qualified']!='1':
        if not a.after_reboot:raise RuntimeError("No current qualification: verify a reboot before opting in to a single probe")
        probe=kv(command('LCD PROBE','LCD_PROBE,',30)[-1])
        assert (probe['pass'],probe['reference'],probe['fast'],probe['return'])==('1','0/0/0','0/0/0','0')
    results=[]; hashes=set();completed=False;recovered=None
    try:
        command('CORE 1' if a.dual else 'CORE 0','CORE,')
        for hz in (40,80,40):
            change=kv(command(f'LCD {hz}','LCD_CLOCK,')[-1]);assert change['write_hz']==str(hz*1000000)
            rows=command(f'BENCHONE {a.fx}','RETRO_EXACTNESS,',24)
            clock=kv(next(l for l in rows if l.startswith('BENCH_CLOCK,')))
            begin=kv(next(l for l in rows if l.startswith('BEGIN,')))
            cert=kv(rows[-1])
            summary=kv(next(l for l in rows if l.startswith('BENCH_RESULT,')))
            assert clock=={'write_hz':str(hz*1000000),'dual_rows':str(int(a.dual))}
            assert (begin['rows'],begin['transfer'],begin['pipe'],begin['samples'],begin['repetitions'])==('16','stream','1','40','3')
            assert cert['pass']=='1' and cert['serial4']==cert['runtime'] and summary['id']==str(a.fx)==cert['scene']
            hashes.add(cert['runtime'])
            results.append(dict(mhz=hz,fx=summary['name'],n=120,p50_us=int(summary['interval_p50_us']),p95_us=int(summary['interval_p95_us']),frame17=cert['runtime'],receipts=rows))
        assert len(hashes)==1
        completed=True
    finally:
        try:
            command('LCD 40','LCD_CLOCK,')
            command('CORE '+initial['dual_rows'],'CORE,')
            command('DEMO 133','OK,DEMO,')
            recovered=kv(command('LCD STATUS','LCD_STATUS,')[-1])
            assert (recovered['write_hz'],recovered['qualified'],recovered['dual_rows'])==('40000000','1',initial['dual_rows'])
        finally:
            report=dict(device='COM14',source=b['source_commit'],id=a.fx,dual=a.dual,qualification_reused=probe is None,probe=probe,
                        complete=completed,restored=recovered,rows=results)
            with a.report.open('x',encoding='utf-8') as f:json.dump(report,f,indent=2)
print(json.dumps(report,indent=2))

