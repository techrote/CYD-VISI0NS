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
            'MKR', 'MGR', 'MFR', 'MFC', 'MFU', 'MFW', 'MFI', 'OFR', 'OFB', 'OFM', 'OFA', 'OFW',
            'MFT', 'MFP'}
OIL_COMMANDS = {'OILCHECK', 'OILFRAMES', 'OILSTRESS'}
OIL_RAW_TAGS = {'OFR','OFB','OFM','OFA','OFW','OFI'}
RAW_TAGS |= OIL_RAW_TAGS
OIL_HASH_TAGS = {'OIL_FRAME_HASH', 'OIL_CHECK_HASH'}
OIL_LAYERS = ('1', '2', '4')
OIL_POLICIES = ('regenerated', 'persistent')
FLOW_COMMANDS = {'FLOWCHECK', 'FLOWFRAMES'}
FLOW_RAW_TAGS = {'FLR', 'FLG', 'FLA', 'FLW', 'FLI'}
RAW_TAGS |= FLOW_RAW_TAGS
MATERIAL_COMMANDS = {'MATERIALCHECK', 'MATERIALFRAMES', 'MATERIALSTRESS'}
MATERIAL_RAW_TAGS = {'MFT', 'MFP', 'MFR', 'MFW', 'MFI'}
MATERIAL_DETAIL_RAW_TAGS = {'MFQ', 'MFV', 'MFU', 'MFD'}
MATERIAL_NAMES = (
    'fire', 'smoke', 'steam', 'acid', 'water', 'mercury', 'lava', 'wires',
    'neon', 'led', 'spark', 'charged-metal', 'circuitry', 'rocket', 'pipe', 'chainlink',
    'foam', 'powder', 'ice', 'wet-stone', 'rust', 'plant', 'fungus', 'mite')
MATERIAL_FRAME17_HASHES = {
    'fire': '4d7cb600', 'smoke': 'ffda810b', 'steam': '42308b82',
    'acid': '57068258', 'water': '727b6931', 'mercury': '85f60c6c',
    'lava': '767302ec', 'wires': '83e02ce2',
    'neon': '31319bdb', 'led': '7caa5717', 'spark': 'e77dd9fb',
    'charged-metal': '1311fdf5', 'circuitry': '4257661c', 'rocket': '6eee1a57',
    'pipe': 'f8c3d1d8', 'chainlink': '0079c2ec',
    'foam': '7eb39b29', 'powder': '68c63cae', 'ice': '3100ddcf',
    'wet-stone': '242fdf80', 'rust': 'cfe68661', 'plant': '5eb7a01b',
    'fungus': '53b33a7a', 'mite': '2fe0804e',
}
RAW_TAGS |= MATERIAL_RAW_TAGS | MATERIAL_DETAIL_RAW_TAGS
OIL_CHECK_ORACLE_HASHES = {
    ('1', '0'): '000f1771', ('1', '1'): '51f43586',
    ('1', '17'): '4ca7c0d5', ('1', '255'): '2a0e3b42',
    ('2', '0'): '7b377b2e', ('2', '1'): '14eb93c1',
    ('2', '17'): 'ea5a3fa6', ('2', '255'): '2c8d0645',
    ('4', '0'): 'f771c477', ('4', '1'): 'c6140464',
    ('4', '17'): 'a66edc37', ('4', '255'): 'ee4c746d',
}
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
    """Validate oil coverage, ownership and timing scopes before accepting a run."""
    name = command.split()[0].upper()
    if name not in OIL_COMMANDS:
        return
    evidence_tags = OIL_RAW_TAGS | OIL_HASH_TAGS | {
        'OIL_CONTEXT', 'OILCHECK_CONTEXT', 'OILCHECK_RESULT', 'OIL_HEAP', 'OILSTRESS_END'}
    blocks = composite_blocks(records, OIL_COMMANDS, evidence_tags, set())
    matching = [lines for block_name, lines in blocks if block_name == name]
    if len(matching) != 1:
        raise RuntimeError('Need exactly one matching oil command block')
    lines = matching[0]
    if any(line.startswith(('ERROR', 'STRESS_ERROR')) or ',FAIL' in line
           or 'Guru Meditation' in line for line in lines):
        raise RuntimeError('Oil command reported failure')
    allowed = {
        'OILCHECK': {'OILCHECK_CONTEXT', 'OIL_CHECK_HASH', 'OILCHECK_RESULT'},
        'OILFRAMES': OIL_RAW_TAGS | {'OIL_CONTEXT', 'OIL_FRAME_HASH', 'OIL_HEAP'},
        'OILSTRESS': {'OILSTRESS_END'},
    }[name]
    if any(line.split(',')[0] in evidence_tags - allowed for line in lines):
        raise RuntimeError('Unexpected oil evidence for command')
    try:
        mask_memory(lines, ('4',) if name == 'OILSTRESS' else OIL_LAYERS)
        if name == 'OILCHECK':
            context = _oil_one(lines, 'OILCHECK_CONTEXT')
            _oil_context(context)
            if any(context.get(key) != value for key, value in {
                'layers': '1:2:4', 'phases': '0:1:17:255',
                'oracle': 'independent_pixel_ops'}.items()):
                raise RuntimeError('Oil check oracle/context mismatch')
            expected = set(itertools.product(OIL_LAYERS, ('0', '1', '17', '255')))
            hashes = _hash_grid(lines, 'OIL_CHECK_HASH', expected)
            if hashes != OIL_CHECK_ORACLE_HASHES:
                raise RuntimeError('Oil full-frame hash differs from native oracle')
            results = [line for line in lines if line.startswith('OILCHECK_RESULT,')]
            expected_result = ('OILCHECK_RESULT,PASS,pixels=921600,'
                               'scope=independent_operator_oracle_and_tile_partitions,heap_ok=1')
            if results != [expected_result]:
                raise RuntimeError('Oil check result/coverage/heap mismatch')
        elif name == 'OILSTRESS':
            begin = _fields(lines[0].split(',', 1)[1])
            if begin.get('layers') != '4':
                raise RuntimeError('Oil stress layer mismatch')
            _oil_context(begin, dimensions=False)
            end = _oil_one(lines, 'OILSTRESS_END')
            seconds = int(begin['seconds'])
            elapsed, frames = int(end['elapsed_us']), int(end['frames'])
            args = command.split()[1:]
            if args and (len(args) != 1 or not args[0].isdigit() or int(args[0]) != seconds):
                raise RuntimeError('Oil stress duration differs from request')
            if (not 1 <= seconds <= 7200 or frames <= 0 or elapsed <= 0
                    or end.get('stopped') not in {'0', '1'} or end.get('heap_ok') != '1'
                    or (end['stopped'] == '0' and elapsed < seconds * 1000000)):
                raise RuntimeError('Incomplete/failed oil stress duration or heap')
            for suffix in ('before', 'after'):
                _oil_heap_values(end, 'heap_' + suffix, 'largest_' + suffix)
            if int(end['min_free']) > min(int(end['heap_before']), int(end['heap_after'])):
                raise RuntimeError('Invalid oil minimum heap')
        else:
            _validate_oil_frames(lines)
    except (KeyError, ValueError, TypeError) as exc:
        raise RuntimeError('Missing/malformed oil evidence fields') from exc


def _oil_one(lines, tag):
    found = [line for line in lines if line.startswith(tag + ',')]
    if len(found) != 1:
        raise RuntimeError('Missing/duplicate oil evidence: ' + tag)
    return _fields(found[0])


def _oil_context(context, dimensions=True):
    if (context.get('rows') not in {'4', '8', '16'}
            or context.get('mode') not in {str(mode) for mode in range(6)}
            or (dimensions and any(context.get(key) != value for key, value in {
                'width': '320', 'height': '240'}.items()))):
        raise RuntimeError('Unexpected oil dimensions/rows/mode')


def _oil_heap_values(fields, free_key='free', largest_key='largest'):
    free, largest = int(fields[free_key]), int(fields[largest_key])
    if free < 0 or not 0 <= largest <= free or int(fields['min_free']) < 0:
        raise RuntimeError('Invalid oil heap accounting')


def _validate_oil_frames(lines):
    context = _oil_one(lines, 'OIL_CONTEXT')
    _oil_context(context)
    if any(context.get(key) != value for key, value in {
        'plane_bytes': '9600', 'layers': '1:2:4', 'samples': '40',
        'repetitions': '3', 'mask_policies': 'regenerated:persistent',
        'warmups': '3', 'interval_scope': 'completion_including_yield',
        'worker': '0', 'output': 'native_rgb565', 'strategy': 'pingpong',
        'timing': 'base|mask|apply|submit_wait|total|interval'}.items()):
        raise RuntimeError('Unexpected oil frame timing/context contract')
    expected = set(itertools.product(OIL_POLICIES, OIL_LAYERS, ('0',), ('0', '1', '2')))
    for tag in OIL_RAW_TAGS:
        _raw_grid(lines, tag, expected, 40)
    _hash_grid(lines, 'OIL_FRAME_HASH', expected)
    samples = {tag: {} for tag in OIL_RAW_TAGS}
    for line in lines:
        parsed = raw_record(line)
        if parsed and parsed[0] in OIL_RAW_TAGS:
            tag, key, values = parsed
            samples[tag][key] = values
    for key in expected:
        if any(v <= 0 for tag in ('OFR', 'OFI') for v in samples[tag][key]):
            raise RuntimeError('Oil total/interval timing must be positive')
        if key[0] == 'persistent' and any(samples['OFM'][key]):
            raise RuntimeError('Persistent oil masks unexpectedly regenerated')
        if key[0] == 'regenerated' and any(v <= 0 for v in samples['OFM'][key]):
            raise RuntimeError('Regenerated oil masks lack generation timing')
        for tag in OIL_RAW_TAGS - {'OFR', 'OFI'}:
            if any(part > total for part, total in zip(samples[tag][key], samples['OFR'][key])):
                raise RuntimeError('Oil component exceeds total frame span')
        if any(total > interval for total, interval in zip(samples['OFR'][key], samples['OFI'][key])):
            raise RuntimeError('Oil completion interval is shorter than its render span')
    heap = _oil_one(lines, 'OIL_HEAP')
    if heap.get('integrity') != '1':
        raise RuntimeError('Oil frame heap integrity failed')
    _oil_heap_values(heap)
    _oil_heap_values(heap, 'free_before', 'largest_before')
    if int(heap['min_free']) > min(int(heap['free']), int(heap['free_before'])):
        raise RuntimeError('Invalid oil minimum heap')


def validate_flow_records(command, records):
    """Check complete field-renderer records; native hash comparison is external."""
    name = command.split()[0].upper()
    if name not in FLOW_COMMANDS:
        return
    tags = FLOW_RAW_TAGS | {'FLOW_CONTEXT', 'FLOW_CHECK_HASH', 'FLOWCHECK_RESULT', 'FLOW_HEAP'}
    blocks = composite_blocks(records, FLOW_COMMANDS, tags, set())
    matching = [block for block_name, block in blocks if block_name == name]
    if len(matching) != 1:
        raise RuntimeError('Need one complete flow command block')
    lines = matching[0]
    if any(line.startswith(('ERROR', 'STRESS_ERROR')) or ',FAIL' in line
           or 'Guru Meditation' in line for line in lines):
        raise RuntimeError('Flow command reported failure')
    allowed = {'FLOW_CHECK_HASH', 'FLOWCHECK_RESULT'} if name == 'FLOWCHECK' else FLOW_RAW_TAGS | {'FLOW_CONTEXT', 'FLOW_HEAP'}
    if any(line.split(',')[0] in tags - allowed for line in lines):
        raise RuntimeError('Unexpected flow evidence tag')
    try:
        if name == 'FLOWCHECK':
            hashes, rows = {}, set()
            for line in lines:
                if not line.startswith('FLOW_CHECK_HASH,'):
                    continue
                fields = _fields(line)
                preset = fields['preset']
                if (preset not in {'0', '1', '2'} or preset in hashes
                        or fields.get('frame') != '17' or fields.get('rows') not in {'4', '8', '16'}
                        or not re.fullmatch('[0-9a-fA-F]{8}', fields.get('fnv32', ''))):
                    raise RuntimeError('Malformed/duplicate flow hash')
                hashes[preset] = fields['fnv32'].lower()
                rows.add(fields['rows'])
            result_lines = [line for line in lines if line.startswith('FLOWCHECK_RESULT,')]
            if len(hashes) != 3 or len(rows) != 1 or len(result_lines) != 1:
                raise RuntimeError('Incomplete flow hash coverage')
            if not result_lines[0].startswith('FLOWCHECK_RESULT,PASS,'):
                raise RuntimeError('Flow check lacks PASS')
            result = _fields(result_lines[0].replace('FLOWCHECK_RESULT,PASS,', 'RESULT,', 1))
            if result.get('scope') != 'hashes_require_native_comparison' or int(result['state_bytes']) <= 0:
                raise RuntimeError('Unexpected flow check scope/state')
        else:
            context = _oil_one(lines, 'FLOW_CONTEXT')
            if (context.get('rows') not in {'4', '8', '16'}
                    or any(context.get(key) != value for key, value in {
                        'width': '320', 'height': '240', 'presets': '0:1:2',
                        'worker': '0', 'samples': '40', 'repetitions': '3',
                        'clock': '30_ticks_per_second', 'warmups': '3',
                        'interval_scope': 'completion_including_yield',
                        'output': 'native_rgb565', 'strategy': 'pingpong'}.items())):
                raise RuntimeError('Unexpected flow timing/context contract')
            expected = set(itertools.product(('flow',), ('0', '1', '2'), (context['rows'],), ('0', '1', '2')))
            for tag in FLOW_RAW_TAGS:
                _raw_grid(lines, tag, expected, 40)
            samples = {tag: {} for tag in FLOW_RAW_TAGS}
            for line in lines:
                parsed = raw_record(line)
                if parsed and parsed[0] in FLOW_RAW_TAGS:
                    tag, key, values = parsed
                    samples[tag][key] = values
            for key in expected:
                if any(value <= 0 for tag in ('FLR', 'FLI') for value in samples[tag][key]):
                    raise RuntimeError('Flow render/interval timing must be positive')
                for tag in FLOW_RAW_TAGS - {'FLR', 'FLI'}:
                    if any(part > total for part, total in zip(samples[tag][key], samples['FLR'][key])):
                        raise RuntimeError('Flow component exceeds total frame time')
                if any(total > interval for total, interval in zip(samples['FLR'][key], samples['FLI'][key])):
                    raise RuntimeError('Flow interval shorter than render time')
            heap = _oil_one(lines, 'FLOW_HEAP')
            if (heap.get('integrity') != '1' or int(heap['free']) < 0
                    or not 0 <= int(heap['largest']) <= int(heap['free'])
                    or int(heap['state_bytes']) <= 0):
                raise RuntimeError('Flow heap integrity/accounting failed')
    except (KeyError, ValueError, TypeError) as exc:
        raise RuntimeError('Missing/malformed flow evidence fields') from exc


def material_frame_contract(command, lines):
    """Return verified context/effect selection, including legacy all-24 data."""
    context = _oil_one(lines, 'MATERIAL_FRAMES_CONTEXT')
    if any(context.get(key) != value for key, value in {
            'width': '320', 'height': '240', 'samples': '40',
            'repetitions': '3', 'warmups': '3', 'interval_includes_yield': '1',
            'output': 'native_rgb565', 'pipeline': 'pingpong', 'worker': '0',
            'timing': 'prepare|raster|submit_wait|total|completion_interval'}.items()):
        raise RuntimeError('Unexpected material timing contract')
    if context.get('rows') not in {'4', '8', '16'} or context.get('mode') not in set('012345'):
        raise RuntimeError('Invalid material row count/mode')
    words = command.lower().split()
    block2 = len(words) > 1 and words[1] == 'block2'
    requested = words[2:] if block2 else words[1:]
    if block2 and (not requested or any(name not in {'ice', 'mercury', 'lava'} for name in requested)):
        raise RuntimeError('BLOCK2 requires explicit supported material names')
    if len(requested) != len(set(requested)) or any(name not in MATERIAL_NAMES for name in requested):
        raise RuntimeError('Invalid or duplicate material selection in command')
    expected = tuple(name for name in MATERIAL_NAMES if not requested or name in requested)
    schema = context.get('schema', '1')
    detail = schema == '2'
    if schema not in {'1', '2'}:
        raise RuntimeError('Unsupported material timing schema')
    if detail:
        if any(context.get(key) != value for key, value in {
                'dma_detail': 'api_presubmit_reuse_drain', 'buffer_rows': '16',
                'buffers': '2', 'dma_buffer_bytes': '20480', 'quality': 'block2' if block2 else 'full'}.items()):
            raise RuntimeError('Unexpected material DMA/quality contract')
        selection = tuple(_oil_one(lines, 'MATERIAL_FRAMES_SELECTION')['effects'].split(':'))
        if selection != expected:
            raise RuntimeError('Material selection differs from requested canonical effect list')
    else:
        if block2 or requested or any(line.startswith('MATERIAL_FRAMES_SELECTION,') for line in lines):
            raise RuntimeError('Legacy material receipts require the all-24 command')
        selection = MATERIAL_NAMES
    if context.get('effects') != str(len(selection)):
        raise RuntimeError('Material effect count differs from selection')
    return context, selection, detail


def validate_material_records(command, records):
    """Validate material scene hashes, frame samples, and stress heap records."""
    name = command.split()[0].upper()
    if name not in MATERIAL_COMMANDS:
        return
    tags = MATERIAL_RAW_TAGS | MATERIAL_DETAIL_RAW_TAGS | {
        'MATERIAL_CONTEXT', 'MATERIAL_HASH', 'MATERIALCHECK_RESULT',
        'MATERIAL_FRAMES_CONTEXT', 'MATERIAL_FRAME_HASH', 'MATERIAL_HEAP',
        'MATERIAL_FRAMES_SELECTION', 'MATERIAL_DMA_COUNTS',
        'MATERIALSTRESS', 'MATERIALSTRESS_END'}
    blocks = composite_blocks(records, MATERIAL_COMMANDS, tags, set())
    matching = [block for block_name, block in blocks if block_name == name]
    if len(matching) != 1:
        raise RuntimeError('Need one complete material command block')
    lines = matching[0]
    if any(line.startswith(('ERROR', 'STRESS_ERROR')) or ',FAIL' in line
           or 'Guru Meditation' in line for line in lines):
        raise RuntimeError('Material command reported failure')
    allowed = {
        'MATERIALCHECK': {'MATERIAL_CONTEXT', 'MATERIAL_HASH', 'MATERIALCHECK_RESULT'},
        'MATERIALFRAMES': MATERIAL_RAW_TAGS | MATERIAL_DETAIL_RAW_TAGS | {
            'MATERIAL_FRAMES_CONTEXT', 'MATERIAL_FRAME_HASH', 'MATERIAL_HEAP',
            'MATERIAL_FRAMES_SELECTION', 'MATERIAL_DMA_COUNTS'},
        'MATERIALSTRESS': {'MATERIALSTRESS', 'MATERIALSTRESS_END'},
    }[name]
    if any(line.split(',')[0] in tags - allowed for line in lines):
        raise RuntimeError('Unexpected material evidence tag')
    try:
        if name == 'MATERIALCHECK':
            context = _oil_one(lines, 'MATERIAL_CONTEXT')
            if any(context.get(key) != value for key, value in {
                    'width': '320', 'height': '240', 'format': 'rgb565', 'tick': '17'}.items()):
                raise RuntimeError('Unexpected material hash context')
            found = {}
            for line in lines:
                if not line.startswith('MATERIAL_HASH,'):
                    continue
                cells = line.split(',')
                scene = cells[1]
                fields = dict(cell.split('=', 1) for cell in cells[2:])
                if (scene not in MATERIAL_FRAME17_HASHES or scene in found
                        or fields.get('tick') != '17'
                        or fields.get('fnv32', '').lower() != MATERIAL_FRAME17_HASHES[scene]
                        or fields.get('replay') != fields.get('fnv32')
                        or fields.get('stable') != '1' or fields.get('animated') != '1'):
                    raise RuntimeError('Material target frame differs from frozen native RGB565 oracle')
                found[scene] = fields['fnv32'].lower()
            if found.keys() != set(MATERIAL_FRAME17_HASHES):
                raise RuntimeError('Incomplete material hash coverage')
            results = [line for line in lines if line.startswith('MATERIALCHECK_RESULT,')]
            if len(results) != 1 or not results[0].startswith('MATERIALCHECK_RESULT,PASS,'):
                raise RuntimeError('Material check lacks PASS')
            result = _fields(results[0].replace('MATERIALCHECK_RESULT,PASS,', 'RESULT,', 1))
            if (result.get('effects') != '24' or result.get('heap_ok') != '1'
                    or int(result.get('active_cache_payload_bytes', '0')) != 82357
                    or int(result.get('extended_workspace_bytes', '0')) != 9882):
                raise RuntimeError('Unexpected material check state/heap result')
        elif name == 'MATERIALFRAMES':
            context, selection, detail = material_frame_contract(command, lines)
            expected = set(itertools.product(selection, ('0',), ('0',), ('0', '1', '2')))
            raw_tags = MATERIAL_RAW_TAGS | (MATERIAL_DETAIL_RAW_TAGS if detail else set())
            if not detail and any(line.split(',')[0] in MATERIAL_DETAIL_RAW_TAGS | {'MATERIAL_DMA_COUNTS'} for line in lines):
                raise RuntimeError('Legacy material receipt contains unversioned DMA detail')
            for tag in raw_tags:
                _raw_grid(lines, tag, expected, 40)
            samples = {tag: {} for tag in raw_tags}
            for line in lines:
                parsed = raw_record(line)
                if parsed and parsed[0] in raw_tags:
                    tag, key, values = parsed
                    samples[tag][key] = values
            for key in expected:
                if any(value <= 0 for tag in ('MFT', 'MFI') for value in samples[tag][key]):
                    raise RuntimeError('Material total/interval timings must be positive')
                for index in range(40):
                    phase_sum = sum(samples[tag][key][index] for tag in ('MFP', 'MFR', 'MFW'))
                    total = samples['MFT'][key][index]
                    if phase_sum > total:
                        raise RuntimeError('Disjoint material CPU/API/wait phases exceed total frame time')
                    if total > samples['MFI'][key][index]:
                        raise RuntimeError('Material completion interval is shorter than total frame time')
                    if detail and sum(samples[tag][key][index] for tag in MATERIAL_DETAIL_RAW_TAGS) != samples['MFW'][key][index]:
                        raise RuntimeError('Split material API/wait timings do not sum to the retained aggregate')
            if detail:
                counts = set()
                tiles = 240 // int(context['rows'])
                required_counts = {'submit_calls': tiles * 40, 'pre_submit_wait_calls': (tiles - 1) * 40,
                                   'reuse_wait_calls': 0, 'final_drain_calls': 40, 'wait_calls': tiles * 40}
                for line in lines:
                    if not line.startswith('MATERIAL_DMA_COUNTS,'):
                        continue
                    cells = line.split(',')
                    fields = _fields('COUNTS,' + ','.join(cells[2:]))
                    key = (cells[1], fields['rep'])
                    if key in counts or cells[1] not in selection or fields['rep'] not in {'0', '1', '2'}:
                        raise RuntimeError('Duplicate/unexpected material DMA call count')
                    if set(fields) != {'rep'} | set(required_counts) or any(int(fields[k]) != v for k, v in required_counts.items()):
                        raise RuntimeError('Material DMA call counts differ from the fixed ping-pong schedule')
                    counts.add(key)
                if len(counts) != len(selection) * 3:
                    raise RuntimeError('Incomplete material DMA call counts')
                if any(value != 0 for values in samples['MFU'].values() for value in values):
                    raise RuntimeError('Unexpected reuse wait in the fixed alternate-buffer schedule')
            hashes = set()
            for line in lines:
                if line.startswith('MATERIAL_FRAME_HASH,'):
                    cells = line.split(',')
                    fields = _fields('HASH,' + ','.join(cells[2:]))
                    if (len(cells) != 5 or cells[1] not in selection
                            or fields.get('rep') not in {'0', '1', '2'}
                            or not re.fullmatch('[0-9a-fA-F]{8}', fields.get('fnv32', ''))
                            or fields.get('tick') != str(56 + int(fields['rep']) * 43)):
                        raise RuntimeError('Malformed material frame hash/tick')
                    key = (cells[1], fields['rep'])
                    if key in hashes:
                        raise RuntimeError('Duplicate material frame hash')
                    hashes.add(key)
            if len(hashes) != len(selection) * 3:
                raise RuntimeError('Incomplete material frame hash coverage')
            heap = _oil_one(lines, 'MATERIAL_HEAP')
            if detail and (int(heap.get('timing_array_bytes', '0')) != 1440 or int(heap.get('loop_stack_min_free_bytes', '0')) <= 0):
                raise RuntimeError('Missing/invalid material loop stack accounting')
            if (heap.get('integrity') != '1' or int(heap['free']) < 0
                    or not 0 <= int(heap['largest']) <= int(heap['free'])
                    or not 0 <= int(heap['largest_before']) <= int(heap['free_before'])
                    or not 0 <= int(heap['min_free']) <= min(int(heap['free']), int(heap['free_before']))):
                raise RuntimeError('Material heap integrity/accounting failed')
        else:
            ends = [line for line in lines if line.startswith('MATERIALSTRESS_END,')]
            if len(ends) != 1:
                raise RuntimeError('Missing material stress result')
            result = _fields(ends[0])
            if (result.get('heap_ok') != '1' or int(result['frames']) <= 0
                    or int(result['free_after']) < 0
                    or not 0 <= int(result['largest_after']) <= int(result['free_after'])):
                raise RuntimeError('Material stress heap integrity/accounting failed')
    except (KeyError, ValueError, TypeError) as exc:
        raise RuntimeError('Missing/malformed material evidence fields') from exc

def validate_snapshot_records(command, records):
    name = command.split()[0].upper()
    if name not in {'SNAP', 'SNAPBLOCK2'}:
        return None
    blocks = composite_blocks(records, {name}, {'LCDROW'}, {name + '_RESULT'})
    if len(blocks) != 1 or blocks[0][0] != name:
        raise RuntimeError('Need one complete snapshot block')
    lines = blocks[0][1]
    fields = _fields(lines[0].split(',', 1)[1])
    args = command.split()
    if (len(args) not in {2, 3} or args[1] not in set(SCENE_NAMES) | {'mask-' + n for n in MASK_LAYERS} | {'oil', 'oil2', 'oil3', 'oil4'} | set(MATERIAL_NAMES)
            or fields.get('scene') != args[1] or fields.get('frame') != str(int(args[2]) if len(args) == 3 else 17)
            or not 0 <= int(fields['frame']) <= 0xffffffff
            or any(fields.get(k) != v for k, v in {'width': '320', 'height': '240', 'format': 'rgb565', 'source': 'lcd-gram'}.items())):
        raise RuntimeError('Snapshot context differs from request')
    if name == 'SNAPBLOCK2' and (fields.get('quality') != 'block2' or fields.get('scene') not in {'ice', 'mercury', 'lava'}):
        raise RuntimeError('Invalid BLOCK2 snapshot quality/scene')
    if name == 'SNAP' and fields.get('quality', 'full') != 'full':
        raise RuntimeError('Canonical SNAP must retain full quality')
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
    expected = f'{name}_RESULT,PASS,rows=240,pixels=76800,fnv32={hash_value:08x}'
    if found != set(range(240)) or [line for line in lines if line.startswith(name + '_RESULT,')] != [expected]:
        raise RuntimeError('Snapshot row coverage/hash/result mismatch')
    return fields, bytes(pixels)


def main():
    import serial
    p = argparse.ArgumentParser()
    p.add_argument('--output', type=Path, required=True)
    p.add_argument('--commands', nargs='+', default=['ID', 'SELFTEST', 'MEM'])
    p.add_argument('--timeout', type=float, default=1800)
    p.add_argument('--firmware', type=Path, default=ROOT / '.pio/build/cyd-materials-o2/firmware.bin')
    p.add_argument('--profile', choices=['O2','O3'], default='O2')
    p.add_argument('--demo-seconds', type=float, default=0,
                   help='Hold each acknowledged DEMO for 0..120 seconds while monitoring RX')
    p.add_argument('--leave-demo', action='store_true',
                   help='Leave the final acknowledged DEMO running after successful capture')
    a = p.parse_args()
    if not 0 <= a.demo_seconds <= 120:
        p.error('--demo-seconds must be within 0..120')
    if a.leave_demo and a.commands[-1].split()[0].upper() != 'DEMO':
        p.error('--leave-demo requires the final command to be DEMO')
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
    def read_line():
        data = port.readline()
        if not data:
            return None
        raw.write(data); raw.flush()
        line = data.decode('utf-8', errors='replace').strip()
        records.append(line)
        events.write(json.dumps({'unix': time.time(), 'rx': line}) + '\n'); events.flush()
        if line.startswith(('ERROR', 'STRESS_ERROR')) or 'Guru Meditation' in line or 'SELFTEST_RESULT,FAIL' in line or 'VERIFY_RESULT,FAIL' in line or 'COMPCHECK_RESULT,FAIL' in line or 'MASKCHECK_RESULT,FAIL' in line or 'OILCHECK_RESULT,FAIL' in line or 'MATERIALCHECK_RESULT,FAIL' in line or 'SNAP_RESULT,FAIL' in line or 'SNAPBLOCK2_RESULT,FAIL' in line or (line.startswith(('COMPSTRESS_END,', 'MASKSTRESS_END,', 'OILSTRESS_END,', 'MATERIALSTRESS_END,')) and 'heap_ok=0' in line):
            raise RuntimeError(line)
        return line
    def read_until(predicate, timeout):
        start = time.monotonic()
        while time.monotonic() - start < timeout:
            line = read_line()
            if line is not None and predicate(line): return line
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
            if name == 'DEMO' and a.demo_seconds:
                held = {'command': command, 'requested_seconds': a.demo_seconds,
                        'start_unix': time.time(), 'status': 'running'}
                receipt.setdefault('demo_holds', []).append(held)
                save()
                start = time.monotonic()
                try:
                    while time.monotonic() - start < a.demo_seconds:
                        line = read_line()
                        if line is not None and (line == 'READY' or 'rst:0x' in line
                                                 or 'boot:0x' in line or line.startswith('ets ')):
                            raise RuntimeError('Device restarted during DEMO: ' + line)
                    held['status'] = 'complete'
                except Exception:
                    held['status'] = 'failed'
                    raise
                finally:
                    held['elapsed_seconds'] = time.monotonic() - start
                    held['end_unix'] = time.time()
                    save()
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
            validate_oil_records(command, records)
            validate_flow_records(command, records)
            validate_material_records(command, records)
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
        if a.leave_demo:
            receipt.update(end_state='live_demo', leave_demo=a.commands[-1])
        else:
            send('STOP'); read_until(lambda s: s == 'OK,STOP,idle', 10)
            receipt['end_state'] = 'idle'
        receipt['status'] = 'complete'
    except Exception as exc:
        receipt['error'] = str(exc)
        raise
    finally:
        if port.is_open and not (a.leave_demo and receipt['status'] == 'complete'):
            port.write(b'STOP\n'); port.flush()
        port.close(); raw.close(); events.close()
        receipt['end_unix'] = time.time()
        receipt['serial_rx_sha256'] = hashlib.sha256((a.output / 'serial-rx.bin').read_bytes()).hexdigest()
        save()

if __name__ == '__main__':
    main()
