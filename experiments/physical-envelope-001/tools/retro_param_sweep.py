"""Control and benchmark the serial-driven parametric FX lab on the mission CYD.

This tool never flashes and only opens COM28. It keeps the LCD image native
320x240 RGB565; all control/status text stays on serial, not on the display.

Example:
  python tools/retro_param_sweep.py --firmware evidence/retro-param-control-rig-001/firmware-o3.bin \
    --profile O3 --output evidence/retro-param-control-rig-001/sweeps/hue-layers \
    --sweep hue=0:255:32 --set speed=2 --set scale_q8=256 --set layers=4 \
    --set blend=1 --set detail=2 --frames 120 --snapshot
"""
import argparse
import csv
import hashlib
import itertools
import json
import math
from pathlib import Path
import re
import time

from PIL import Image

try:
    from compare_lcd_snapshots import parse_blocks, rgb888
except ModuleNotFoundError:
    from tools.compare_lcd_snapshots import parse_blocks, rgb888


ROOT = Path(__file__).resolve().parents[1]
PORT = 'COM28'
MAX_PREVIEW_SECONDS = 3600.0
PARAMETER_RANGES = {
    'phase': (0, 65535),
    'speed': (0, 8),
    'hue': (0, 255),
    'scale_q8': (64, 1024),
    'layers': (1, 8),
    'blend': (0, 3),
    'detail': (1, 4),
}
PARAMETER_ORDER = ('phase', 'speed', 'hue', 'scale_q8', 'layers', 'blend', 'detail')
RESULT_COLUMNS = ('config_id', 'repeat', *PARAMETER_ORDER, 'frames', 'render_p50_us', 'render_p95_us',
                  'interval_p50_us', 'interval_p95_us', 'fps_p95_x100', 'frame_tick',
                  'frame_hash', 'heap_free', 'heap_largest', 'heap_min_free', 'heap_integrity',
                  'target_pass_p95', 'tuple')
SAMPLE_COLUMNS = ('config_id', 'repeat', 'sample_index', *PARAMETER_ORDER, 'render_us', 'interval_us', 'tuple')


def parse_int(text, label):
    try:
        return int(text, 10)
    except ValueError as exc:
        raise ValueError(f'{label} must be an integer: {text!r}') from exc


def check_preview_seconds(value):
    value = float(value)
    if not math.isfinite(value) or not 0 <= value <= MAX_PREVIEW_SECONDS:
        raise ValueError(f'--preview-seconds must be within 0..{int(MAX_PREVIEW_SECONDS)}')
    return value


def check_parameter(name, value):
    if name not in PARAMETER_RANGES:
        raise ValueError(f'unknown parameter {name!r}; choose from {", ".join(PARAMETER_ORDER)}')
    low, high = PARAMETER_RANGES[name]
    if not low <= value <= high:
        raise ValueError(f'{name} must be in {low}..{high}, got {value}')
    return value


def parse_assignment(text):
    if '=' not in text:
        raise ValueError(f'expected name=value, got {text!r}')
    name, raw = text.split('=', 1)
    if not re.fullmatch(r'[a-z][a-z0-9_]*', name):
        raise ValueError(f'invalid parameter name {name!r}')
    return name, check_parameter(name, parse_int(raw, name))


def sweep_values(text):
    if '=' not in text:
        raise ValueError(f'expected name=start:stop:step, got {text!r}')
    name, spec = text.split('=', 1)
    if name not in PARAMETER_RANGES:
        raise ValueError(f'unknown parameter {name!r}; choose from {", ".join(PARAMETER_ORDER)}')
    cells = spec.split(':')
    if len(cells) != 3:
        raise ValueError(f'{name} sweep must use start:stop:step')
    start, stop, step = (parse_int(cell, name) for cell in cells)
    if step == 0 or (stop - start) * step < 0:
        raise ValueError(f'{name} sweep step does not approach its stop value')
    values = []
    value = start
    condition = (lambda n: n <= stop) if step > 0 else (lambda n: n >= stop)
    while condition(value):
        values.append(check_parameter(name, value))
        value += step
        if len(values) > 65536:
            raise ValueError(f'{name} sweep is too large')
    if not values:
        raise ValueError(f'{name} sweep has no values')
    return name, values


def parse_record(line, prefix):
    if not line.startswith(prefix + ','):
        raise ValueError(f'expected {prefix} record, received {line!r}')
    values = {}
    for cell in line.split(',')[1:]:
        if '=' in cell:
            key, value = cell.split('=', 1)
            values[key] = value
    return values


def parse_samples(lines, expected_count, expected_tuple=None):
    samples = []
    for line in lines:
        if not line.startswith('PFX_SAMPLE,'):
            continue
        fields = parse_record(line, 'PFX_SAMPLE')
        if not all(key in fields for key in ('index', 'render_us', 'interval_us', 'tuple')):
            raise ValueError(f'malformed PFX_SAMPLE record: {line}')
        try:
            sample = {key: int(fields[key], 10) for key in ('index', 'render_us', 'interval_us')}
        except ValueError as exc:
            raise ValueError(f'non-integer PFX_SAMPLE field: {line}') from exc
        if not re.fullmatch(r'[0-9a-fA-F]{8}', fields['tuple']):
            raise ValueError(f'invalid PFX_SAMPLE tuple hash: {line}')
        sample['tuple'] = fields['tuple'].lower()
        if expected_tuple is not None and sample['tuple'] != expected_tuple.lower():
            raise ValueError(f'PFX_SAMPLE tuple differs from PFX_BENCH summary: {line}')
        samples.append(sample)
    samples.sort(key=lambda sample: sample['index'])
    if len(samples) != expected_count or [sample['index'] for sample in samples] != list(range(expected_count)):
        raise ValueError(f'expected {expected_count} indexed PFX_SAMPLE records; received {len(samples)}')
    if any(sample['render_us'] < 0 or sample['interval_us'] < 0 for sample in samples):
        raise ValueError('PFX_SAMPLE returned a negative timing sample')
    return samples


def parse_benchmark(lines, expected_frames):
    line = next((item for item in lines if item.startswith('PFX_BENCH,')), None)
    if line is None:
        raise RuntimeError('PFX BENCH returned no PFX_BENCH record')
    fields = parse_record(line, 'PFX_BENCH')
    required = ('frames', 'render_p50_us', 'render_p95_us', 'interval_p50_us',
                'interval_p95_us', 'fps_p95_x100', 'frame_tick', *PARAMETER_ORDER,
                'tuple', 'frame_hash', 'heap_free', 'heap_largest', 'heap_min_free',
                'heap_integrity')
    if any(key not in fields for key in required):
        raise RuntimeError(f'missing PFX_BENCH fields: {line}')
    numeric_keys = ('frames', 'render_p50_us', 'render_p95_us', 'interval_p50_us',
                    'interval_p95_us', 'fps_p95_x100', 'frame_tick', *PARAMETER_ORDER,
                    'heap_free', 'heap_largest', 'heap_min_free', 'heap_integrity')
    try:
        for key in numeric_keys:
            fields[key] = int(fields[key], 10)
    except ValueError as exc:
        raise RuntimeError(f'non-integer PFX_BENCH field: {line}') from exc
    if fields['frames'] != expected_frames:
        raise RuntimeError(f'PFX BENCH frame count differs: expected {expected_frames}, received {fields["frames"]}')
    if fields['heap_integrity'] not in (0, 1):
        raise RuntimeError(f'invalid PFX_BENCH heap integrity flag: {line}')
    if any(fields[key] < 0 for key in numeric_keys):
        raise RuntimeError(f'negative PFX_BENCH field: {line}')
    if not re.fullmatch(r'[0-9a-fA-F]{8}', fields['frame_hash']):
        raise RuntimeError(f'invalid PFX_BENCH frame hash: {line}')
    fields['frame_hash'] = fields['frame_hash'].lower()
    if not re.fullmatch(r'[0-9a-fA-F]{8}', fields['tuple']):
        raise RuntimeError(f'invalid PFX_BENCH parameter tuple hash: {line}')
    fields['tuple'] = fields['tuple'].lower()
    samples = parse_samples(lines, expected_frames, fields['tuple'])
    return fields, line, samples


def build_configs(base, sets, sweeps, max_configs):
    fixed = {}
    for spec in sets:
        name, value = parse_assignment(spec)
        if name in fixed:
            raise ValueError(f'{name} was set more than once')
        fixed[name] = value
    dimensions = []
    swept_names = set()
    for spec in sweeps:
        name, values = sweep_values(spec)
        if name in swept_names:
            raise ValueError(f'{name} was swept more than once')
        if name in fixed:
            raise ValueError(f'{name} cannot be both fixed and swept')
        swept_names.add(name)
        dimensions.append((name, values))
    total = 1
    for _, values in dimensions:
        total *= len(values)
    if total > max_configs:
        raise ValueError(f'{total} configurations exceed --max-configs={max_configs}')
    combos = itertools.product(*(values for _, values in dimensions)) if dimensions else [()]
    configs = []
    for combo in combos:
        current = dict(base)
        current.update(fixed)
        current.update({dimensions[i][0]: combo[i] for i in range(len(combo))})
        configs.append({name: check_parameter(name, int(current[name])) for name in PARAMETER_ORDER})
    return configs


def param_tuple(values):
    return ';'.join(f'{name}={values[name]}' for name in PARAMETER_ORDER)


def param_tuple_hash(values):
    value = 2166136261
    for name in PARAMETER_ORDER:
        word = int(values[name])
        for byte in (word & 0xff, (word >> 8) & 0xff):
            value = ((value ^ byte) * 16777619) & 0xffffffff
    return f'{value:08x}'


class Capture:
    def __init__(self, image, profile, output):
        self.image = image
        self.profile = profile
        self.output = output
        self.receipt = {
            'port': PORT,
            'firmware_path': image.resolve().as_posix(),
            'firmware_bytes': image.stat().st_size,
            'firmware_sha256': hashlib.sha256(image.read_bytes()).hexdigest(),
            'firmware_md5': hashlib.md5(image.read_bytes()).hexdigest(),
            'profile': profile,
            'parameter_ranges': {k: list(v) for k, v in PARAMETER_RANGES.items()},
            'started_unix': time.time(),
            'settings': [],
            'status': 'incomplete',
        }
        self.raw_path = output / 'serial-rx.bin'
        self.events_path = output / 'events.jsonl'
        self.raw = None
        self.events = None
        self.port = None
        self.records = []
        self.safe_to_control = False

    def save(self):
        self.receipt['updated_unix'] = time.time()
        (self.output / 'receipt.json').write_text(json.dumps(self.receipt, indent=2) + '\n', encoding='utf-8')

    def event(self, value):
        self.events.write(json.dumps({'unix': time.time(), **value}, separators=(',', ':')) + '\n')
        self.events.flush()

    def read_line(self):
        data = self.port.readline()
        if not data:
            return None
        self.raw.write(data)
        self.raw.flush()
        line = data.decode('utf-8', errors='replace').strip()
        self.records.append(line)
        self.event({'rx': line})
        if line.startswith('ERROR') or 'Guru Meditation' in line or line.startswith('PFX_BENCH,FAIL'):
            raise RuntimeError(f'device error: {line}')
        return line

    def send(self, command):
        self.event({'tx': command})
        self.port.write((command + '\n').encode('ascii'))
        self.port.flush()

    def transact(self, command, end_marker, timeout=30):
        self.records = []
        self.send(command)
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            line = self.read_line()
            if line == end_marker:
                return list(self.records)
        raise TimeoutError(f'{command}: timeout waiting for {end_marker}')

    def until(self, command, predicate, timeout=15):
        self.records = []
        self.send(command)
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            line = self.read_line()
            if line is not None and predicate(line):
                return line
        raise TimeoutError(f'{command}: no expected response before timeout')

    def start(self, preserve_live=False):
        import serial
        self.output.mkdir(parents=True, exist_ok=False)
        self.save()
        # Keep modem lines low before opening, so pyserial cannot reset the board.
        self.port = serial.Serial(port=None, baudrate=115200, timeout=1.0)
        self.port.dtr = False
        self.port.rts = False
        self.port.port = PORT
        self.raw = self.raw_path.open('wb')
        self.events = self.events_path.open('w', encoding='utf-8')
        self.port.open()
        time.sleep(0.3)
        self.port.reset_input_buffer()
        # Identify the target before sending STOP or any other state-changing
        # command. If COM28 is reassigned, the only device command sent before
        # the identity and packaged-image checks pass is the read-only ID query.
        self.send('ID')
        identity = self.until_pending('IDENTITY,', 10)
        provenance = self.until_pending('PROVENANCE,', 10)
        if not all(value in identity for value in (
                'model=ESP32-D0WD-V3', 'cpu_mhz=240', 'flash_bytes=4194304',
                'opt=' + self.profile)):
            raise RuntimeError(f'unexpected target identity: {identity}')
        if 'sketch_md5=' + self.receipt['firmware_md5'] not in provenance:
            raise RuntimeError('running firmware MD5 does not match --firmware image')
        self.receipt.update(identity=identity, provenance=provenance)
        self.save()
        self.safe_to_control = True
        if not preserve_live:
            self.until('STOP', lambda line: line == 'OK,STOP,idle')
        status_lines = self.transact('PFX STATUS', 'END,PFX')
        status = next((line for line in status_lines if line.startswith('PFX_STATUS,')), None)
        if status is None:
            raise RuntimeError('PFX STATUS returned no PFX_STATUS record')
        initial_params = parse_record(status, 'PFX_STATUS')
        if any(name not in initial_params for name in PARAMETER_ORDER):
            raise RuntimeError(f'PFX_STATUS omitted parameter fields: {status}')
        for name in PARAMETER_ORDER:
            check_parameter(name, int(initial_params[name]))
        if initial_params.get('tuple') != param_tuple_hash(initial_params):
            raise RuntimeError('initial PFX_STATUS tuple hash does not match its fields')
        if preserve_live and initial_params.get('active') != '1':
            raise RuntimeError('live-update mode requires an already active PFX renderer')
        self.receipt['initial_pfx_status'] = status
        self.receipt['initial_params'] = initial_params
        self.save()

    def until_pending(self, prefix, timeout):
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            line = self.read_line()
            if line is not None and line.startswith(prefix):
                return line
        raise TimeoutError(f'timeout waiting for {prefix}')

    def set_transport(self, transfer, rows, pipe):
        for command, end_marker in ((f'XFER {transfer}', 'END,XFER'),
                                    (f'ROWS {rows}', 'END,ROWS'),
                                    (f'PIPE {pipe}', 'END,PIPE')):
            lines = self.transact(command, end_marker)
            expected_key = command.split()[0]
            ack = next((line for line in lines if line.startswith(f'OK,{expected_key},')), None)
            if ack is None:
                raise RuntimeError(f'{command}: missing successful transport acknowledgment')
            self.receipt.setdefault('transport_acks', []).append(ack)
        self.receipt['transport'] = {'transfer': transfer, 'rows': rows, 'pipe': pipe}

    def apply_parameters(self, values):
        self.transact('PFX STOP', 'END,PFX')
        for name in PARAMETER_ORDER:
            expected = values[name]
            lines = self.transact(f'PFX SET {name} {expected}', 'END,PFX')
            ack = next((line for line in lines if line.startswith('OK,PFX_SET,')), None)
            if ack is None:
                raise RuntimeError(f'PFX SET {name}: missing acknowledgment')
            fields = parse_record(ack, 'OK')
            if fields.get('name') != name or fields.get('value') != str(expected):
                raise RuntimeError(f'PFX SET {name}: unexpected acknowledgment {ack}')
        status_lines = self.transact('PFX STATUS', 'END,PFX')
        status_line = next((line for line in status_lines if line.startswith('PFX_STATUS,')), None)
        if status_line is None:
            raise RuntimeError('PFX STATUS returned no state record after SET')
        actual = parse_record(status_line, 'PFX_STATUS')
        if any(actual.get(name) != str(values[name]) for name in PARAMETER_ORDER):
            raise RuntimeError(f'firmware state differs from requested parameters: {actual}')
        if actual.get('tuple') != param_tuple_hash(values):
            raise RuntimeError(f'firmware PFX_STATUS tuple hash differs: {actual.get("tuple")}')
        self.transact('PFX START', 'END,PFX')
        return status_line

    def benchmark(self, frames, timeout):
        lines = self.transact(f'PFX BENCH {frames}', 'END,PFX', timeout)
        return parse_benchmark(lines, frames)

    def hold_live(self, seconds):
        deadline = time.monotonic() + seconds
        while time.monotonic() < deadline:
            line = self.read_line()
            if line is not None and (line == 'READY' or line.startswith(('rst:0x', 'boot:0x', 'ets '))):
                raise RuntimeError(f'device restarted during live preview: {line}')

    def snapshot(self, config_id, values, tick, stage='after'):
        if stage not in ('before', 'after'):
            raise ValueError(f'invalid snapshot stage {stage!r}')
        lines = self.transact(f'SNAP pfx {tick}', 'END,SNAP', timeout=120)
        context, packed, fnv = parse_blocks(lines)[0]
        if context.get('scene') != 'pfx':
            raise RuntimeError(f'SNAP returned unexpected scene context: {context}')
        if any(context.get(name) != str(values[name]) for name in PARAMETER_ORDER):
            raise RuntimeError(f'SNAP parameter context differs from request: {context}')
        if context.get('tuple') != param_tuple_hash(values):
            raise RuntimeError(f'SNAP parameter tuple hash differs: {context.get("tuple")}')
        name = 'cfg-' + str(config_id).zfill(4) + '-' + '-'.join(f'{k}-{values[k]}' for k in PARAMETER_ORDER)
        out = self.output / 'snapshots'
        out.mkdir(exist_ok=True)
        # Preserve the historical post-run filename while giving an optional
        # pre-preview capture a distinct path for before/after soak comparisons.
        stem = out / (name + ('-before' if stage == 'before' else ''))
        Image.frombytes('RGB', (320, 240), rgb888(packed)).save(stem.with_suffix('.png'))
        stem.with_suffix('.rgb565le').write_bytes(packed)
        record = {
            'scene': 'pfx', 'frame': int(context.get('frame', tick)), 'context': context,
            'params': values, 'stage': stage, 'fnv32': f'{fnv:08x}',
            'rgb565le_sha256': hashlib.sha256(packed).hexdigest(),
            'png_sha256': hashlib.sha256(stem.with_suffix('.png').read_bytes()).hexdigest(),
            'png': stem.with_suffix('.png').name,
            'rgb565le': stem.with_suffix('.rgb565le').name,
            'firmware_sha256': self.receipt['firmware_sha256'],
            'identity': self.receipt.get('identity'),
            'provenance': self.receipt.get('provenance'),
            'classification': 'LCD controller GRAM readback; not a camera photograph',
        }
        stem.with_suffix('.json').write_text(json.dumps(record, indent=2) + '\n', encoding='utf-8')
        return record

    def close(self, leave_live):
        try:
            if self.port and self.port.is_open and self.safe_to_control and not leave_live:
                try:
                    self.transact('PFX STOP', 'END,PFX', timeout=10)
                    self.until('STOP', lambda line: line == 'OK,STOP,idle', timeout=10)
                    self.receipt['end_state'] = 'idle'
                except Exception as exc:
                    self.receipt['shutdown_error'] = str(exc)
            elif leave_live:
                self.receipt['end_state'] = 'live_pfx'
        finally:
            if self.port:
                self.port.close()
            if self.raw:
                self.raw.close()
            if self.events:
                self.events.close()
            if self.raw_path.exists():
                raw = self.raw_path.read_bytes()
                self.receipt['serial_rx_sha256'] = hashlib.sha256(raw).hexdigest()
                self.receipt['serial_rx_bytes'] = len(raw)
            self.receipt['ended_unix'] = time.time()
            self.save()


def write_report(output, receipt, results, samples, snapshots, target_fps):
    columns = list(RESULT_COLUMNS)
    with (output / 'results.csv').open('w', newline='', encoding='utf-8') as stream:
        writer = csv.DictWriter(stream, fieldnames=columns)
        writer.writeheader()
        for row in results:
            writer.writerow({key: row.get(key, '') for key in columns})
    with (output / 'samples.csv').open('w', newline='', encoding='utf-8') as stream:
        writer = csv.DictWriter(stream, fieldnames=SAMPLE_COLUMNS)
        writer.writeheader()
        writer.writerows({key: row.get(key, '') for key in SAMPLE_COLUMNS} for row in samples)
    summary = {
        'classification': 'Physical PFX kernel and completed-frame measurements on mission CYD COM28',
        'heap_measurement': 'PFX_BENCH post-timing snapshot; no MEM probe is included in each timing run',
        'firmware_sha256': receipt.get('firmware_sha256'),
        'source_provenance': receipt.get('provenance'),
        'identity': receipt.get('identity'),
        'transport': receipt.get('transport'),
        'configurations': len(results),
        'measurements': len(results),
        'raw_sample_count': len(samples),
        'target_fps': target_fps,
        'p95_passes': sum(row['target_pass_p95'] for row in results),
        'p95_target_us': 1_000_000 // target_fps,
        'snapshot_count': len(snapshots),
        'serial_rx_sha256': receipt.get('serial_rx_sha256'),
        'results': results,
        'snapshots': snapshots,
    }
    (output / 'summary.json').write_text(json.dumps(summary, indent=2) + '\n', encoding='utf-8')
    lines = [
        '# Parametric FX sweep', '',
        'Physical measurements are frame-service intervals, not optical panel scanout.',
        'The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.', '',
        f"Firmware SHA-256: `{receipt.get('firmware_sha256')}`  ",
        f"Source provenance: `{receipt.get('provenance')}`  ",
        f"Transport: `{receipt.get('transport')}`", '',
        f"Target: `{target_fps}` fps (interval p95 × target fps ≤ 1,000,000)  ",
        '| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |',
        '| ---: | ---: | --- | ---: | ---: | ---: | :---: |',
    ]
    for row in results:
        params = ', '.join(f'{name}={row[name]}' for name in PARAMETER_ORDER)
        passed = row['target_pass_p95']
        lines.append(f"| {row['config_id']} | {row['repeat']} | {params} | {row['render_p50_us']:,}/{row['render_p95_us']:,} | "
                     f"{row['interval_p50_us']:,}/{row['interval_p95_us']:,} | "
                     f"{row['heap_free']:,}/{row['heap_largest']:,}/{row['heap_min_free']:,} (integrity={row['heap_integrity']}) | "
                     f"{'PASS' if passed else 'MISS'} |")
    lines += ['', f"Snapshots: {len(snapshots)} LCD GRAM readbacks. Raw samples: {len(samples)}. Raw serial SHA-256: `{receipt.get('serial_rx_sha256')}`.",
              'See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.']
    if snapshots:
        lines += ['', '## LCD GRAM readbacks', '']
        for item in snapshots:
            lines.append(f"![PFX parameter snapshot at tick {item['frame']}](snapshots/{item['png']})")
    (output / 'README.md').write_text('\n'.join(lines) + '\n', encoding='utf-8')


def read_live_status(capture):
    lines = capture.transact('PFX STATUS', 'END,PFX')
    line = next((item for item in lines if item.startswith('PFX_STATUS,')), None)
    if line is None:
        raise RuntimeError('PFX STATUS returned no PFX_STATUS record')
    fields = parse_record(line, 'PFX_STATUS')
    if any(name not in fields for name in ('active', 'tick', *PARAMETER_ORDER, 'tuple')):
        raise RuntimeError(f'PFX_STATUS omitted fields: {line}')
    values = {name: check_parameter(name, int(fields[name])) for name in PARAMETER_ORDER}
    if fields['tuple'] != param_tuple_hash(values):
        raise RuntimeError(f'PFX_STATUS tuple hash does not match its fields: {line}')
    fields['tick'] = int(fields['tick'])
    fields['values'] = values
    return fields, line


def verify_transport_readback(capture):
    result = {}
    for command, end_marker, key in (('XFER', 'END,XFER', 'transfer'),
                                     ('ROWS', 'END,ROWS', 'rows'),
                                     ('PIPE', 'END,PIPE', 'pipe')):
        lines = capture.transact(command, end_marker)
        ack = next((line for line in lines if line.startswith(f'OK,{command},')), None)
        if ack is None:
            raise RuntimeError(f'{command} readback did not return a successful acknowledgment')
        result[key] = parse_record(ack, 'OK').get(key)
    result['rows'] = int(result['rows'])
    result['pipe'] = int(result['pipe'])
    capture.receipt['transport_readback'] = result
    return result


def write_live_update_report(output, receipt):
    (output / 'live-updates.json').write_text(json.dumps({
        'classification': 'Live PFX control changes while the renderer remains active; LCD captures are explicit stop/render/readback/restart points.',
        'firmware_sha256': receipt.get('firmware_sha256'),
        'identity': receipt.get('identity'),
        'provenance': receipt.get('provenance'),
        'transport_readback': receipt.get('transport_readback'),
        'initial_status': receipt.get('initial_pfx_status'),
        'settle_seconds': receipt.get('settle_seconds'),
        'updates': receipt.get('live_updates', []),
        'final_snapshot': receipt.get('final_snapshot'),
        'serial_rx_sha256': receipt.get('serial_rx_sha256'),
        'serial_rx_bytes': receipt.get('serial_rx_bytes'),
    }, indent=2) + '\n', encoding='utf-8')
    lines = [
        '# Live PFX parameter updates', '',
        'The tool verified the running board identity and exact firmware image before issuing parameter writes.',
        'Each `PFX SET` was followed by status verification while `active=1`. Optional LCD GRAM captures explicitly stop live animation, render one parameterized frame, read it back, and restart the effect.', '',
        f"Firmware SHA-256: `{receipt.get('firmware_sha256')}`  ",
        f"Source: `{receipt.get('provenance')}`  ",
        f"Transport readback: `{receipt.get('transport_readback')}`  ",
        f"Raw serial SHA-256: `{receipt.get('serial_rx_sha256')}`", '',
        '| # | Change | Prior layers×detail | Before tuple | Active status after set | SET round-trip (ms) | Tick delta during settle | GRAM FNV |',
        '| ---: | --- | ---: | --- | --- | ---: | ---: | --- |',
    ]
    for index, item in enumerate(receipt.get('live_updates', [])):
        before = item.get('before', {})
        before_values = before.get('values', {})
        workload = (f"{before_values.get('layers', '?')}×{before_values.get('detail', '?')}")
        after = item.get('after', {})
        snap = item.get('snapshot') or {}
        latency = item.get('set_round_trip_ms')
        latency_text = f'{latency:.3f}' if latency is not None else ''
        lines.append(f"| {index} | `{item['name']}={item['value']}` | {workload} | `{before.get('tuple', '')}` | "
                     f"active={after.get('active', '?')}, tick={after.get('tick', '?')}, tuple=`{after.get('tuple', '')}` | "
                     f"{latency_text} | {item.get('settle_tick_delta', '')} | `{snap.get('fnv32', '')}` |")
    final_snapshot = receipt.get('final_snapshot')
    if final_snapshot:
        final_params = final_snapshot.get('params', {})
        final_workload = f"{final_params.get('layers', '?')}×{final_params.get('detail', '?')}"
        lines.append(f"| final | restored tuple | {final_workload} | `{final_snapshot.get('context', {}).get('tuple', '')}` | — | — | — | `{final_snapshot.get('fnv32', '')}` |")
    for index, item in enumerate(receipt.get('live_updates', [])):
        snap = item.get('snapshot')
        if snap:
            lines += ['', f"## Update {index}: {item['name']}={item['value']}", '',
                      f"![LCD GRAM capture after {item['name']}={item['value']}](snapshots/{snap['png']})"]
    if final_snapshot:
        lines += ['', '## Final LCD GRAM capture', '',
                  f"![Final native LCD GRAM capture](snapshots/{final_snapshot['png']})"]
    lines += ['', 'Raw `serial-rx.bin`, timestamped `events.jsonl`, `receipt.json`, and `live-updates.json` preserve the complete run.']
    (output / 'README.md').write_text('\n'.join(lines) + '\n', encoding='utf-8')


def run_live_updates(args):
    if args.sweep:
        raise ValueError('--sweep cannot be combined with --live-updates')
    if not args.set:
        raise ValueError('--live-updates requires at least one --set NAME=INT')
    if args.snapshot_before:
        raise ValueError('--snapshot-before is not supported in --live-updates mode')
    if args.snapshot and args.snapshot_final:
        raise ValueError('--snapshot and --snapshot-final are mutually exclusive in --live-updates mode')
    updates = [parse_assignment(spec) for spec in args.set]
    capture = Capture(args.firmware, args.profile, args.output)
    try:
        capture.start(preserve_live=True)
        capture.receipt.update(mode='live_updates', requested_updates=[{'name': name, 'value': value}
                                                                       for name, value in updates],
                               settle_seconds=args.preview_seconds, snapshot_each_update=args.snapshot,
                               snapshot_final=args.snapshot_final)
        verify_transport_readback(capture)
        current_status, _ = read_live_status(capture)
        if current_status['active'] != '1':
            raise RuntimeError('live renderer stopped before the first parameter update')
        current = current_status['values']
        snapshots = []
        for index, (name, value) in enumerate(updates):
            before_status, before_line = read_live_status(capture)
            if before_status['active'] != '1':
                raise RuntimeError(f'PFX became inactive before update {index}: {before_line}')
            set_started = time.monotonic()
            ack_lines = capture.transact(f'PFX SET {name} {value}', 'END,PFX')
            set_latency_ms = (time.monotonic() - set_started) * 1000.0
            ack = next((line for line in ack_lines if line.startswith('OK,PFX_SET,')), None)
            if ack is None:
                raise RuntimeError(f'PFX SET {name} {value}: missing successful acknowledgment')
            ack_fields = parse_record(ack, 'OK')
            if ack_fields.get('name') != name or ack_fields.get('value') != str(value):
                raise RuntimeError(f'unexpected PFX SET acknowledgment: {ack}')
            after_status, after_line = read_live_status(capture)
            if after_status['active'] != '1' or after_status['values'][name] != value:
                raise RuntimeError(f'live PFX update did not remain active or apply: {after_line}')
            before_tick = after_status['tick']
            if args.preview_seconds:
                time.sleep(args.preview_seconds)
            settled_status, settled_line = read_live_status(capture)
            if settled_status['active'] != '1':
                raise RuntimeError(f'PFX stopped during live settle: {settled_line}')
            tick_delta = (settled_status['tick'] - before_tick) & 0xffffffff
            current = settled_status['values']
            snap = None
            if args.snapshot:
                snap = capture.snapshot(index, current, args.snapshot_tick, stage='after')
                snapshots.append(snap)
                restart_lines = capture.transact('PFX START', 'END,PFX')
                restart = next((line for line in restart_lines if line.startswith('OK,PFX_START,')), None)
                if restart is None:
                    raise RuntimeError('PFX failed to restart after GRAM capture')
                resumed_status, resumed_line = read_live_status(capture)
                if resumed_status['active'] != '1':
                    raise RuntimeError(f'PFX did not remain active after GRAM capture: {resumed_line}')
            record = {
                'name': name, 'value': value, 'ack': ack,
                'set_round_trip_ms': set_latency_ms,
                'before': before_status, 'after': after_status,
                'settled': settled_status, 'settle_tick_delta': tick_delta,
                'snapshot': snap,
            }
            capture.receipt.setdefault('live_updates', []).append(record)
            capture.receipt['completed_updates'] = index + 1
            capture.receipt['completed_snapshots'] = len(snapshots)
            capture.save()
        if args.snapshot_final:
            capture.receipt['final_snapshot'] = capture.snapshot(len(updates), current,
                                                                 args.snapshot_tick, stage='after')
            capture.save()
        if args.leave_live:
            active_status, active_line = read_live_status(capture)
            if active_status['active'] != '1':
                capture.transact('PFX START', 'END,PFX')
                active_status, active_line = read_live_status(capture)
            if active_status['active'] != '1':
                raise RuntimeError(f'could not leave PFX active: {active_line}')
            capture.receipt['end_state'] = 'live_pfx'
        capture.receipt['status'] = 'complete'
    except Exception as exc:
        capture.receipt['error'] = str(exc)
        capture.receipt['status'] = 'incomplete'
        raise
    finally:
        capture.close(args.leave_live and capture.receipt.get('status') == 'complete')
    if capture.receipt.get('status') == 'complete':
        write_live_update_report(args.output, capture.receipt)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--firmware', type=Path, required=True, help='exact O2/O3 image expected to be running; never flashed')
    parser.add_argument('--profile', choices=('O2', 'O3'), default='O3')
    parser.add_argument('--target-fps', choices=(16, 18, 24, 26, 29, 30, 31, 32), type=int, default=32,
                        help='p95 interval acceptance target for each tuple')
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--set', action='append', default=[], metavar='NAME=INT', help='fixed parameter; repeatable')
    parser.add_argument('--sweep', action='append', default=[], metavar='NAME=START:STOP:STEP', help='inclusive integer sweep; repeatable')
    parser.add_argument('--live-updates', action='store_true',
                        help='apply each --set in order while PFX is already active; no stop before writes')
    parser.add_argument('--frames', type=int, default=120, help='measured samples per tuple (3..120; firmware adds 3 warmups)')
    parser.add_argument('--repetitions', type=int, default=3, help='deterministic BENCH repetitions per parameter tuple (1..20)')
    parser.add_argument('--max-configs', type=int, default=128)
    parser.add_argument('--transfer', choices=('legacy', 'direct', 'stream'), default='stream')
    parser.add_argument('--rows', choices=(4, 8, 16), type=int, default=16)
    parser.add_argument('--pipe', choices=(0, 1), type=int, default=1)
    parser.add_argument('--snapshot', action='store_true', help='capture one native-size LCD GRAM frame per tuple')
    parser.add_argument('--snapshot-final', action='store_true',
                        help='in live-update mode, capture one final native GRAM frame after the ordered writes')
    parser.add_argument('--snapshot-before', action='store_true',
                        help='capture each tuple before live preview and benchmarks; combine with --snapshot for before/after')
    parser.add_argument('--snapshot-tick', type=int, default=17)
    parser.add_argument('--preview-seconds', type=float, default=0,
                        help='show each setting live before benchmarking (0..3600 seconds per tuple)')
    parser.add_argument('--timeout', type=float, default=0, help='PFX BENCH command timeout; 0 derives it from frames')
    parser.add_argument('--leave-live', action='store_true', help='leave the final PFX effect running after capture')
    parser.add_argument('--plan-only', action='store_true', help='validate command-line ranges and show sweep size without opening COM28')
    args = parser.parse_args()
    if not 3 <= args.frames <= 120:
        parser.error('--frames must be in 3..120 (firmware sample buffer limit)')
    if not 1 <= args.repetitions <= 20:
        parser.error('--repetitions must be in 1..20')
    if args.max_configs <= 0:
        parser.error('--max-configs must be positive')
    if not 0 <= args.snapshot_tick <= 0xffffffff:
        parser.error('--snapshot-tick must fit uint32')
    try:
        args.preview_seconds = check_preview_seconds(args.preview_seconds)
    except ValueError as exc:
        parser.error(str(exc))
    if args.timeout < 0:
        parser.error('--timeout cannot be negative')
    if not args.firmware.is_file():
        parser.error(f'firmware image not found: {args.firmware}')
    if args.snapshot_final and not args.live_updates:
        parser.error('--snapshot-final is only valid with --live-updates')
    if args.plan_only:
        try:
            if args.live_updates:
                if args.sweep or not args.set or args.snapshot_before:
                    raise ValueError('--live-updates requires --set, excludes --sweep, and does not support --snapshot-before')
                if args.snapshot and args.snapshot_final:
                    raise ValueError('--snapshot and --snapshot-final are mutually exclusive in --live-updates mode')
                updates = [parse_assignment(spec) for spec in args.set]
                config_summary = {'update_count': len(updates), 'ordered_updates': updates}
            else:
                configs = build_configs({name: low for name, (low, _) in PARAMETER_RANGES.items()},
                                        args.set, args.sweep, args.max_configs)
                config_summary = {'configuration_count': len(configs)}
        except ValueError as exc:
            parser.error(str(exc))
        print(json.dumps({'port': PORT, 'firmware': str(args.firmware), 'frames': args.frames,
                          'repetitions': args.repetitions,
                          'target_fps': args.target_fps,
                          'sweeps': args.sweep, 'fixed': args.set,
                          **config_summary, 'live_updates': args.live_updates,
                          'transport': [args.transfer, args.rows, args.pipe],
                          'snapshot_before': args.snapshot_before, 'snapshot_after': args.snapshot,
                          'snapshot_final': args.snapshot_final,
                          'preview_seconds': args.preview_seconds,
                          'opens_serial': False}, indent=2))
        return

    if args.live_updates:
        try:
            run_live_updates(args)
        except ValueError as exc:
            parser.error(str(exc))
        return

    capture = Capture(args.firmware, args.profile, args.output)
    results = []
    sample_rows = []
    snapshots = []
    try:
        capture.start()
        capture.receipt['requested_sweeps'] = args.sweep
        capture.receipt['requested_fixed'] = args.set
        capture.receipt['frames_per_configuration'] = args.frames
        capture.receipt['repetitions_per_configuration'] = args.repetitions
        capture.receipt['target_fps'] = args.target_fps
        capture.receipt['snapshot'] = args.snapshot
        capture.receipt['snapshot_before'] = args.snapshot_before
        capture.receipt['preview_seconds_per_configuration'] = args.preview_seconds
        capture.set_transport(args.transfer, args.rows, args.pipe)
        baseline = {name: int(capture.receipt['initial_params'][name]) for name in PARAMETER_ORDER}
        configs = build_configs(baseline, args.set, args.sweep, args.max_configs)
        capture.receipt['configuration_count'] = len(configs)
        capture.save()
        timeout = args.timeout or max(120, args.frames / 2 + 30)
        for config_id, values in enumerate(configs):
            capture.apply_parameters(values)
            capture.receipt['active_config_id'] = config_id
            capture.receipt['active_params'] = values
            capture.save()
            if args.snapshot_before:
                snap = capture.snapshot(config_id, values, args.snapshot_tick, stage='before')
                snapshots.append(snap)
                capture.receipt['completed_snapshots'] = len(snapshots)
                capture.save()
            if args.preview_seconds:
                capture.hold_live(args.preview_seconds)
            for repeat in range(args.repetitions):
                bench, bench_line, samples = capture.benchmark(args.frames, timeout)
                if int(bench['frames']) != args.frames:
                    raise RuntimeError(f'PFX BENCH frame count differs: expected {args.frames}, received {bench["frames"]}')
                if any(bench.get(name) != values[name] for name in PARAMETER_ORDER):
                    raise RuntimeError(f'PFX_BENCH parameter fields differ: {bench_line}')
                if bench['tuple'] != param_tuple_hash(values):
                    raise RuntimeError(f'PFX_BENCH parameter tuple hash differs: {bench["tuple"]}')
                row = {'config_id': config_id, 'repeat': repeat, **values, **bench,
                       'target_pass_p95': bench['interval_p95_us'] * args.target_fps <= 1_000_000}
                results.append(row)
                sample_rows.extend({
                    'config_id': config_id,
                    'repeat': repeat,
                    'sample_index': sample['index'],
                    **values,
                    'render_us': sample['render_us'],
                    'interval_us': sample['interval_us'],
                    'tuple': sample['tuple'],
                } for sample in samples)
                capture.receipt.setdefault('bench_records', []).append(bench_line)
                capture.receipt['completed_measurements'] = len(results)
                capture.receipt['completed_raw_samples'] = len(sample_rows)
                capture.save()
            capture.receipt['completed_configs'] = config_id + 1
            capture.save()
            if args.snapshot:
                snap = capture.snapshot(config_id, values, args.snapshot_tick, stage='after')
                snapshots.append(snap)
                capture.receipt['completed_snapshots'] = len(snapshots)
                capture.save()
        if args.leave_live:
            capture.transact('PFX START', 'END,PFX')
        capture.receipt['results'] = results
        capture.receipt['status'] = 'complete'
    except Exception as exc:
        capture.receipt['error'] = str(exc)
        capture.receipt['status'] = 'incomplete'
        raise
    finally:
        capture.close(args.leave_live and capture.receipt.get('status') == 'complete')
    if capture.receipt.get('status') == 'complete':
        write_report(args.output, capture.receipt, results, sample_rows, snapshots, args.target_fps)


if __name__ == '__main__':
    main()
