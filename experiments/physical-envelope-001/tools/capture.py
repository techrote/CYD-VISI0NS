"""COM28-only capture. Never flashes and never changes DTR/RTS after opening."""
import argparse
import hashlib
import json
from pathlib import Path
import time
import serial

ROOT = Path(__file__).resolve().parents[1]
RAW_TAGS = {'KR', 'LCR', 'PRAW', 'FR', 'FRC', 'FRW', 'FRI', 'FRB', 'COR', 'SCR'}

def main():
    p = argparse.ArgumentParser()
    p.add_argument('--output', type=Path, required=True)
    p.add_argument('--commands', nargs='+', default=['ID', 'SELFTEST', 'MEM'])
    p.add_argument('--timeout', type=float, default=1800)
    p.add_argument('--firmware', type=Path, default=ROOT / '.pio/build/cyd-lab-o2/firmware.bin')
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
            if line.startswith(('ERROR', 'STRESS_ERROR')) or 'Guru Meditation' in line or 'SELFTEST_RESULT,FAIL' in line or 'VERIFY_RESULT,FAIL' in line:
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
            if name == 'OPT' and not any(s.startswith('KR,rgb565-reference,') for s in records):
                expected['OPT'] = ('KR,', 24)  # Pinned first optimization image.
            if name in expected:
                prefix, count = expected[name]
                actual = sum(s.startswith(prefix) for s in records)
                if actual != count: raise RuntimeError(f'{name}: expected {count} raw records; received {actual}')
            for line in records:
                cells = line.split(',')
                if cells[0] in RAW_TAGS and len(cells) != 6 + int(cells[5]):
                    raise RuntimeError('Truncated raw sample record')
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
