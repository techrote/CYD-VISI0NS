"""Check the consolidated documentation's local links without network or serial IO."""
import argparse,json,re,sys
from pathlib import Path
from urllib.parse import unquote,urlsplit
ROOT=Path(__file__).resolve().parents[1]
FILES=[ROOT/'README.md',*(ROOT/'docs').glob('*.md'),ROOT/'experiments/alternatives/README.md',*(ROOT/'docs/fx-atlas').rglob('*.md')]
# Historical Foundation design pages link generated evaluator outputs which are
# intentionally built separately. Check the new navigation and atlas surfaces.
NEW={'BUILD-AND-RUN.md','CURRENT-STATE.md','PERFORMANCE.md','MERGEDOWN-001.md','INTEGRATION-VALIDATION-001.md'}
FILES=[p for p in FILES if p.name=='README.md' or p.name in NEW or 'fx-atlas' in p.parts]
errors=[];checked=0
for file in FILES:
 text=file.read_text(encoding='utf-8')
 text=re.sub(r'```.*?```','',text,flags=re.S)
 for match in re.finditer(r'!?\[[^\]]*\]\(([^)]+)\)',text):
  target=match.group(1).strip().strip('<>')
  if not target or target.startswith(('#','https:','http:','mailto:','codex:')):continue
  target=unquote(urlsplit(target).path)
  resolved=(file.parent/target).resolve()
  checked+=1
  if not resolved.exists():errors.append(dict(file=file.relative_to(ROOT).as_posix(),link=target))
result=dict(result='FAIL' if errors else 'PASS',files=len(FILES),local_links=checked,errors=errors)
print(json.dumps(result,indent=2))
sys.exit(bool(errors))
