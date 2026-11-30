"""COM28-only capture. Never flashes and never changes DTR/RTS after opening."""
import argparse
import hashlib
import json
import itertools
from pathlib import Path
import re
import time

ROOT = Path(__file__).resolve().parents[1]
RAW_TAGS = {'KR', 'LCR', 'PRAW', 'FR', 'FRC', 'FRW', 'FRI', 'FRB', 'COR', 'SCR', 'CKR', 'CBR', 'CFR', 'CFC', 'CFW', 'CFI',
            'MKR', 'MGR', 'MFR', 'MFC', 'MFU', 'MFW', 'MFI', 'OFR', 'OFB', 'OFM', 'OFA', 'OFW'}
OIL_COMMANDS = {'OILCHECK', 'OILFRAMES', 'OILSTRESS'}
OIL_RAW_TAGS = {'OFR','OFB','OFM','OFA','OFW'}
MASK_COMMANDS = {'MASKCHECK', 'MASKKERNELS', 'MASKFRAMES', 'MASKSTRESS'}
MASK_RAW_TAGS = {'MKR', 'MGR', 'MFR', 'MFC', 'MFU', 'MFW', 'MFI'}
MASK_HASH_TAGS = {'MASK_KERNEL_HASH', 'MASK_GEN_HASH', 'MASK_FRAME_HASH'}
MASK_LAYERS = ('1', '2', '4', '8')
MASK_METHODS = ('mask-reference', 'mask-fast')
COMPOSITE_COMMANDS = {'COMPCHECK', 'COMPBLEND', 'COMPKERNELS', 'COMPOSITE', 'COMPSTRESS'}
COMPOSITE_RAW_TAGS = {'CKR', 'CBR', 'CFR', 'CFC', 'CFW', 'CFI'}
SCENE_NAMES = ('dual-field', 'masked-field', 'layered-four-layer', 'binary-argb1555',
               'rgb222-half', 'rgba2222-four', 'rgb222-invert')
COMPOSITE_SCENES = SCENE_NAMES
BLEND_NAMES = ('constant-scalar', 'constant-packed', 'mask-scalar', 'mask-packed',
               'a1-scalar', 'a1-packed', '2222-scalar', '2222-packed',
               '2222-four-scalar', '2222-four-packed', '2222-invert-scalar', '2222-invert-packed')


def raw_record(line):
    """Parse a timing record without opening a port."""
    cells = line.split(',')
    if cells[0] not in RAW_TAGS:
        return None
    try:
        n = int(cells[5])
        values = [int(value) for value in cells[6:]]
        if n <= 0 or len(values) != n or any(value < 0 for value in values):
            raise ValueError('invalid sample count/value')
    except (IndexError, ValueError) as exc:
        raise RuntimeError('Malformed/truncated raw record: ' + line[:100]) from exc
    return cells[0], tuple(cells[1:5]), values


def _raw_grid(records, tag, expected, samples):
    found = {}
    for line in records:
        if not line.startswith(tag + ','):
            continue
        _, key, values = raw_record(line)
        if key in found or key not in expected or len(values) != samples:
            raise RuntimeError(f'{tag}: duplicate/unexpected case or wrong n: {key}')
        found[key] = values
    if found.keys() != expected:
        raise RuntimeError(f'{tag}: incomplete raw grid ({len(found)}/{len(expected)})')


def _hash_grid(records, tag, expected):
    found = {}
    key_length = len(next(iter(expected)))
    for line in records:
        if not line.startswith(tag + ','):
            continue
        cells = line.split(',')
        key = tuple(cells[1:-1])
        if (len(cells) != key_length + 2 or key not in expected or key in found
                or not re.fullmatch(r'[0-9a-fA-F]{8}', cells[-1])):
            raise RuntimeError(f'{tag}: malformed/duplicate/unexpected hash: {key}')
        found[key] = cells[-1].lower()
    if found.keys() != expected:
        raise RuntimeError(f'{tag}: incomplete hash grid ({len(found)}/{len(expected)})')
    return found


def _fields(line):
    cells = line.split(',')[1:]
    result = dict(cell.split('=', 1) for cell in cells)
    if len(result) != len(cells):
        raise RuntimeError('Duplicate summary field')
    return result

def validate_composite_records(command, records):
    """Validate complete compositing grids; shared by live capture and replay."""
    name = command.split()[0].upper()
    if name not in COMPOSITE_COMMANDS:
        return
    blocks = composite_blocks(records)
    if len(blocks) != 1 or blocks[0][0] != name:
        raise RuntimeError(f'{name}: expected exactly one bounded command')
    records = blocks[0][1]
    raw_tags = {'COMPBLEND': {'CBR'}, 'COMPKERNELS': {'CKR'},
                'COMPOSITE': {'CFR', 'CFC', 'CFW', 'CFI'}}.get(name, set())
    hash_tags = {'COMPBLEND': 'COMP_BLEND_HASH', 'COMPKERNELS': 'COMP_KERNEL_HASH',
                 'COMPOSITE': 'COMP_FRAME_HASH'}
    for line in records:
        tag = line.split(',', 1)[0]
        if ((tag in COMPOSITE_RAW_TAGS and tag not in raw_tags)
                or (tag in set(hash_tags.values()) and tag != hash_tags.get(name))):
            raise RuntimeError(f'{name}: unexpected evidence tag {tag}')
    begins = [line for line in records if line.split(',')[:2] == ['BEGIN', name]]
    if len(begins) != 1 or records.count('END,' + name) != 1:
        raise RuntimeError(f'{name}: missing/duplicate command boundary')
    if any(line.startswith(('ERROR', 'STRESS_ERROR')) or 'Guru Meditation' in line
           or 'COMPCHECK_RESULT,FAIL' in line for line in records):
        raise RuntimeError(f'{name}: device reported failure')
    if name == 'COMPCHECK':
        results = [line for line in records if line.startswith('COMPCHECK_RESULT,')]
        if len(results) != 1 or not results[0].startswith('COMPCHECK_RESULT,PASS,'):
            raise RuntimeError('Missing/duplicate compositing equivalence PASS')
        fields = _fields(results[0].replace('COMPCHECK_RESULT,PASS,', 'RESULT,', 1))
        if int(fields['pixels']) != len(COMPOSITE_SCENES) * 5 * 320 * 240 or fields['scope'] != 'full_logical_frames_before_dma':
            raise RuntimeError('Unexpected compositing equivalence coverage')
        return
    if name == 'COMPSTRESS':
        summaries = [line for line in records if line.startswith('COMPSTRESS_END,')]
        if len(summaries) != 1:
            raise RuntimeError('Missing/duplicate compositing stress summary')
        fields = _fields(summaries[0])
        begin_fields = _fields('BEGIN,' + begins[0].split(',', 2)[2])
        seconds, elapsed, frames = int(begin_fields['seconds']), int(fields['elapsed_us']), int(fields['frames'])
        requested = command.split()[1:]
        if requested and (len(requested) != 1 or not requested[0].isdigit()
                          or not 1 <= int(requested[0]) <= 7200 or seconds != int(requested[0])):
            raise RuntimeError('Stress duration differs from requested bounded duration')
        if (not 1 <= seconds <= 7200 or elapsed <= 0 or frames <= 0
                or fields['heap_ok'] != '1' or fields['stopped'] not in {'0', '1'}
                or (fields['stopped'] == '0' and elapsed < seconds * 1000000)):
            raise RuntimeError('Invalid/incomplete compositing stress summary')
        counts = {}
        for line in records:
            if not line.startswith('COMPSTRESS_SCENE,'):
                continue
            cells = line.split(',')
            if len(cells) != 3 or cells[1] in counts or not cells[2].startswith('frames='):
                raise RuntimeError('Duplicate/malformed compositing stress scene')
            counts[cells[1]] = int(cells[2].split('=', 1)[1])
        if set(counts) != set(COMPOSITE_SCENES) or any(c < 0 for c in counts.values()) or sum(counts.values()) != frames:
            raise RuntimeError('Incomplete compositing stress scene totals')
        return
    reps, sizes = ('0', '1', '2'), ('0', '1')
    if name == 'COMPBLEND':
        _raw_grid(records, 'CBR', set(itertools.product(BLEND_NAMES, sizes, ('0',), reps)), 256)
        hashes = _hash_grid(records, 'COMP_BLEND_HASH', set(itertools.product(BLEND_NAMES, sizes, reps)))
        for scalar, packed in zip(BLEND_NAMES[::2], BLEND_NAMES[1::2]):
            for size, rep in itertools.product(sizes, reps):
                if hashes[(scalar, size, rep)] != hashes[(packed, size, rep)]:
                    raise RuntimeError(f'Compositing blend output mismatch: {scalar}/{packed}')
        return
    if name == 'COMPKERNELS':
        keys = set(itertools.product(COMPOSITE_SCENES, sizes, ('0', '1'), reps))
        _raw_grid(records, 'CKR', keys, 256)
        hashes = _hash_grid(records, 'COMP_KERNEL_HASH', keys)
        for scene, size, rep in itertools.product(COMPOSITE_SCENES, sizes, reps):
            if hashes[(scene, size, '0', rep)] != hashes[(scene, size, '1', rep)]:
                raise RuntimeError('Compositing kernel output mismatch')
    else:
        keys = set(itertools.product(COMPOSITE_SCENES, ('0', '1', '2'), ('0', '1'), reps))
        for tag in ('CFR', 'CFC', 'CFW', 'CFI'):
            _raw_grid(records, tag, keys, 40)
        hashes = _hash_grid(records, 'COMP_FRAME_HASH', keys)
        for scene, rep in itertools.product(COMPOSITE_SCENES, reps):
            reference = hashes[(scene, '0', '0', rep)]
            if any(hashes[(scene, str(variant), str(strategy), rep)] != reference
                   for variant in range(3) for strategy in range(2)):
                raise RuntimeError('Compositing frame output mismatch')


def composite_blocks(lines, command_names=COMPOSITE_COMMANDS, raw_tags=COMPOSITE_RAW_TAGS,
                     hash_tags=frozenset({'COMP_KERNEL_HASH', 'COMP_FRAME_HASH', 'COMP_BLEND_HASH'})):
    """Keep evidence within its command, preventing cross-command substitution."""
    blocks, active = [], None
    for line in lines:
        cells = line.split(',')
        if cells[0] == 'BEGIN' and len(cells) > 1 and cells[1] in command_names:
            if active is not None:
                raise RuntimeError('Nested compositing command')
            active = (cells[1], [line])
        elif active is not None:
            active[1].append(line)
            if cells[0] == 'BEGIN':
                raise RuntimeError('Nested command inside compositing command')
            if cells[0] == 'END':
                if cells != ['END', active[0]]:
                    raise RuntimeError('Mismatched compositing boundary')
                blocks.append(active)
                active = None
        elif cells[0] in raw_tags or cells[0] in hash_tags:
            raise RuntimeError('Compositing evidence outside command boundary')
    if active is not None:
        raise RuntimeError('Unterminated compositing command')
    return blocks


def mask_blocks(lines):
    return composite_blocks(lines, MASK_COMMANDS, MASK_RAW_TAGS, MASK_HASH_TAGS)


def mask_memory(records, expected_layers=None):
    """Check allocation/release accounting without treating heap views as additive."""
    allocations, active, sequence = [], None, []
    for line in records:
        if not line.startswith('MASK_MEMORY,'):
            continue
        fields = _fields(line)
        layer, payload = fields['layers'], int(fields['payload_bytes'])
        if (layer not in MASK_LAYERS or fields['plane_bytes'] != '9600'
                or int(fields['free']) < 0 or not 0 <= int(fields['largest']) <= int(fields['free'])):
            raise RuntimeError('Invalid mask memory evidence')
        if fields['stage'] == 'allocated':
            if active is not None or payload != int(layer)*9600:
                raise RuntimeError('Wrong/double mask allocation payload')
            active = layer
            sequence.append(layer)
            allocations.append(fields)
        elif fields['stage'] == 'released':
            if active != layer or payload != 0:
                raise RuntimeError('Wrong mask release payload/owner')
            active = None
        else:
            raise RuntimeError('Unknown mask memory stage')
    if active is not None or not allocations or (expected_layers is not None and sequence != list(expected_layers)):
        raise RuntimeError('Missing/unreleased mask allocations')
    return allocations


def validate_mask_records(command, records):
    name = command.split()[0].upper()
    if name not in MASK_COMMANDS:
        return
    blocks = mask_blocks(records)
    if len(blocks) != 1 or blocks[0][0] != name:
        raise RuntimeError('Need exactly one matching mask command block')
    records = blocks[0][1]
    allowed = {'MASKKERNELS': ({'MKR', 'MGR'}, {'MASK_KERNEL_HASH', 'MASK_GEN_HASH'}),
               'MASKFRAMES': ({'MFR', 'MFC', 'MFU', 'MFW', 'MFI'}, {'MASK_FRAME_HASH'})}
    raw_tags, hash_tags = allowed.get(name, (set(), set()))
    for line in records:
        tag = line.split(',')[0]
        if ((tag in MASK_RAW_TAGS and tag not in raw_tags)
                or (tag in MASK_HASH_TAGS and tag not in hash_tags)
                or line.startswith('ERROR') or ',FAIL' in line):
            raise RuntimeError('Unexpected/failed mask evidence')
    allocations = mask_memory(records, MASK_LAYERS if name != 'MASKSTRESS' else None)
    if name == 'MASKCHECK':
        results = [line for line in records if line.startswith('MASKCHECK_RESULT,')]
        expected = 'MASKCHECK_RESULT,PASS,pixels=1536000,scope=full_logical_frames_before_dma'
        if results != [expected]:
            raise RuntimeError('Missing/incomplete full-frame mask check')
        return
    if name == 'MASKSTRESS':
        summaries = [line for line in records if line.startswith('MASKSTRESS_END,')]
        if len(summaries) != 1:
            raise RuntimeError('Need one mask stress summary')
        fields, begin = _fields(summaries[0]), _fields(records[0].split(',', 1)[1])
        seconds, elapsed, frames = int(begin['seconds']), int(fields['elapsed_us']), int(fields['frames'])
        requested = command.split()[1:]
        if requested and (len(requested) != 1 or not requested[0].isdigit()
                          or not 1 <= int(requested[0]) <= 7200 or seconds != int(requested[0])):
            raise RuntimeError('Mask stress duration differs from requested duration')
        if (not 1 <= seconds <= 7200 or elapsed <= 0 or frames <= 0 or fields['heap_ok'] != '1'
                or fields['stopped'] not in {'0', '1'}
                or (fields['stopped'] == '0' and elapsed < seconds * 1000000)):
            raise RuntimeError('Invalid/incomplete mask stress summary')
        counts = {}
        for line in records:
            if line.startswith('MASKSTRESS_LAYER,'):
                item = _fields(line)
                if item['layers'] in counts or item['layers'] not in MASK_LAYERS:
                    raise RuntimeError('Duplicate/unexpected mask stress layer')
                counts[item['layers']] = int(item['frames'])
        if (set(counts) != set(MASK_LAYERS) or any(value < 0 for value in counts.values())
                or sum(counts.values()) != frames
                or any(value and layer not in {a['layers'] for a in allocations} for layer, value in counts.items())):
            raise RuntimeError('Incomplete mask stress layer totals')
        return
    reps = ('0', '1', '2')
    if name == 'MASKKERNELS':
        keys = set(itertools.product(MASK_METHODS, MASK_LAYERS, ('0', '1'), reps))
        _raw_grid(records, 'MKR', keys, 256)
        hashes = _hash_grid(records, 'MASK_KERNEL_HASH', keys)
        for layer, size, rep in itertools.product(MASK_LAYERS, ('0', '1'), reps):
            if hashes[('mask-reference', layer, size, rep)] != hashes[('mask-fast', layer, size, rep)]:
                raise RuntimeError('Mask kernel output mismatch')
        keys = set(itertools.product(('mask-fill',), MASK_LAYERS, ('0',), reps))
        _raw_grid(records, 'MGR', keys, 256)
        _hash_grid(records, 'MASK_GEN_HASH', keys)
    else:
        keys = set(itertools.product(MASK_METHODS, MASK_LAYERS, ('0', '1'), reps))
        for tag in ('MFR', 'MFC', 'MFU', 'MFW', 'MFI'):
            _raw_grid(records, tag, keys, 40)
        hashes = _hash_grid(records, 'MASK_FRAME_HASH', keys)
        for layer, rep in itertools.product(MASK_LAYERS, reps):
            reference = hashes[('mask-reference', layer, '0', rep)]
            if any(hashes[(method, layer, strategy, rep)] != reference
                   for method, strategy in itertools.product(MASK_METHODS, ('0', '1'))):
                raise RuntimeError('Mask displayed frame output mismatch')



def validate_oil_records(command, records):
    name=command.split()[0].upper()
    if name not in OIL_COMMANDS: return
    blocks=composite_blocks(records,OIL_COMMANDS,OIL_RAW_TAGS,{'OIL_FRAME_HASH'})
    if len(blocks)!=1 or blocks[0][0]!=name: raise RuntimeError('Need exactly one matching oil command block')
    lines=blocks[0][1]
    if any(line.startswith('ERROR') or ',FAIL' in line for line in lines): raise RuntimeError('Oil command reported failure')
    if name=='OILCHECK':
        result=[x for x in lines if x.startswith('OILCHECK_RESULT,')]
        if len(result)!=1 or not result[0].startswith('OILCHECK_RESULT,PASS,'): raise RuntimeError('Oil check missing PASS')
    elif name=='OILSTRESS':
        end=[x for x in lines if x.startswith('OILSTRESS_END,')]
        if len(end)!=1 or _fields(end[0]).get('heap_ok')!='1' or int(_fields(end[0]).get('frames','0'))<=0: raise RuntimeError('Oil stress failed')
    else:
        if len([x for x in lines if x.startswith('OIL_CONTEXT,')])!=1: raise RuntimeError('Oil context missing')
        for tag in OIL_RAW_TAGS:
            if not any(x.startswith(tag+',') for x in lines): raise RuntimeError('Oil raw timing missing '+tag)

def validate_snapshot_records(command, records):
    if command.split()[0].upper() != 'SNAP':
        return None
    blocks = composite_blocks(records, {'SNAP'}, {'LCDROW'}, {'SNAP_RESULT'})
    if len(blocks) != 1 or blocks[0][0] != 'SNAP':
        raise RuntimeError('Need one complete snapshot block')
    lines = blocks[0][1]
    fields = _fields(lines[0].split(',', 1)[1])
    args = command.split()
    if (len(args) not in {2, 3} or args[1] not in set(SCENE_NAMES) | {'mask-' + n for n in MASK_LAYERS} | {'oil'}
            or fields.get('scene') != args[1] or fields.get('frame') != str(int(args[2]) if len(args) == 3 else 17)
            or not 0 <= int(fields['frame']) <= 0xffffffff
            or any(fields.get(k) != v for k, v in {'width': '320', 'height': '240', 'format': 'rgb565', 'source': 'lcd-gram'}.items())):
        raise RuntimeError('Snapshot context differs from request')
    pixels, found, hash_value = bytearray(), set(), 2166136261
    for line in lines:
        if not line.startswith('LCDROW,'):
            continue
        cells = line.split(',')
        if (len(cells) != 3 or not cells[1].isdigit() or int(cells[1]) != len(found)
                or int(cells[1]) in found or len(cells[2]) != 1280 or re.fullmatch('[0-9a-fA-F]+', cells[2]) is None):
            raise RuntimeError('Duplicate/missing/malformed snapshot row')
        found.add(int(cells[1]))
        for offset in range(0, 1280, 4):
            value = int(cells[2][offset:offset+4], 16)
            for byte in (value & 255, value >> 8):
                pixels.append(byte)
                hash_value = ((hash_value ^ byte) * 16777619) & 0xffffffff
    expected = f'SNAP_RESULT,PASS,rows=240,pixels=76800,fnv32={hash_value:08x}'
    if found != set(range(240)) or [line for line in lines if line.startswith('SNAP_RESULT,')] != [expected]:
        raise RuntimeError('Snapshot row coverage/hash/result mismatch')
    return fields, bytes(pixels)


def main():
    import serial
    p = argparse.ArgumentParser()
    p.add_argument('--output', type=Path, required=True)
    p.add_argument('--commands', nargs='+', default=['ID', 'SELFTEST', 'MEM'])
    p.add_argument('--timeout', type=float, default=1800)
    p.add_argument('--firmware', type=Path, default=ROOT / '.pio/build/cyd-oil-o2/firmware.bin')
    p.add_argument('--profile', choices=['O2','O3'], default='O2')
    a = p.parse_args()
    a.output.mkdir(parents=True, exist_ok=False)
    firmware = a.firmware
    receipt = {'port': 'COM28', 'commands': a.commands, 'firmware_sha256': hashlib.sha256(firmware.read_bytes()).hexdigest(), 'start_unix': time.time(), 'completed': [], 'status': 'incomplete'}
    def save():
        (a.output / 'receipt.json').write_text(json.dumps(receipt, indent=2))
    save()
    # Set inactive modem lines BEFORE open: no auto-reset, no other port probe.
    port = serial.Serial(port=None, baudrate=115200, timeout=0.25)
    port.dtr = False
    port.rts = False
    port.port = 'COM28'
    raw = (a.output / 'serial-rx.bin').open('wb')
    events = (a.output / 'events.jsonl').open('w')
    records = []
    def read_until(predicate, timeout):
        start = time.monotonic()
        while time.monotonic() - start < timeout:
            data = port.readline()
            if not data: continue
            raw.write(data); raw.flush()
            line = data.decode('utf-8', errors='replace').strip()
            records.append(line)
            events.write(json.dumps({'unix': time.time(), 'rx': line}) + '\n'); events.flush()
            if line.startswith(('ERROR', 'STRESS_ERROR')) or 'Guru Meditation' in line or 'SELFTEST_RESULT,FAIL' in line or 'VERIFY_RESULT,FAIL' in line or 'COMPCHECK_RESULT,FAIL' in line or 'MASKCHECK_RESULT,FAIL' in line or 'OILCHECK_RESULT,FAIL' in line or 'SNAP_RESULT,FAIL' in line or (line.startswith(('COMPSTRESS_END,', 'MASKSTRESS_END,')) and 'heap_ok=0' in line):
                raise RuntimeError(line)
            if predicate(line): return line
        raise TimeoutError('No expected completion within timeout')
    def send(command):
        events.write(json.dumps({'unix': time.time(), 'tx': command}) + '\n'); events.flush()
        port.write((command + '\n').encode()); port.flush()
    try:
        port.open()
        time.sleep(0.3)
        port.reset_input_buffer()
        send('STOP')
        read_until(lambda s: s == 'OK,STOP,idle', 10)
        send('ID')
        identity = read_until(lambda s: s.startswith('IDENTITY,'), 10)
        if not all(x in identity for x in ['model=ESP32-D0WD-V3', 'cpu_mhz=240', 'flash_bytes=4194304', 'opt=' + a.profile]):
            raise RuntimeError('Unexpected target identity: ' + identity)
        provenance = read_until(lambda s: s.startswith('PROVENANCE,'), 10)
        image = firmware.read_bytes()
        if 'sketch_md5=' + hashlib.md5(image).hexdigest() not in provenance:
            raise RuntimeError('Running firmware MD5 differs from local binary')
        receipt.update(identity=identity, provenance=provenance)
        for command in a.commands:
            records.clear()
            send(command)
            name = command.split()[0].upper()
            if name == 'REBOOT': done = lambda s: s == 'READY'
            elif name == 'ID': done = lambda s: s.startswith('PROVENANCE,')
            elif name == 'STOP': done = lambda s: s.startswith('OK,STOP')
            elif name == 'DEMO': done = lambda s: s.startswith('OK,DEMO')
            else:
                marker = 'MEMORY' if name == 'MEM' else name
                done = lambda s, m=marker: s == 'END,' + m
            read_until(done, a.timeout)
            expected = {'KERNELS': ('KR,', 66), 'OPT': ('KR,', 54), 'SCENES': ('FR,', 24), 'CORES': ('COR,', 6), 'PARTIAL': ('PRAW,', 6), 'SCROLL': ('SCR,', 1)}
            expected.update(COMPBLEND=('CBR,',len(BLEND_NAMES)*2*3),
                            COMPKERNELS=('CKR,',len(SCENE_NAMES)*2*2*3),
                            COMPOSITE=('CFR,',len(SCENE_NAMES)*3*2*3))
            if name == 'OPT' and not any(s.startswith('KR,rgb565-reference,') for s in records):
                expected['OPT'] = ('KR,', 24)  # Pinned first optimization image.
            if name in expected:
                prefix, count = expected[name]
                actual = sum(s.startswith(prefix) for s in records)
                if actual != count: raise RuntimeError(f'{name}: expected {count} raw records; received {actual}')
            for line in records:
                raw_record(line)
            if name == 'SCENES':
                for tag in ('FRC', 'FRW', 'FRI', 'FRB'):
                    count = sum(line.startswith(tag + ',') for line in records)
                    # FRI/FRB were introduced in later images; retain old-image capture support.
                    if (tag in {'FRC', 'FRW'} or count) and count != 24:
                        raise RuntimeError(f'SCENES: expected 24 {tag} records; received {count}')
            validate_composite_records(command, records)
            validate_mask_records(command, records)
            validate_snapshot_records(command, records)
            if name == 'OPT':
                hashes = {}
                for line in records:
                    parts = line.split(',')
                    if parts[0] == 'OPT_HASH': hashes[(parts[1], parts[2], parts[3])] = parts[4]
                pairs = [('rgb565-reference', 'rgb565-fast'), ('cellular-packed-matched', 'cellular-bits'), ('blend-reference', 'blend-packed'), ('feedback-reference', 'feedback-rolling')]
                for reference, optimized in pairs:
                    if not any(key[0] == reference for key in hashes): continue
                    for size in ('0','1'):
                        for rep in ('0','1','2'):
                            if hashes.get((reference,size,rep)) != hashes.get((optimized,size,rep)):
                                raise RuntimeError(f'Physical output mismatch: {reference}/{optimized} size {size} rep {rep}')
            receipt['completed'].append(command); save()
            print('Completed:', command, flush=True)
        send('STOP'); read_until(lambda s: s == 'OK,STOP,idle', 10)
        receipt['status'] = 'complete'
    except Exception as exc:
        receipt['error'] = str(exc)
        raise
    finally:
        if port.is_open:
            port.write(b'STOP\n'); port.flush()
        port.close(); raw.close(); events.close()
        receipt['end_unix'] = time.time()
        receipt['serial_rx_sha256'] = hashlib.sha256((a.output / 'serial-rx.bin').read_bytes()).hexdigest()
        save()

if __name__ == '__main__':
    main()
