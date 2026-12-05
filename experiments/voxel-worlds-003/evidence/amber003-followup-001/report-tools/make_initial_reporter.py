"""One-shot derivation of frozen report verification/repeat helpers; no UART."""
from pathlib import Path
import hashlib
import json

HERE=Path(__file__).resolve().parent
ORIGINAL=HERE.parents[1]/'amber003-physical-001/report-tools/report.py'
source=ORIGINAL.read_text(encoding='utf-8')
prefix=source[:source.index('\ndef repeat_pairs(')]
prefix=prefix.replace('import amber_rig as rig','import followup_rig as rig')
prefix=prefix.replace("LABELS = dict(zip(rig.VARIANTS, ('Cache', 'Cache + math', 'Cache + math + worker')))",
    "LABELS={'cache-to-math':'Cache → math (compute0 → 0)','worker-compute':'Worker compute0 → 1'}")
with (HERE/'report.py').open('x',encoding='utf-8',newline='\n') as stream:stream.write(prefix)
with (HERE/'source-lineage.json').open('x',encoding='utf-8',newline='\n') as stream:
    json.dump({'original_reporter':str(ORIGINAL),'original_sha256':hashlib.sha256(ORIGINAL.read_bytes()).hexdigest(),
               'derivation':'Verification, input binding, complete repeat rows and CSV helper copied unchanged except module/labels; follow-up grouping/plots/prose added separately.'},stream,indent=2);stream.write('\n')
print('Derived new reporter verification/repeat helpers; initial reporter untouched')
