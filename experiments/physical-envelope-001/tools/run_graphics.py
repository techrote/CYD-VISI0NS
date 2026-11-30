"""Run finite, fresh-boot graphics cohorts on the bound COM28 only. Never flashes."""
import argparse
from pathlib import Path
import subprocess
import sys

ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--profile',choices=['O2','O3'],default='O3')
p.add_argument('--firmware',type=Path)
p.add_argument('--mode',type=int,choices=[2,3,5],default=3)
p.add_argument('--rows',type=int,choices=[4,8,16],default=8)
p.add_argument('--repetitions',type=int,choices=range(1,11),default=3)
p.add_argument('--prefix',required=True)
p.add_argument('--family',choices=['composite','masks','both'],default='both')
a=p.parse_args()
image=a.firmware or ROOT/'.pio/build'/('cyd-lab-'+a.profile.lower())/'firmware.bin'
if not a.prefix or any(c not in 'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_' for c in a.prefix):
    raise SystemExit('Prefix must contain only letters, digits, hyphen and underscore')
for trial in range(a.repetitions):
    output=ROOT/'evidence'/f'{a.prefix}-{a.profile.lower()}-m{a.mode}-rows{a.rows}-r{trial}'
    commands=['REBOOT',f'MODE {a.mode}',f'ROWS {a.rows}','ID','SELFTEST','VERIFY']
    if a.family in {'composite','both'}: commands+=['COMPCHECK']
    if a.family in {'masks','both'}: commands+=['MASKCHECK']
    commands+=['MEM']
    if a.family in {'composite','both'}: commands+=['COMPBLEND','COMPKERNELS','COMPOSITE']
    if a.family in {'masks','both'}: commands+=['MASKKERNELS','MASKFRAMES']
    if a.family in {'composite','both'}: commands+=['COMPCHECK']
    if a.family in {'masks','both'}: commands+=['MASKCHECK']
    commands+=['SELFTEST','MEM']
    subprocess.run([sys.executable,str(ROOT/'tools/capture.py'),'--profile',a.profile,'--firmware',str(image),
                    '--output',str(output),'--timeout','1200','--commands',*commands],cwd=ROOT,check=True)
    subprocess.run([sys.executable,str(ROOT/'tools/analyze.py'),str(output)],cwd=ROOT,check=True)
    print('Qualified graphics cohort:',output.name,flush=True)
