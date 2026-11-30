"""Validate field-renderer timing and native frame-17 controls; no serial access."""
import argparse,csv,hashlib,json,math,re,statistics
from pathlib import Path
from capture import FLOW_COMMANDS,FLOW_RAW_TAGS,_fields,composite_blocks,raw_record,validate_flow_records
from oil_report import load_capture_evidence


def native_hashes(path):
    raw=path.read_bytes();hashes={};states=[]
    lines=raw.decode('utf-8','strict').splitlines()
    for line in lines:
        if line.startswith(('FAIL','ERROR')) or 'runtime error:' in line:raise ValueError('Native flow check failed')
        if line.startswith('PASS,oil-flow-state,'):
            state=dict(c.split('=',1) for c in line.split(',') if '=' in c)
            if state.get('allocation')!='none':raise ValueError('Unexpected native state allocation')
            states.append(int(state['bytes']))
        if not line.startswith('FLOW_NATIVE_HASH,'):continue
        fields=_fields(line)
        if fields.get('frame')!='17':continue
        preset=fields.get('preset');value=fields.get('fnv32','')
        if preset not in {'0','1','2'} or preset in hashes or not re.fullmatch('[0-9a-fA-F]{8}',value):raise ValueError('Bad native flow hash')
        hashes[preset]=value.lower()
    if (len(hashes)!=3 or len(states)!=1 or states[0]<=0
            or lines.count('PASS,all-oil-flow-checks')!=1):raise ValueError('Need3 native frame17 hashes, state bytes and native completion')
    return hashes,states[0],hashlib.sha256(raw).hexdigest()


def summarize(path,output,firmware,native_log):
    receipt,lines=load_capture_evidence(path,firmware)
    blocks=composite_blocks(lines,FLOW_COMMANDS,FLOW_RAW_TAGS,{'FLOW_CHECK_HASH'})
    commands=[c for c in receipt['commands'] if c.split()[0].upper() in FLOW_COMMANDS]
    if not commands or [n for n,b in blocks]!=[c.split()[0].upper() for c in commands]:raise ValueError('Flow blocks differ from receipt')
    for command,(_,block) in zip(commands,blocks):validate_flow_records(command,block)
    frames=[b for n,b in blocks if n=='FLOWFRAMES'];checks=[b for n,b in blocks if n=='FLOWCHECK']
    if len(frames)!=1 or not checks:raise ValueError('Need one FLOWFRAMES and same-rows FLOWCHECK')
    frame=frames[0];context=_fields(next(x for x in frame if x.startswith('FLOW_CONTEXT,')))
    expected,state_bytes,native_sha=native_hashes(native_log)
    for check in checks:
        got={}
        for line in check:
            if line.startswith('FLOW_CHECK_HASH,'):
                f=_fields(line)
                if f['rows']!=context['rows']:raise ValueError('Check rows differ from timed renderer')
                got[f['preset']]=f['fnv32'].lower()
            elif line.startswith('FLOWCHECK_RESULT,'):
                f=_fields(line.replace('FLOWCHECK_RESULT,PASS,','RESULT,',1))
                if int(f['state_bytes'])!=state_bytes:raise ValueError('Native/target state size differs')
        if got!=expected:raise ValueError('Target frames differ from native frame17 fixtures')
    heap=_fields(next(x for x in frame if x.startswith('FLOW_HEAP,')))
    if int(heap['state_bytes'])!=state_bytes:raise ValueError('Timing state size differs')
    groups={}
    for line in frame:
        parsed=raw_record(line)
        if parsed and parsed[0] in FLOW_RAW_TAGS:
            tag,key,v=parsed;groups.setdefault((tag,)+key[:3],[]).extend(v)
    rows=[]
    for (tag,name,preset,height),v in sorted(groups.items()):
        ordered=sorted(v);rank=lambda q:ordered[max(0,math.ceil(len(v)*q)-1)];mean=statistics.mean(v)
        rows.append({'tag':tag,'preset':int(preset),'rows':int(height),'n':len(v),'min_us':min(v),
            'median_us':statistics.median(v),'p95_us':rank(.95),'p99_us':rank(.99),'max_us':max(v),
            'mean_us':mean,'software_interval_fps':1000000/mean if tag=='FLI' else None})
    output.mkdir(parents=True,exist_ok=False);(output/'summary.json').write_text(json.dumps(rows,indent=2)+'\n')
    with (output/'summary.csv').open('w',newline='') as stream:
        writer=csv.DictWriter(stream,fieldnames=list(rows[0]));writer.writeheader();writer.writerows(rows)
    evidence={'classification':'Software timing; native controls matched; optical scanout unmeasured',
        'capture':str(path.resolve()),'firmware':str(firmware.resolve()),'receipt':receipt,'context':context,
        'native_log':str(native_log.resolve()),'native_log_sha256':native_sha,'native_hashes':expected,
        'state_bytes':state_bytes,
        'state_byte_scope':'Kernel-reported storage includes mutable fields and const cosine LUT; target map determines SRAM placement/padding',
        'heap':heap,'check_blocks':checks}
    (output/'evidence.json').write_text(json.dumps(evidence,indent=2)+'\n')
    report=['# Oil-flow physical timing capture','','Receipt, raw SHA-256, event log, identity/runtime image, timing grids and native frame-17 controls validate.','',
        '- Firmware SHA-256: '+receipt['firmware_sha256'],'- '+receipt['provenance'],
        '- ROWS '+context['rows']+', '+str(state_bytes)+' kernel-reported storage bytes; worker0, native RGB565 pingpong.','',
        'Kernel storage includes the const cosine lookup table as well as mutable field arrays. Use the target map for SRAM placement and padding.','',
        'FLR spans field preparation through DMA drain. FLI measures software completion intervals including the one-millisecond yield. Timings use explicit consecutive ticks; live DEMO has its own wall-time clock. Optical scanout is unmeasured.','',
        '| Preset | Samples | FLI mean us | Software FPS | FLI p95 us | FLI max us |','| ---: | ---: | ---: | ---: | ---: | ---: |']
    for row in rows:
        if row['tag']=='FLI':report.append('| {preset} | {n} | {mean_us:.1f} | {software_interval_fps:.3f} | {p95_us} | {max_us} |'.format(**row))
    report+=['','All scope percentiles/extrema are in summary.csv and summary.json. Native comparison, provenance and heap evidence are in evidence.json.','']
    (output/'report.md').write_text('\n'.join(report),encoding='utf-8');return rows


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('capture',type=Path);p.add_argument('output',type=Path)
    p.add_argument('--firmware',required=True,type=Path);p.add_argument('--native-log',required=True,type=Path)
    a=p.parse_args();summarize(a.capture,a.output,a.firmware,a.native_log);print(a.output/'report.md')
if __name__=='__main__':main()
