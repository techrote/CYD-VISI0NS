"""Derive pooled nearest-rank statistics from captured raw samples."""
import argparse
import csv
from collections import defaultdict
import math
from pathlib import Path

p = argparse.ArgumentParser()
p.add_argument('capture', type=Path)
a = p.parse_args()
groups = defaultdict(list)
with (a.capture / 'serial-rx.bin').open(encoding='utf-8', errors='replace') as f:
    for line in f:
        row = line.strip().split(',')
        if row[0] not in {'KR', 'LCR', 'PRAW', 'FR', 'FRC', 'FRW', 'FRI', 'FRB', 'COR', 'SCR', 'CKR', 'CBR', 'CFR', 'CFC', 'CFW', 'CFI', 'MKR', 'MGR', 'MFR', 'MFC', 'MFU', 'MFW', 'MFI'}: continue
        n = int(row[5])
        values = list(map(int, row[6:]))
        if len(values) != n: raise ValueError('Truncated sample record')
        # Third metadata cell is repetition for scene/core records, not size.
        key = tuple(row[:3]) if row[0] in {'FR', 'FRC', 'FRW', 'FRI', 'FRB'} else tuple(row[:2]) if row[0] == 'COR' else tuple(row[:4])
        groups[key].extend(values)
with (a.capture / 'summary.csv').open('w', newline='') as f:
    out = csv.writer(f)
    out.writerow(['scope', 'n', 'min_us', 'median_us', 'p95_us', 'p99_us_if_n_ge_100', 'max_us', 'mean_us'])
    for key, values in sorted(groups.items()):
        values.sort(); n = len(values)
        rank = lambda q: values[max(0, math.ceil(n * q) - 1)]
        out.writerow(['|'.join(key), n, values[0], rank(.5), rank(.95), rank(.99) if n >= 100 else '', values[-1], sum(values)/n])
print(a.capture / 'summary.csv')
