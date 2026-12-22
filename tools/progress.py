#!/usr/bin/env python3
"""Written functions versus config/functions.csv. Says nothing about matching: tools/match.py does."""
import csv, os
import hw

rows = {int(r['address'], 16): int(r['extent']) for r in csv.DictReader(open(os.path.join(hw.ROOT, 'config', 'functions.csv')))}
done, extra = {}, []
for p in hw.sources():
    for kind, va, name in hw.annotations(p):
        if kind == 'FUNCTION':
            (done.__setitem__(va, name) if va in rows else extra.append('%08x %s' % (va, name)))
b = sum(rows[a] for a in done)
print('%d of ~%d functions written, %d of %d bytes (%.2f %%)' % (len(done), len(rows), b, sum(rows.values()), 100 * b / sum(rows.values())))
for e in extra:
    print('not in functions.csv:', e)
