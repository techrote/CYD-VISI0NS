"""Validate and summarize OILSLICK captures without opening serial."""
import argparse
import csv
import hashlib
import json
import math
from pathlib import Path
import re
import statistics
from capture import OIL_COMMANDS, OIL_RAW_TAGS, _fields, composite_blocks, raw_record, validate_oil_records


def load_capture_evidence(path, firmware=None):
    receipt = json.loads((path / 'receipt.json').read_text())
    raw = (path / 'serial-rx.bin').read_bytes()
    if (receipt.get('status') != 'complete' or not receipt.get('commands')
            or receipt.get('commands') != receipt.get('completed')
            or not receipt.get('port') or (receipt['port'] != 'COM28' and not receipt.get('expected_mac'))
            or hashlib.sha256(raw).hexdigest() != receipt.get('serial_rx_sha256')
            or receipt.get('end_unix', 0) <= receipt.get('start_unix', 0)):
        raise ValueError('Incomplete or changed oil receipt/transcript')
    if not re.fullmatch('[0-9a-f]{64}', receipt.get('firmware_sha256', '')):
        raise ValueError('Missing/malformed firmware SHA-256')
    lines = [line.strip() for line in raw.decode('utf-8', 'strict').splitlines()]
    events = [json.loads(line) for line in (path / 'events.jsonl').read_text().splitlines()]
    if [event['rx'] for event in events if 'rx' in event] != lines:
        raise ValueError('Event RX differs from raw transcript')
    tx = [event['tx'] for event in events if 'tx' in event]
    count = len(receipt['commands'])
    suffix = ['STOP']
    if receipt.get('end_state') == 'live_demo':
        if (receipt.get('leave_demo') != receipt['commands'][-1]
                or receipt['commands'][-1].split()[0].upper() != 'DEMO'):
            raise ValueError('Invalid live-demo receipt state')
        suffix = []
    if tx[:2] != ['STOP', 'ID'] or tx[2:2+count] != receipt['commands'] or tx[2+count:] != suffix:
        raise ValueError('Command order differs from completed receipt')
    for field in ('identity', 'provenance'):
        if receipt.get(field) not in lines:
            raise ValueError('Identity/provenance absent from raw transcript')
    identity, provenance = _fields(receipt['identity']), _fields(receipt['provenance'])
    if any(identity.get(k) != v for k,v in {'model':'ESP32-D0WD-V3','cpu_mhz':'240',
        'flash_bytes':'4194304','flash_hz':'40000000','display':'ILI9341','write_hz':'40000000',
        'read_hz':'4000000','profile':'graphics-only'}.items()) or identity.get('opt') not in {'O2','O3'}:
        raise ValueError('Unexpected oil target identity/clocks/profile')
    if not re.fullmatch('[0-9a-f]{64}', provenance.get('source_digest','')) or not re.fullmatch('[0-9a-f]{32}', provenance.get('sketch_md5','')):
        raise ValueError('Malformed source/image provenance')
    if receipt.get('expected_mac') or receipt.get('capture_kind') == 'vcr-001':
        expected_mac = receipt.get('expected_mac', '')
        if (not re.fullmatch(r'[0-9a-f]{2}(?::[0-9a-f]{2}){5}', expected_mac)
                or receipt.get('device') not in lines
                or _fields(receipt['device']).get('mac', '').lower() != expected_mac):
            raise ValueError('Device identity differs from explicit selection')
    if receipt.get('expected_source_digest') or receipt.get('capture_kind') == 'vcr-001':
        expected_digest = receipt.get('expected_source_digest', '')
        if (not re.fullmatch('[0-9a-f]{64}', expected_digest)
                or provenance.get('source_digest') != expected_digest):
            raise ValueError('Source identity differs from explicit selection')
    if firmware is not None:
        image = firmware.read_bytes()
        if hashlib.sha256(image).hexdigest() != receipt['firmware_sha256'] or hashlib.md5(image).hexdigest() != provenance['sketch_md5']:
            raise ValueError('Firmware differs from receipt/runtime image')
    return receipt, lines


def load_capture(path, firmware=None):
    receipt, lines = load_capture_evidence(path, firmware)
    commands = [c for c in receipt['commands'] if c.split()[0].upper() in OIL_COMMANDS]
    blocks = composite_blocks(lines, OIL_COMMANDS, OIL_RAW_TAGS,
                              {'OIL_FRAME_HASH', 'OIL_CHECK_HASH'})
    if not commands or [name for name, block in blocks] != [c.split()[0].upper() for c in commands]:
        raise ValueError('Oil blocks differ from receipt command sequence')
    for command, (_, block) in zip(commands, blocks):
        validate_oil_records(command, block)
    return receipt, lines


def summarize(path, output, firmware):
    receipt, lines = load_capture(path, firmware)
    blocks = composite_blocks(lines, OIL_COMMANDS, OIL_RAW_TAGS, {'OIL_FRAME_HASH','OIL_CHECK_HASH'})
    frames = [block for name,block in blocks if name == 'OILFRAMES']
    if len(frames) != 1:
        raise ValueError('Report needs exactly one complete OILFRAMES block')
    frame = frames[0]
    context = _fields(next(line for line in frame if line.startswith('OIL_CONTEXT,')))
    groups = {}
    for line in frame:
        parsed = raw_record(line)
        if parsed and parsed[0] in OIL_RAW_TAGS:
            tag,key,values = parsed
            groups.setdefault((tag,)+key[:3],[]).extend(values)
    rows = []
    for (tag,policy,layers,variant),values in sorted(groups.items()):
        ordered = sorted(values)
        rank = lambda q: ordered[max(0,math.ceil(len(ordered)*q)-1)]
        mean = statistics.mean(values)
        rows.append({'tag':tag,'policy':policy,'layers':int(layers),'variant':int(variant),
            'n':len(values),'min_us':min(values),'median_us':statistics.median(values),
            'p95_us':rank(.95),'p99_us':rank(.99),'max_us':max(values),'mean_us':mean,
            'software_interval_fps':1000000/mean if tag == 'OFI' else None})
    output.mkdir(parents=True,exist_ok=False)
    (output/'summary.json').write_text(json.dumps(rows,indent=2)+'\n')
    with (output/'summary.csv').open('w',newline='') as stream:
        writer = csv.DictWriter(stream,fieldnames=list(rows[0]));writer.writeheader();writer.writerows(rows)
    evidence = {'classification':'Software oil timings; optical scanout unmeasured',
        'capture':str(path.resolve()),'firmware':str(firmware.resolve()),'firmware_binary_verified':True,
        'receipt':receipt,'context':context,'frame_hashes':[x for x in frame if x.startswith('OIL_FRAME_HASH,')],
        'check_hashes':[x for x in lines if x.startswith('OIL_CHECK_HASH,')],
        'heap':[x for x in lines if x.startswith(('OIL_HEAP,','OILSTRESS_END,'))]}
    (output/'evidence.json').write_text(json.dumps(evidence,indent=2)+'\n')
    report = ['# OILSLICK physical timing capture','','Complete receipt, raw SHA-256, event log, identity, source/image provenance, oil grids and heap evidence validate.','',
        '- Firmware SHA-256: '+receipt['firmware_sha256'],'- '+receipt['provenance'],
        '- MODE '+context['mode']+', ROWS '+context['rows']+', worker '+context['worker']+', '+context['strategy'],'',
        'OFR spans generation through DMA drain. OFI measures completion intervals including the one-millisecond yield. Component spans can overlap; optical scanout is unmeasured.','',
        'Persistent masks are frozen at the first warmup frame: a static-overlay lower bound. Regenerated masks animate every frame.','',
        '| Policy | Layers | Samples | OFI mean us | Software FPS | OFI p95 us | OFI max us |',
        '| --- | ---: | ---: | ---: | ---: | ---: | ---: |']
    for row in rows:
        if row['tag'] == 'OFI':
            report.append('| {policy} | {layers} | {n} | {mean_us:.1f} | {software_interval_fps:.3f} | {p95_us} | {max_us} |'.format(**row))
    report += ['','All scope percentiles/extrema are in summary.csv and summary.json; exact hash and heap records are in evidence.json.','']
    (output/'report.md').write_text('\n'.join(report),encoding='utf-8')
    return rows


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture',type=Path);parser.add_argument('output',type=Path)
    parser.add_argument('--firmware',required=True,type=Path)
    args=parser.parse_args();summarize(args.capture,args.output,args.firmware)
    print(args.output/'report.md')

if __name__ == '__main__':
    main()
