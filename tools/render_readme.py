#!/usr/bin/env python3
"""Render the "Progress" section of README.md from config/progress.csv (made by tools/ledger.py) and config/functions.csv.

  python tools/render_readme.py           write README.md
  python tools/render_readme.py --check   exit 1 if README.md is out of date
"""
import csv, os, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BEGIN, END = '<!-- STATUS:BEGIN -->', '<!-- STATUS:END -->'


def rows(name):
    with open(os.path.join(ROOT, 'config', name), encoding='utf-8', newline='') as f:
        return list(csv.DictReader(f))


def pct(a, b):
    return '%.1f %%' % (100.0 * a / b) if b else '-'


def bar(a, b, width=30):
    n = int(a * width / b) if b else 0
    return '`' + '#' * n + '.' * (width - n) + '`'


def status():
    done = rows('progress.csv')
    n, size = len(done), sum(int(r['bytes']) for r in done)
    same = [r for r in done if r['identical'] == '1']
    sn, ss = len(same), sum(int(r['bytes']) for r in same)
    known = {r['address'].lower() for r in done}
    left = sum(r['address'].lower() not in known for r in rows('functions.csv'))
    out = [BEGIN, '## Progress', '', '*Generated from `config/progress.csv` by `tools/render_readme.py`.*', '',
           'Byte-identical: **%s** of the written code bytes %s  ' % (pct(ss, size), bar(ss, size)),
           'Byte-identical: **%s** of the written functions %s' % (pct(sn, n), bar(sn, n)), '',
           '| Stage | Functions | Code bytes |', '|---|---:|---:|',
           '| Byte-identical with the original | %s (%s) | %s (%s) |' % (f'{sn:,}', pct(sn, n), f'{ss:,}', pct(ss, size)),
           '| Written, not yet byte-identical | %s | %s |' % (f'{n - sn:,}', f'{size - ss:,}'),
           '| **Written in total** | **%s** | **%s** |' % (f'{n:,}', f'{size:,}'), '',
           'Not written: %d entries of `config/functions.csv` that are no functions of the game: empty or constant functions' % left,
           'without a caller, code that the compiler makes by itself (start-up functions, destructors), import thunks and a jump table.', '',
           '<details><summary>Per source file</summary>', '',
           '| Source file | Functions byte-identical | Bytes byte-identical |', '|---|---:|---:|']
    files = {}
    for r in done:
        f = files.setdefault(r['file'], [0, 0, 0, 0])
        b, ok = int(r['bytes']), r['identical'] == '1'
        f[0] += ok; f[1] += 1; f[2] += b * ok; f[3] += b
    out += ['| `%s` | %d/%d | %s |' % (f, a, b, pct(c, d)) for f, (a, b, c, d) in sorted(files.items())]
    return '\n'.join(out + ['', '</details>', END])


def main():
    path = os.path.join(ROOT, 'README.md')
    old = open(path, encoding='utf-8', newline='').read().replace('\r\n', '\n')
    new = old[:old.index(BEGIN)] + status() + old[old.index(END) + len(END):]
    if '--check' in sys.argv:
        sys.exit(new != old and 'README.md is out of date')
    open(path, 'w', encoding='utf-8', newline='\n').write(new)


if __name__ == '__main__':
    main()
