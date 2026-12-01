"""Validate field-renderer timing and native frame-17 controls; no serial access."""
import argparse,csv,hashlib,json,math,re,statistics
from pathlib import Path
from capture import FLOW_COMMANDS,FLOW_RAW_TAGS,_fields,composite_blocks,raw_record,validate_flow_records
from oil_report import load_capture_evidence


REFERENCE_GRID_BYTES=81*61*2*2

def _native_state(line):
    """Keep static historical accounting distinct from pointer-bearing state."""
    try:
        fields=_fields(line.replace('PASS,oil-flow-state,','STATE,',1))
        size=int(fields['bytes']);allocation=fields['allocation']
        if size<=0:raise ValueError('Nonpositive native state size')
        if allocation=='none':
            if any(key in fields for key in ('layout','pointer_bytes','size_t_bytes','active_grid_bytes','reserved_grid_bytes')):
                raise ValueError('Static native state has dynamic-layout metadata')
            return {'bytes':size,'allocation':allocation,'layout':'legacy_static'}
        if allocation!='model-transition-only' or fields.get('layout')!='dynamic_fields_v1':
            raise ValueError('Unexpected native allocation/layout contract')
        pointer=int(fields['pointer_bytes']);size_t=int(fields['size_t_bytes'])
        active=int(fields['active_grid_bytes']);reserved=int(fields['reserved_grid_bytes'])
        if (pointer not in (4,8) or size_t not in (4,8)
                or active!=REFERENCE_GRID_BYTES or reserved!=active or size<reserved):
            raise ValueError('Invalid native pointer/grid accounting')
        return {'bytes':size,'allocation':allocation,'layout':fields['layout'],
                'pointer_bytes':pointer,'size_t_bytes':size_t,
                'active_grid_bytes':active,'reserved_grid_bytes':reserved}
    except (KeyError,TypeError,RuntimeError) as exc:
        raise ValueError('Malformed native oil-flow state') from exc


def native_hashes(path,details=False):
    """Default retains the historical (hashes, byte_count, log_digest) API."""
    raw=path.read_bytes();hashes={};states=[]
    lines=raw.decode('utf-8','strict').splitlines()
    for line in lines:
        if line.startswith(('FAIL','ERROR')) or 'runtime error:' in line:raise ValueError('Native flow check failed')
        if line.startswith('PASS,oil-flow-state,'):
            states.append(_native_state(line))
        if not line.startswith('FLOW_NATIVE_HASH,'):continue
        fields=_fields(line)
        if fields.get('frame')!='17':continue
        preset=fields.get('preset');value=fields.get('fnv32','')
        if preset not in {'0','1','2'} or preset in hashes or not re.fullmatch('[0-9a-fA-F]{8}',value):raise ValueError('Bad native flow hash')
        hashes[preset]=value.lower()
    if (len(hashes)!=3 or len(states)!=1
            or lines.count('PASS,all-oil-flow-checks')!=1):raise ValueError('Need3 native frame17 hashes, state bytes and native completion')
    return hashes,states[0] if details else states[0]['bytes'],hashlib.sha256(raw).hexdigest()


def summarize(path,output,firmware,native_log):
    receipt,lines=load_capture_evidence(path,firmware)
    blocks=composite_blocks(lines,FLOW_COMMANDS,FLOW_RAW_TAGS,{'FLOW_CHECK_HASH'})
    commands=[c for c in receipt['commands'] if c.split()[0].upper() in FLOW_COMMANDS]
    if not commands or [n for n,b in blocks]!=[c.split()[0].upper() for c in commands]:raise ValueError('Flow blocks differ from receipt')
    for command,(_,block) in zip(commands,blocks):validate_flow_records(command,block)
    frames=[b for n,b in blocks if n=='FLOWFRAMES'];checks=[b for n,b in blocks if n=='FLOWCHECK']
    if len(frames)!=1 or not checks:raise ValueError('Need one FLOWFRAMES and same-rows FLOWCHECK')
    frame=frames[0];context=_fields(next(x for x in frame if x.startswith('FLOW_CONTEXT,')))
    expected,native_state,native_sha=native_hashes(native_log,details=True)
    checked_state_bytes=[]
    for check in checks:
        got={}
        for line in check:
            if line.startswith('FLOW_CHECK_HASH,'):
                f=_fields(line)
                if f['rows']!=context['rows']:raise ValueError('Check rows differ from timed renderer')
                got[f['preset']]=f['fnv32'].lower()
            elif line.startswith('FLOWCHECK_RESULT,'):
                f=_fields(line.replace('FLOWCHECK_RESULT,PASS,','RESULT,',1))
                checked_state_bytes.append(int(f['state_bytes']))
        if got!=expected:raise ValueError('Target frames differ from native frame17 fixtures')
    heap=_fields(next(x for x in frame if x.startswith('FLOW_HEAP,')))
    state_bytes=int(heap['state_bytes'])
    if not checked_state_bytes or any(value!=state_bytes for value in checked_state_bytes):
        raise ValueError('Target check/timing state size differs')
    if native_state['layout']=='legacy_static':
        if native_state['bytes']!=state_bytes:raise ValueError('Native/target static state size differs')
        state_comparison='legacy_static_equal'
    else:
        if state_bytes<REFERENCE_GRID_BYTES:raise ValueError('Target state cannot contain reference fields')
        state_comparison='architecture_specific_totals_reported_separately'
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
        'state_bytes':state_bytes,'native_state_bytes':native_state['bytes'],
        'native_state':native_state,'state_byte_comparison':state_comparison,
        'state_byte_scope':'Target kernel-reported storage includes mutable fields, object sizes and const cosine LUT; native totals are separate. Target map determines SRAM placement/linker padding; allocator metadata and worker stacks are not included.',
        'heap':heap,'check_blocks':checks}
    (output/'evidence.json').write_text(json.dumps(evidence,indent=2)+'\n')
    report=['# Oil-flow physical timing capture','','Receipt, raw SHA-256, event log, identity/runtime image, timing grids and native frame-17 controls validate.','',
        '- Firmware SHA-256: '+receipt['firmware_sha256'],'- '+receipt['provenance'],
        '- ROWS '+context['rows']+', '+str(state_bytes)+' target kernel-reported storage bytes; worker0, native RGB565 pingpong.',
        '- Native kernel-reported storage: '+str(native_state['bytes'])+' bytes; allocation policy: '+native_state['allocation']+'; layout: '+native_state['layout']+'.',
        '- Storage comparison: '+state_comparison+'.','',
        'Kernel storage includes the const cosine lookup table as well as mutable fields and object sizes. Native pointer/size_t widths may differ from the target. Use the target map for SRAM placement and linker padding; allocator metadata and worker stacks are additional. Frame-hash equality establishes the checked output comparison, not memory-layout equivalence.','',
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
