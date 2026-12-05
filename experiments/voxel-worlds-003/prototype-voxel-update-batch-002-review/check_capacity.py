"""Independent format/ring bounds for the generated batch002 production main."""
from pathlib import Path
import hashlib,json,re
HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[2]
MAIN=HERE.parent/'prototype-voxel-update-batch-002/candidate/src/platform/esp32/main.cpp'
LITERAL=r'"(?:\\.|[^"\\])*"'
CALL=re.compile(r'telemetry\.(?:tryLine|line)\(\s*((?:'+LITERAL+r'\s*)+)')
SPEC=re.compile(r'%(?:\.\d+)?(?:0?\d+)?(?:llu|llx|u|s|f|d)')
def main():
    source=MAIN.read_text(encoding='utf8')
    header=(ROOT/'src/platform/esp32/telemetry.h').read_text(encoding='utf8')
    ids=[]
    for path in ['src/population/population.cpp','src/kernel_scenes/registry.cpp']:
        ids+=re.findall(r'^\s*,?\{"([a-z][a-z0-9-]*)",',(ROOT/path).read_text(encoding='utf8'),re.M)
    reasons=[''.join(json.loads(p) for p in re.findall(LITERAL,m)) for m in
             re.findall(r'\bfail\(\s*((?:'+LITERAL+r'\s*)+)\)',source)]
    reasons += [json.loads(p) for p in re.findall(r'failure_reason\s*=\s*('+LITERAL+r')',source)]
    strings=dict(source='a'*40,source_commit='a'*40,source_tree_sha256='b'*64,
        build_identity='VISIONS_BUILD:'+'a'*40+':clean:'+'b'*64,chip='ESP32-PICO-V3-02',
        mac='ff:ff:ff:ff:ff:ff',scene=max(ids,key=len),transport='window',model='first-order',
        failure=max(reasons,key=len),horizon_override_row='144',image_state='-2147483648',
        state_result='-2147483648',simulation='one-fixed-step-per-present')
    for name in ['ready','source_dirty','qualification_reject','paused','hud','parallel','compute',
                 'damage','prepare_before_wait','batch_updates','touch_ready','cpu_sampler','compute_supported']:
        strings[name]='false'
    selected={'status','touch_status','resource_status','ota_status','bench_begin','trace_begin','sample','bench_end','trace_end'}
    bounds={}
    for call in CALL.finditer(source):
        fmt=''.join(json.loads(p) for p in re.findall(LITERAL,call[1]))
        kind=re.search(r'"type":"([a-z_]+)"',fmt)
        if not kind:raise ValueError('dynamic type requires separate capacity proof')
        kind=kind[1]
        if kind not in selected:continue
        if kind in bounds:raise ValueError('duplicate selected record '+kind)
        def replace(m):
            field=re.findall(r'"([a-z_]+)":',fmt[:m.start()])[-1];token=m[0]
            if token=='%s':return strings[field]
            if token=='%u':return str(2**32-1)
            if token=='%llu':return str(2**64-1)
            if token=='%d':return strings[field]
            if token=='%016llx':return 'f'*16
            if token in ('%.5f','%.6f') and field in ('x','y'):return '1.'+'0'*int(token[2])
            raise ValueError('unbounded field '+field+' '+token)
        payload=SPEC.sub(replace,fmt)
        if '%' in payload:raise ValueError('unbounded conversion')
        json.loads(payload)
        bounds[kind]=dict(payload_bytes=len(payload.encode()),ring_bytes=len(payload.encode())+1,
                          format_sha256=hashlib.sha256(fmt.encode()).hexdigest())
    if set(bounds)!=selected:raise ValueError('missing selected records')
    capacity=int(re.search(r'kCapacity\s*=\s*(\d+)',header)[1])-1
    temporary=int(re.search(r'char text\[(\d+)\]',header)[1])
    if any(r['payload_bytes']>=temporary-1 for r in bounds.values()):raise ValueError('format buffer overflow')
    status=sum(bounds[k]['ring_bytes'] for k in ['status','touch_status','resource_status','ota_status'])
    if status>capacity:raise ValueError('empty-ring status burst does not fit')
    if any(bounds[k]['ring_bytes']>1600 for k in ['bench_begin','trace_begin']):raise ValueError('begin admission insufficient')
    threshold=int(re.search(r'BenchState::Finish\s*&&\s*telemetry.free\(\)\s*>\s*(\d+)',source)[1])
    bursts={name:status+bounds[name]['ring_bytes'] for name in ('bench_end','trace_end')}
    if threshold>=capacity or any(n>threshold+1 for n in bursts.values()):
        raise ValueError('combined end/status admission insufficient or unreachable')
    finish=source[source.index('  if(bench==BenchState::Finish'):source.index('} // namespace')]
    if finish.index('bench=BenchState::Idle')>finish.index('status();'):
        raise ValueError('Idle must be restored before status/end UART service resumes')
    print(json.dumps(dict(status='PASS',scope='Independent source bounds; no UART/physical execution',
        real_ota_marker_extra_bytes=65,format_buffer_bytes=temporary,format_payload_cutoff=temporary-1,
        ring_usable_bytes=capacity,status_burst_bytes=status,status_burst_remaining_bytes=capacity-status,
        completion='Combined end/status admission; Idle before subsequent UART service',
        finish_free_greater_than=threshold,finish_burst_bytes=bursts,
        minimum_reserved_margin_bytes=threshold+1-max(bursts.values()),
        records=bounds,source_sha256=hashlib.sha256(MAIN.read_bytes()).hexdigest(),string_bounds=strings),indent=2))
if __name__=='__main__':main()
