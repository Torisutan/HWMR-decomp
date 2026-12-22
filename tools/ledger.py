#!/usr/bin/env python3
"""Compile everything, compare it with the exe and write the result of every function to config/progress.csv.

tools/render_readme.py makes the progress section of the README from that file; it needs neither the exe nor the compiler."""
import concurrent.futures as cf, csv, glob, os, re
import hw, match, match_asm


def main():
    files = [f for f in hw.sources() if not f.endswith('.h')]
    table = match.known_symbols()
    cc = list(hw.COMPILERS)
    with cf.ThreadPoolExecutor(6) as ex:
        jobs = [(f, [ex.submit(match.run, f, c, table) for c in cc]) for f in files]
    rows = []
    for f, js in jobs:
        res = [j.result()[0] for j in js]
        for va, (kind, name, size, _) in res[0].items():
            if kind == 'FUNCTION':
                rows.append((va, name, os.path.relpath(f, hw.ROOT).replace('\\', '/'), size, int(not any(r[va][3] for r in res))))
    for f in glob.glob(os.path.join(hw.ROOT, 'src', '*.asm')):
        notes = [(int(a, 16), n) for a, n in re.findall(r'^; FUNCTION: HOTWHEELS (0x[0-9a-f]+)\s+public _(\w+)', open(f).read(), re.M)]
        obj = hw.Obj(match_asm.assemble(f))
        end = notes[0][0] + len(next(s[1] for s in obj.sections if s[0] == '.text'))
        ok = int(match_asm.check(f))
        for (va, name), to in zip(notes, [a for a, _ in notes[1:]] + [end]):
            rows.append((va, name, os.path.relpath(f, hw.ROOT).replace('\\', '/'), to - va, ok))
    with open(os.path.join(hw.ROOT, 'config', 'progress.csv'), 'w', newline='\n') as out:
        w = csv.writer(out, lineterminator='\n')
        w.writerow(('address', 'name', 'file', 'bytes', 'identical'))
        w.writerows(('%08x' % r[0],) + r[1:] for r in sorted(rows))
    print('config/progress.csv: %d functions, %d identical' % (len(rows), sum(r[4] for r in rows)))


if __name__ == '__main__':
    main()
