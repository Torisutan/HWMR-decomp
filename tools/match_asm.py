#!/usr/bin/env python3
"""Assemble src/*.asm with the ml.exe of VC6 SP3 and compare the whole code of each module with the exe, byte for byte.

The module starts at the address of its first FUNCTION line; the others are checked against their symbols."""
import glob, os, re, shutil, struct, subprocess, sys, tempfile
import hw


def assemble(src):
    out = os.path.join(tempfile.mkdtemp(prefix='hw_'), 'o.obj')
    r = subprocess.run([os.path.join(hw.COMPILERS['sp3'], 'Bin', 'ml.exe'), '/nologo', '/c', '/coff', '/Fo' + out, src],
                       capture_output=True, text=True)
    if r.returncode:
        sys.exit(r.stdout + r.stderr)
    return out


def check(src):
    notes = [(int(a, 16), n) for a, n in re.findall(r'^; FUNCTION: HOTWHEELS (0x[0-9a-f]+)\s+public _(\w+)', open(src).read(), re.M)]
    out = assemble(src)
    obj = hw.Obj(out)
    shutil.rmtree(os.path.dirname(out))
    start, bad, to = notes[0][0], [], {}
    k = next(i for i, s in enumerate(obj.sections) if s[0] == '.text')
    code, orig = bytearray(obj.sections[k][1]), None
    orig = hw.Exe().read(start, len(code))
    for off, si, typ in obj.sections[k][2]:                     # every variable must have one address throughout
        name, val, _, _ = obj.syms[si]
        add = struct.unpack_from('<I', code, off)[0]
        to.setdefault((name, val + add), set()).add(struct.unpack_from('<I', orig, off)[0])
        code[off:off + 4] = orig[off:off + 4]
    bad += ['%s has the addresses %s' % (n, [hex(x) for x in a]) for n, a in to.items() if len(a) > 1]
    at = {n: v for n, v, sec, c in obj.syms.values() if sec == k + 1}
    bad += ['%s is not at 0x%08x' % (n, a) for a, n in notes if at.get('_' + n) != a - start]
    diff = [i for i in range(len(code)) if code[i] != orig[i]]
    if diff:
        bad.append('%d of %d bytes differ, first at 0x%08x' % (len(diff), len(code), start + diff[0]))
    print('%s: %d functions, %d bytes, %s' % (os.path.basename(src), len(notes), len(code), 'OK' if not bad else 'DIFF'))
    for b in bad:
        print('   ', b)
    for (n, v), a in to.items():
        print('    %s+%d at 0x%08x' % (n, v, min(a)))
    return not bad


if __name__ == '__main__':
    sys.exit(not all([check(f) for f in glob.glob(os.path.join(hw.ROOT, 'src', '*.asm'))]))
