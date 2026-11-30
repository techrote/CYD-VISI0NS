"""Validate and summarize OILSLICK capture cohorts."""
import argparse,json,statistics
from pathlib import Path
from capture import validate_oil_records,raw_record
p=argparse.ArgumentParser();p.add_argument('capture',type=Path);p.add_argument('output',type=Path);a=p.parse_args()
lines=a.capture.joinpath('serial-rx.bin').read_bytes().decode('utf-8','replace').splitlines()
validate_oil_records('OILFRAMES',lines)
groups={}
for line in lines:
 r=raw_record(line)
 if r and r[0] in {'OFR','OFB','OFM','OFA','OFW'}:
  tag,key,values=r;groups.setdefault((tag,)+key,[]).extend(values)
rows=[]
for key,v in sorted(groups.items()):
 s=sorted(v);rows.append({'tag':key[0],'key':key[1:],'n':len(v),'median_us':statistics.median(v),'p95_us':s[(len(s)*95+99)//100-1],'max_us':max(v)})
a.output.mkdir(parents=True,exist_ok=True);a.output.joinpath('summary.json').write_text(json.dumps(rows,indent=2)+'\n')
print(a.output/'summary.json')
