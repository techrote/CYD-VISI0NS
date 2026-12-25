"""Print physical tables from completed, audited captures only."""
from pathlib import Path
import json, hashlib
import analyze

HERE = Path(__file__).resolve().parent

def verified(folder):
    a = json.loads((folder/'analysis.json').read_text())
    h = json.loads((folder/'host-oracle-audit.json').read_text())
    if a['outcome'] != 'TIMING_EVIDENCE_VALID' or h['outcome'] != 'HOST_TARGET_SOFTWARE_HASHES_MATCH':
        raise ValueError('completed timing and native-oracle audits required')
    for name, field in [('results.json','results_sha256'),('uart.jsonl','uart_sha256')]:
        if hashlib.sha256((folder/name).read_bytes()).hexdigest() != a[field]:
            raise ValueError('stale raw audit: '+name)
    if h['results_sha256'] != a['results_sha256']:
        raise ValueError('raw and oracle audits disagree')
    return a, json.loads((folder/'results.json').read_text())

def primary():
    a, data = verified(HERE/'qualification-001')
    print('| Scene | Frames | Median FPS | Average FPS | Peak FPS | Worst ms | Update ms | Present ms |')
    print('|---|---:|---:|---:|---:|---:|---:|---:|')
    for scene in ('stormglass-v2l','stormglass-v2m','stormglass-v2n'):
        r = analyze.summarize([s for c in data['cohorts'] if c['case']['scene']==scene for s in c['samples']])
        print(f"| {scene} | {r['samples']} | {r['median_fps']:.2f} | {r['average_fps']:.2f} | {r['peak_fps']:.2f} | {r['interval_max_us']/1000:.3f} | {r['sim_us_p50']/1000:.3f} | {r['present_us_p50']/1000:.3f} |")

if __name__ == '__main__': primary()
