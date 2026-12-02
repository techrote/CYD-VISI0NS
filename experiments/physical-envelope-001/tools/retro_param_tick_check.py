"""Read-only PFX live-tick check for an already-running renderer.

This opens only COM28 with DTR/RTS low, verifies packaged image provenance,
issues ID and PFX STATUS queries, and confirms that the active frame tick
advances over a short interval. It never stops, starts, resets, flashes, or
changes renderer parameters.

Example:
  python tools/retro_param_tick_check.py --firmware evidence/retro-param-control-rig-001/firmware-o3.bin \
    --profile O3 --output evidence/retro-param-control-rig-001/live-tick-check-001
"""
import argparse
import json
import time
from pathlib import Path

from retro_param_sweep import Capture, PARAMETER_ORDER, parse_record


def read_status(capture):
    lines = capture.transact('PFX STATUS', 'END,PFX')
    line = next((row for row in lines if row.startswith('PFX_STATUS,')), None)
    if line is None:
        raise RuntimeError('PFX STATUS returned no PFX_STATUS record')
    return line, parse_record(line, 'PFX_STATUS')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--firmware', type=Path, required=True)
    parser.add_argument('--profile', choices=('O2', 'O3'), default='O3')
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--interval-seconds', type=float, default=3.0)
    args = parser.parse_args()
    if not 0.25 <= args.interval_seconds <= 30.0:
        parser.error('--interval-seconds must be within 0.25..30')

    capture = Capture(args.firmware.resolve(), args.profile, args.output.resolve())
    try:
        capture.start(preserve_live=True)
        first_line, first = read_status(capture)
        if first.get('active') != '1':
            raise RuntimeError('PFX renderer is not active')
        first_tick = int(first['tick'])
        first_tuple = first.get('tuple')
        for name in PARAMETER_ORDER:
            if name not in first:
                raise RuntimeError(f'PFX_STATUS omitted {name}')

        time.sleep(args.interval_seconds)
        second_line, second = read_status(capture)
        if second.get('active') != '1':
            raise RuntimeError('PFX renderer stopped during the status interval')
        if second.get('tuple') != first_tuple:
            raise RuntimeError('renderer parameters changed during the read-only check')
        second_tick = int(second['tick'])
        tick_delta = (second_tick - first_tick) & 0xffffffff
        if tick_delta == 0:
            raise RuntimeError('PFX frame tick did not advance')

        capture.receipt['tick_check'] = {
            'classification': 'read-only live-renderer tick progression check',
            'interval_seconds': args.interval_seconds,
            'first_status': first_line,
            'second_status': second_line,
            'tick_delta': tick_delta,
            'tuple_unchanged': True,
            'active_both_samples': True,
            'commands_sent': ['ID', 'PFX STATUS', 'PFX STATUS'],
            'state_changes': [],
        }
        capture.receipt['status'] = 'complete'
    except Exception as exc:
        capture.receipt['error'] = str(exc)
        capture.receipt['status'] = 'incomplete'
        raise
    finally:
        capture.close(leave_live=True)

    result = capture.receipt['tick_check']
    print(json.dumps({
        'status': capture.receipt['status'],
        'output': str(args.output.resolve()),
        'first_tick': int(parse_record(result['first_status'], 'PFX_STATUS')['tick']),
        'second_tick': int(parse_record(result['second_status'], 'PFX_STATUS')['tick']),
        'tick_delta': result['tick_delta'],
        'tuple_unchanged': result['tuple_unchanged'],
        'renderer_left_live': capture.receipt.get('end_state') == 'live_pfx',
        'serial_rx_sha256': capture.receipt.get('serial_rx_sha256'),
    }, indent=2))


if __name__ == '__main__':
    main()
