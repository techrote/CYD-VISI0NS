"""Guarded COM28 richer-effects smoothness capture; --plan-only never opens serial."""
import argparse
import csv
import hashlib
import json
import math
from pathlib import Path
import re
import time

from PIL import Image
from retro_param_sweep import Capture, PORT, PARAMETER_RANGES
from compare_lcd_snapshots import parse_blocks, rgb888

MAC = 'b8:bb:11:82:b2:24'
RICH_RANGES = {'phase': (0, 65535), 'scale_q8': (64, 1024), 'speed': (0, 8),
               'hue': (0, 255), 'amount': (0, 255), 'quality': (0, 1)}


def require(value, message):
    if not value:
        raise ValueError(message)


def fields(line, prefix):
    require(line.startswith(prefix + ','), 'wrong record type: ' + line)
    pairs = line.split(',')[1:]
    require(all('=' in value for value in pairs), 'invalid key/value record')
    result = dict(value.split('=', 1) for value in pairs)
    require(len(result) == len(pairs), 'duplicate field in ' + prefix)
    return result


def unique_record(lines, prefix):
    matches = [line for line in lines if line.startswith(prefix + ',')]
    require(len(matches) == 1, 'expected one ' + prefix + ' record')
    return fields(matches[0], prefix)


def percentile(values, percentage):
    return sorted(values)[math.ceil(len(values) * percentage / 100) - 1]


def validate_smooth(lines, frames, first_tick, kind, expected_scene=None):
    require(lines and lines[-1] == 'END,SMOOTH', 'truncated SMOOTH transaction')
    require(not any(line.startswith('ERROR') or 'Guru Meditation' in line for line in lines),
            'device error in SMOOTH transaction')
    summary = unique_record(lines, 'SMOOTH_RESULT')
    begin_lines = [line for line in lines if line.startswith('BEGIN,SMOOTH,')]
    require(len(begin_lines) == 1, 'expected one SMOOTH begin marker')
    begin = fields(begin_lines[0].replace('BEGIN,SMOOTH,', 'SMOOTH_BEGIN,', 1), 'SMOOTH_BEGIN')
    require(begin.get('kind') == kind and int(begin['n']) == frames and int(begin['tick']) == first_tick,
            'SMOOTH begin context mismatch')
    require(summary.get('kind') == kind, 'wrong SMOOTH timing kind')
    if expected_scene is not None:
        require(int(begin['id']) == expected_scene, 'wrong SMOOTH scene ID')
    require(summary.get('scene') == begin.get('scene'), 'SMOOTH scene name changed')
    samples = [fields(line, 'SMOOTH_SAMPLE') for line in lines if line.startswith('SMOOTH_SAMPLE,')]
    require(len(samples) == frames and int(summary['frames']) == frames, 'truncated/raw frame count mismatch')
    for i, sample in enumerate(samples):
        require(int(sample['index']) == i, 'duplicate/reordered sample index')
        require(int(sample['tick']) == (first_tick + 8 + i) & 0xffffffff, 'sample tick discontinuity')
        for key in ('render_us', 'interval_us'):
            sample[key] = int(sample[key])
            require(0 <= sample[key] <= 0xffffffff, 'invalid raw sample duration')
        require(sample['interval_us'] >= sample['render_us'], 'interval shorter than render duration')
    values = [sample['interval_us'] for sample in samples]
    over = [value * 30 > 1_000_000 for value in values]
    run = longest = 0
    for missed in over:
        run = run + 1 if missed else 0
        longest = max(longest, run)
    expected = {'p50_us': percentile(values, 50), 'p95_us': percentile(values, 95),
                'p99_us': percentile(values, 99), 'max_us': max(values), 'total_us': sum(values),
                'render_p95_us': percentile([sample['render_us'] for sample in samples], 95),
                'over30': sum(over), 'over24': sum(value * 24 > 1_000_000 for value in values),
                'max_consecutive_over30': longest, 'start_tick': (first_tick + 8) & 0xffffffff,
                'end_tick': (first_tick + 8 + frames - 1) & 0xffffffff}
    for key, value in expected.items():
        require(int(summary[key]) == value, f'{key} differs from raw samples: {summary[key]} != {value}')
    require(summary.get('heap_integrity') == '1', 'heap-integrity failure')
    require(re.fullmatch('[0-9a-f]{8}', summary.get('frame_hash', '')), 'invalid frame hash')
    summary.update(expected)
    summary['frames'] = frames
    target = int(summary['target_fps'])
    require(target in (16, 24, 30, 32), 'unexpected target FPS')
    if expected_scene is not None:
        expected_target = (16 if 60 <= expected_scene < 84 or 110 <= expected_scene < 112
                           else 32 if 84 <= expected_scene < 108 or 112 <= expected_scene < 114
                           else 30)
        require(target == expected_target, 'scene target FPS disagrees with catalog cohort')
    summary['target_fps'] = target
    summary['target_p95_pass'] = int(summary['p95_us']) * target <= 1_000_000
    summary['target_p99_pass'] = int(summary['p99_us']) * target <= 1_000_000
    summary['over_target'] = sum(value * target > 1_000_000 for value in values)
    return summary, samples, begin


class RichCapture(Capture):
    def check_id(self):
        self.send('ID')
        identity = self.until_pending('IDENTITY,', 10)
        provenance = self.until_pending('PROVENANCE,', 10)
        mission = self.until_pending('RICHER_ID,', 10)
        hardware = fields(identity, 'IDENTITY')
        require(all(hardware.get(name) == expected for name, expected in {
            'model': 'ESP32-D0WD-V3', 'cpu_mhz': '240', 'flash_bytes': '4194304',
            'write_hz': '40000000', 'opt': self.profile}.items()), 'unexpected hardware identity')
        require(fields(provenance, 'PROVENANCE').get('sketch_md5') == self.receipt['firmware_md5'],
                'running image does not match --firmware')
        info = fields(mission, 'RICHER_ID')
        require(info.get('mac', '').lower() == MAC, 'mission MAC mismatch')
        require(info.get('mission') == 'RICHER-EFFECTS-001' and info.get('scenes') == '114',
                'unexpected richer-effects application')
        self.receipt.update(identity=identity, provenance=provenance, richer_id=mission)

    def start(self):
        import serial
        self.output.mkdir(parents=True, exist_ok=False)
        self.save()
        self.port = serial.Serial(port=None, baudrate=115200, timeout=1.0)
        self.port.dtr = self.port.rts = False
        self.port.port = PORT
        self.raw = self.raw_path.open('wb')
        self.events = self.events_path.open('w', encoding='utf-8')
        self.port.open()
        time.sleep(0.3)
        self.port.reset_input_buffer()
        # Only two read-only ID requests occur until both image and mission MAC
        # are confirmed. Inherited Capture.start sends STOP before this MAC check.
        self.check_id()
        self.check_id()
        self.safe_to_control = True
        self.until('STOP', lambda line: line == 'OK,STOP,idle')
        self.save()


def snapshot(capture, scene, tick, stem):
    lines = capture.transact(f'SNAP {scene} {tick}', 'END,SNAP', 120)
    blocks = parse_blocks(lines)
    require(len(blocks) == 1, 'multiple snapshot blocks')
    context, packed, fnv = blocks[0]
    require(int(context['frame']) == tick, 'snapshot tick mismatch')
    directory = capture.output / 'snapshots'
    directory.mkdir(exist_ok=True)
    raw = directory / (stem + '.rgb565le')
    png = directory / (stem + '.png')
    raw.write_bytes(packed)
    Image.frombytes('RGB', (320, 240), rgb888(packed)).save(png)
    record = {'context': context, 'fnv32': f'{fnv:08x}',
              'classification': 'LCD controller GRAM readback; not a camera photograph',
              'firmware_sha256': capture.receipt['firmware_sha256'],
              'rgb565le': raw.name, 'rgb565le_sha256': hashlib.sha256(packed).hexdigest(),
              'png': png.name, 'png_sha256': hashlib.sha256(png.read_bytes()).hexdigest()}
    (directory / (stem + '.json')).write_text(json.dumps(record, indent=2) + '\n', encoding='utf-8')
    return record


def assignments(specs, ranges):
    result = {}
    for spec in specs:
        name, value = spec.split('=', 1)
        require(name in ranges, 'unknown parameter: ' + name)
        value = int(value)
        lo, hi = ranges[name]
        require(lo <= value <= hi, f'{name} must be in {lo}..{hi}')
        require(name not in result, 'duplicate setting: ' + name)
        result[name] = value
    return result


def scene_ids(spec):
    if spec == 'all':
        return list(range(114))
    if spec == 'new':
        return list(range(36))
    if spec == 'claude':
        return list(range(36, 114))
    if spec == 'derivatives':
        return list(range(108, 114))
    if spec == 'pfx':
        return ['pfx']
    values = [int(item) for item in spec.split(',')]
    require(values and len(set(values)) == len(values) and all(0 <= item < 114 for item in values),
            'scenes must be all, new, claude, derivatives, pfx or unique scene IDs 0..113')
    return values


def write_csv(path, records):
    keys = list(dict.fromkeys(key for record in records for key in record))
    with path.open('w', newline='', encoding='utf-8') as stream:
        writer = csv.DictWriter(stream, fieldnames=keys)
        writer.writeheader()
        writer.writerows(records)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--firmware', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--profile', choices=('O2', 'O3'), default='O3')
    parser.add_argument('--scenes', default='all')
    parser.add_argument('--kernels', default='2', help='comma-separated PFX kernel IDs 0,1,2')
    parser.add_argument('--pfx', default='2,1,3', help='layers,detail,blend or layers=2,detail=1,blend=3')
    parser.add_argument('--frames', type=int, default=120)
    parser.add_argument('--repeats', type=int, default=3)
    parser.add_argument('--tick', type=int, default=0)
    parser.add_argument('--cpu-only', action='store_true')
    parser.add_argument('--snapshots', action='store_true')
    parser.add_argument('--lut', type=int, choices=(0, 1), default=None,
                        help='optional polar storage selection; omitted for baseline compatibility')
    parser.add_argument('--set', action='append', default=[], metavar='NAME=INT')
    parser.add_argument('--plan-only', action='store_true')
    args = parser.parse_args()
    try:
        scenes = scene_ids(args.scenes)
        kernels = [int(item) for item in args.kernels.split(',')]
        require(kernels and len(set(kernels)) == len(kernels) and all(0 <= v <= 2 for v in kernels),
                'kernels must contain unique IDs 0..2')
        require(10 <= args.frames <= 600 and 1 <= args.repeats <= 20 and 0 <= args.tick <= 0xffffffff,
                'frames 10..600, repeats 1..20, tick uint32 required')
        specified_settings = assignments(args.set, RICH_RANGES)
        settings = dict(phase=0, scale_q8=256, speed=2, hue=0, amount=128, quality=0)
        settings.update(specified_settings)
        pfx = dict(phase=0, speed=8, hue=128, scale_q8=512, layers=2, detail=1, blend=3)
        if '=' in args.pfx:
            pfx.update(assignments(args.pfx.split(','), PARAMETER_RANGES))
        else:
            parts = [int(value) for value in args.pfx.split(',')]
            require(len(parts) == 3, 'pfx needs layers,detail,blend')
            pfx.update(dict(zip(('layers', 'detail', 'blend'), parts)))
            assignments([f'{name}={value}' for name, value in pfx.items()], PARAMETER_RANGES)
        pfx.update({name: value for name, value in specified_settings.items() if name in pfx})
        require(args.firmware.is_file(), 'firmware file does not exist')
        require(args.plan_only or not args.output.exists(), 'output already exists; choose a new evidence directory')
        plan = {'port': PORT, 'scenes': scenes, 'kernels': kernels, 'pfx': pfx, 'settings': settings,
                'frames': args.frames, 'repeats': args.repeats, 'tick': args.tick,
                'kind': 'kernel' if args.cpu_only else 'service', 'snapshots': args.snapshots,
                'lut': args.lut,
                'end_state': 'richer_gallery_12s'}
    except (ValueError, KeyError) as exc:
        parser.error(str(exc))
    if args.plan_only:
        print(json.dumps({**plan, 'opens_serial': False}, indent=2))
        return
    capture = RichCapture(args.firmware, args.profile, args.output)
    results, samples, snapshots = [], [], []
    complete = False
    try:
        capture.start()
        capture.receipt['plan'] = plan
        capture.set_transport('stream', 16, 1)
        if args.lut is not None:
            lines = capture.transact(f'RICH LUT {args.lut}', 'END,RICH')
            require(any(line.startswith('OK,RICH_LUT,') for line in lines),
                    'polar LUT selection not acknowledged')
            status = unique_record(capture.transact('RICH STATUS', 'END,RICH'), 'RICH_STATUS')
            require(status.get('polar_sram') == str(args.lut), 'polar LUT readback mismatch')
        for name, value in settings.items():
            lines = capture.transact(f'RICH SET {name} {value}', 'END,RICH')
            ack = next((line for line in lines if line.startswith('OK,RICH_SET,')), None)
            require(ack is not None, 'RICH SET was not acknowledged')
            status = unique_record(lines, 'RICH_STATUS')
            require(status.get(name) == str(value), 'RICH parameter readback mismatch')
        for scene in scenes:
            if scene == 'pfx':
                capture.apply_parameters(pfx)
            for kernel in (kernels if scene == 'pfx' else [kernels[-1]]):
                ack = capture.transact(f'RICH KERNEL {kernel}', 'END,RICH')
                require(f'OK,RICH_KERNEL,kernel={kernel}' in ack, 'kernel selection not acknowledged')
                for repeat in range(args.repeats):
                    command = f'{"KERNBENCH" if args.cpu_only else "SMOOTH"} {scene} {args.frames} {args.tick}'
                    lines = capture.transact(command, 'END,SMOOTH', max(90, args.frames * 2))
                    result, raw_samples, begin = validate_smooth(lines, args.frames, args.tick, plan['kind'],
                                                               0xffffffff if scene == 'pfx' else scene)
                    require(int(begin['kernel']) == kernel, 'benchmark used wrong PFX kernel')
                    row = {'scene_id': scene, 'kernel': kernel, 'repeat': repeat, **result}
                    results.append(row)
                    samples.extend({'scene_id': scene, 'kernel': kernel, 'repeat': repeat, **sample}
                                   for sample in raw_samples)
                    capture.receipt.update(completed_measurements=len(results), results=results)
                    write_csv(args.output / 'results.csv', results)
                    write_csv(args.output / 'samples.csv', samples)
                    capture.save()
                if args.snapshots:
                    snapshots.append(snapshot(capture, scene, args.tick,
                                               f'scene-{scene}-kernel-{kernel}-tick-{args.tick}'))
                    capture.receipt['snapshots'] = snapshots
                    capture.save()
        lines = capture.transact('RICH GALLERY 12', 'END,RICH')
        require(any(line.startswith('OK,RICH_GALLERY,') for line in lines), 'gallery failed to restart')
        status = unique_record(capture.transact('RICH STATUS', 'END,RICH'), 'RICH_STATUS')
        require(status.get('active') == '1' and status.get('gallery') == '1', 'gallery not active')
        capture.receipt.update(status='complete', final_status=status, end_state='richer_gallery_12s')
        complete = True
    except Exception as exc:
        capture.receipt.update(error=str(exc), status='incomplete')
        raise
    finally:
        capture.close(complete)
        if complete:
            capture.receipt['end_state'] = 'richer_gallery_12s'
            capture.save()
            (args.output / 'summary.json').write_text(json.dumps({
                'classification': 'physical frame-service intervals; not optical panel cadence',
                'firmware_sha256': capture.receipt['firmware_sha256'], 'results': results,
                'snapshots': snapshots, 'raw_sample_count': len(samples),
                'serial_rx_sha256': capture.receipt['serial_rx_sha256'], 'status': 'complete'}, indent=2) + '\n',
                encoding='utf-8')


if __name__ == '__main__':
    main()
