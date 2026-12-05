"""Recover previous reporter bytes only when their already-recorded SHA matches."""
import hashlib
import json
from pathlib import Path
HERE=Path(__file__).resolve().parent;PARENT=HERE.parent
def sha(text):return hashlib.sha256(text.encode()).hexdigest()
def expected(path):
 data=json.loads(path.read_text());files=data.get('helper_files',data.get('files',[]))
 return next(r for r in files if Path(r['path']).name=='report.py')
def retain(name,text,binding):
 record=expected(binding);assert sha(text)==record['sha256'],(name,len(text.encode()),sha(text),record)
 destination=HERE/name;assert not destination.exists();destination.write_bytes(text.encode())
 return dict(snapshot=name,bytes=len(text.encode()),sha256=sha(text),bound_by=str(binding),comparison='EXACT recorded prior SHA; reversed known isolated edits, not guessed output')
def main():
 src=(PARENT/'report.py').read_text(encoding='utf-8');start=src.index('    handles,labels=axes[0].get_legend_handles_labels()');end=src.index('    figure.suptitle',start)
 old_plot="    axes[0].legend(loc='best',ncol=min(3,len(stages)));axes[-1].set_xticks(range(len(rig.PHASES)),rig.PHASES,rotation=25,ha='right')\n"
 second=src[:start]+old_plot+src[end:]
 second=second.replace('top=.85,bottom=.205,hspace=.20','top=.91,bottom=.205,hspace=.18')
 receipts=[retain('report-002.py',second,PARENT/'report-002/manifest.json')]
 first=second
 line=next(s for s in first.splitlines() if "'Every phase table below preserves" in s)
 prefix=line[:line.index(' The minimum-free API')]
 old_tail=" Lifetime minimum is a cumulative historical value across earlier work since boot; it is not a simultaneous phase-specific peak, and must not be combined with largest-block or stack snapshots to invent one.',"
 first=first.replace(line,prefix+old_tail)
 first=first.replace("('Phase','Free B','Largest B','Regional low sum B'","('Phase','Free B','Largest B','Lifetime min B'")
 first=first.replace("('Probe','Idle gap s','Free B','Largest B','Regional low sum B'","('Probe','Idle gap s','Free B','Largest B','Min B'")
 first=first.replace("Path(__file__).resolve(),HERE/'SDK-MINIMUM-SCOPE.md',RIG/","Path(__file__).resolve(),RIG/")
 receipts.append(retain('report-001.py',first,PARENT/'report-001/manifest.json'))
 preparation=first
 begin=preparation.index("        '## Configured baseline versus first phase',")
 end=preparation.index("        '## Phase memory']",begin)
 preparation=preparation[:begin]+preparation[end:]
 preparation=preparation.replace(" Lifetime minimum is a cumulative historical value across earlier work since boot; it is not a simultaneous phase-specific peak, and must not be combined with largest-block or stack snapshots to invent one.","")
 preparation=preparation.replace(",('live_loan','released','engine-started')",'')
 preparation=preparation.replace("'Live loan free Δ B',",'').replace("'live_loan_free_internal8_delta',",'')
 receipts.append(retain('preparation-001-report.py',preparation,PARENT/'preparation-receipt-001.json'))
 (HERE/'reconstruction-001.json').write_text(json.dumps(dict(scope='Supplementary old-helper archival; frozen manifests unchanged',snapshots=receipts),indent=2)+'\n')
 print(json.dumps(receipts,indent=2))
if __name__=='__main__':main()
