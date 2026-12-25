"""Check current checkpoint links, pinned evidence and unchanged firmware input tree."""
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
from urllib.parse import unquote, urlsplit

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
sys.path.insert(0, str(ROOT/'tools'))
from source_tree_fingerprint import source_tree_sha256, source_tree_dirty


def main():
    checkpoint = json.loads((HERE/'checkpoint.json').read_text(encoding='utf-8'))
    errors = []
    for name, expected in checkpoint['inputs'].items():
        path = ROOT/name
        actual = path.read_bytes()
        if len(actual) != expected['bytes'] or hashlib.sha256(actual).hexdigest() != expected['sha256']:
            errors.append(dict(input_changed=name))
    files = [ROOT/'README.md', ROOT/'docs/CURRENT-STATE.md', ROOT/'docs/PERFORMANCE.md',
             ROOT/'experiments/voxel-worlds-003/serial-ota-prototype/LUNA-HANDOVER.md',
             HERE/'README.md', HERE/'REVIEW-NOTES-001.md',
             HERE.parent/'pr-scenes-028-036-physical001/README.md',
             HERE.parent/'pr-scenes-028-036-physical001/report-baseline001/README.md',
             HERE.parent/'pr-scenes-028-036-physical001/report-baseline001/report-002/REPORT.md',
             HERE.parent/'pr-scenes-batch-integration001/README.md',
             HERE.parent/'pr-scenes-batch-comparison001/README.md',
             HERE.parent/'pr-scenes-batch-comparison001/PHYSICAL-RESULTS-001.md',
             ROOT/'experiments/voxel-worlds-003/research/pr-scenes-028-036/README.md',
             ROOT/'experiments/voxel-worlds-003/research/pr-scenes-028-036/batch-readiness-review001/REVIEW.md',
             ROOT/'experiments/voxel-worlds-003/research/pr-scenes-028-036/batch-readiness-review001/PREPARATION-NEGATIVES-001.md']
    files += list((ROOT/'docs/voxel-techniques').glob('*.md'))
    links = 0
    for path in files:
        text = re.sub(r'```.*?```', '', path.read_text(encoding='utf-8'), flags=re.S)
        for match in re.finditer(r'!?\[[^\]]*\]\(([^)]+)\)', text):
            target = match.group(1).strip().strip('<>')
            if not target or target.startswith(('#','https:','http:','mailto:','codex:')):
                continue
            links += 1
            resolved = (path.parent/unquote(urlsplit(target).path)).resolve()
            if not resolved.exists():
                errors.append(dict(file=path.relative_to(ROOT).as_posix(), missing=target))
    tree = source_tree_sha256(ROOT)
    if tree != 'ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b' or source_tree_dirty(ROOT):
        errors.append(dict(firmware_input_mismatch=tree))
    json.loads((ROOT/'docs/voxel-techniques/index.json').read_text(encoding='utf-8'))
    result = dict(outcome='FAIL' if errors else 'PASS', current_pages=len(files), local_links=links,
                  checkpoint_inputs_checked=len(checkpoint['inputs']), firmware_tree=tree,
                  historical_reports_not_written_by_this_checker=True, errors=errors)
    output = HERE/'record-check-001.json'
    assert not output.exists()
    output.write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8',newline='\n')
    print(json.dumps(result,indent=2))
    if errors:
        raise SystemExit(1)


if __name__ == '__main__':
    main()
