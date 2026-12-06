"""Offline emitted-format guards; synthetic evidence only, no serial/target operations."""
import argparse,hashlib,json,re
from pathlib import Path
HERE=Path(__file__).resolve().parent
VALUE=re.compile(r'("(?:[^"\\]|\\.)*")\s*:\s*("(?:[^"\\]|\\.)*"|true|false|null|-?\d+(?:\.\d+)?(?:[eE][+-]?\d+)?)')
INTEGER64={'accepted_jobs','completed_jobs','completed_contexts','promoted_jobs','front_sequence'}
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def bounded_emitted_line(line):
    """Replace actual flat-JSON tokens, retaining the printf representation.

    App controls can preserve -0.0. %.6f therefore needs nine characters for
    '-0.000000', exceeding positive [0,1] values by one character per field.
    """
    pairs=json.loads(line,object_pairs_hook=lambda value:value)
    if not isinstance(pairs,list) or any(not isinstance(p,tuple) or len(p)!=2 for p in pairs):raise AssertionError('flat object required')
    event=dict(pairs)
    if len(event)!=len(pairs):raise AssertionError('duplicate field')
    seen=[]
    def replace(match):
        key=json.loads(match[1]);seen.append(key);value=event[key]
        if key in ('x','y'):
            if isinstance(value,bool) or not isinstance(value,(int,float)) or not 0<=value<=1 or not re.fullmatch(r'-?[01]\.\d{6}',match[2]):raise AssertionError('expected emitted %.6f unit control, signed zero permitted')
            token='-0.000000' # exact widest printf token; never JSON-reserialize floats
        elif isinstance(value,bool):token='false'
        elif isinstance(value,int):token=str(2**(64 if key in INTEGER64 else 32)-1)
        elif isinstance(value,float):raise AssertionError('unbounded unexpected float field')
        else:token=match[2]
        if key=='source':token=json.dumps('f'*12)
        if key=='build_identity':token=json.dumps('VISIONS_BUILD:'+'f'*12+':dirty:'+'f'*64)
        if key=='scene':token=json.dumps('s'*47)
        if key=='outcome':token=json.dumps('engine-stop-quarantine')
        if key=='horizon_override_row':token='144'
        return match[0][:match.start(2)-match.start()]+token
    bounded=VALUE.sub(replace,line)
    if seen!=list(event):raise AssertionError('missing/nonflat scalar field')
    json.loads(bounded)
    return bounded

def regression():
    positive='{"type":"async_probe_end","x":0.130000,"y":0.870000}'
    signed='{"type":"async_probe_end","x":-0.000000,"y":-0.000000}'
    shortened=json.dumps(json.loads(positive),separators=(',',':'))
    if len(positive.encode())-len(shortened.encode())!=8:raise AssertionError('round-trip trailing-zero regression failed')
    if bounded_emitted_line(positive)!=signed or bounded_emitted_line(signed)!=signed:raise AssertionError('signed-zero fixed width lost')
    if len(signed.encode())-len(positive.encode())!=2:raise AssertionError('signed-zero maximum regression failed')
    for malformed in ('{"x":0.13}', '{"x":1.000001}', '{"x":-0.130000}', '{"x":0.130000,"x":0.870000}'):
        try:bounded_emitted_line(malformed)
        except AssertionError:pass
        else:raise AssertionError('malformed float/duplicate accepted')
    return {'outcome':'PASS','positive_emitted':positive,'signed_zero_emitted':signed,'bounded':bounded_emitted_line(positive),'shortened_json_roundtrip':shortened,'roundtrip_undercount_bytes':8,'signed_zero_additional_bytes':2,'malformed_rejections':4}

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--host',type=Path,required=True);p.add_argument('--output',type=Path,required=True);args=p.parse_args()
    records=[json.loads(x) for x in (args.host/'commands.jsonl').read_text().splitlines()]
    raw=next(x['stdout'] for x in records if 'BEGIN_SYNTHETIC_ADAPTER_UART' in x['stdout'])
    raw=raw.split('BEGIN_SYNTHETIC_ADAPTER_UART\n')[1].split('END_SYNTHETIC_ADAPTER_UART')[0]
    limits={};bounded_lines=[];regression_result=regression()
    for emitted in raw.splitlines():
        event=json.loads(emitted)
        if not event['type'].startswith('async_probe_'):continue
        line=bounded_emitted_line(emitted);bounded_lines.append(line)
        limits[event['type']]=max(limits.get(event['type'],0),len(line.encode())+1)
        if len(line)>=1535:raise AssertionError((event['type'],len(line),'formatter overflow'))
    if set(limits)!={'async_probe_begin','async_probe_resource','async_probe_end'}:raise AssertionError('missing event type')
    for source,v in json.loads((HERE/'engine-inputs.json').read_text())['files'].items():
        if sha(HERE/'overlay'/v['overlay'])!=v['sha256']:raise AssertionError('engine inventory drift '+source)
    for f in (HERE/'overlay/src/platform/esp32/async_admission').rglob('*.cpp'):
        if not f.read_text().startswith('#if defined(VISIONS_ASYNC_ADMISSION_EXPERIMENT) || defined(VISIONS_ASYNC_ADMISSION_HOST_MODEL)\n'):raise AssertionError('ungated source '+str(f))
    result={'outcome':'PASS','scope':'synthetic exact-emitted-token formatter/ring and frozen private input gate; not live UART or target resource evidence','worst_case_new_event_bytes_including_LF':limits,'formatter_bytes':1536,'usable_ring_bytes':4095,'closure_policy':'drain each event, then end drain, then unchanged correlated status quartet','method':'replace actual emitted scalar tokens; exact %.6f width includes signed-zero -0.000000; no JSON float reserialization','fixed_decimal_regression':regression_result,'bounded_emitted_lines':bounded_lines,'input_sha256':{'helper':sha(Path(__file__)),'main_adapter':sha(HERE/'main-adapter.inc'),'host_commands':sha(args.host/'commands.jsonl'),'host_results':sha(args.host/'results.json'),'engine_inventory':sha(HERE/'engine-inputs.json')}}
    args.output.parent.mkdir(parents=True,exist_ok=True)
    with args.output.open('x') as f:json.dump(result,f,indent=2);f.write('\n')
    print(json.dumps({k:v for k,v in result.items() if k!='bounded_emitted_lines'},indent=2))
if __name__=='__main__':main()
