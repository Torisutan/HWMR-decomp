#!/usr/bin/env python3
"""Compare the variables of the built objects (tools/build.py) with the exe: starting values, and variables that lie inside others.

match.py compares addresses only, so it does not see that two names stand for one variable or that a table has wrong values."""
import collections, glob, os, re, struct, sys
import hw

DIR = os.path.join(hw.ROOT, 'build')


def plain(s):
    m = re.match(r'\?(\w+)@', s)
    return m[1] if m else re.sub(r'\$S\d+$', '', s).lstrip('_')


def variables(path):
    """name -> (size, bytes or None, offsets of pointers) for one object file; sizes include padding"""
    d = open(path, 'rb').read()
    ns = struct.unpack_from('<H', d, 2)[0]
    sp, n = struct.unpack_from('<II', d, 8)
    st = sp + 18 * n
    secs = []
    for i in range(ns):
        o = 20 + 40 * i
        size, raw, rel = struct.unpack_from('<III', d, o + 16)
        nrel = struct.unpack_from('<H', d, o + 32)[0]
        secs.append((d[o:o + 8].rstrip(b'\0'), size, d[raw:raw + size] if raw else None,
                     [struct.unpack_from('<I', d, rel + 10 * k)[0] for k in range(nrel)]))
    out, by, i = {}, collections.defaultdict(list), 0
    while i < n:
        q = d[sp + 18 * i:sp + 18 * i + 18]
        v, sec, _, cl, aux = struct.unpack_from('<IhHBB', q, 8)
        nm = q[:8].rstrip(b'\0') if q[:4] != b'\0\0\0\0' else d[st + struct.unpack_from('<I', q, 4)[0]:].split(b'\0', 1)[0]
        nm = nm.decode('latin1')
        if sec == 0 and v and cl == 2:
            out[plain(nm)] = (v, None, [])
        elif sec > 0 and secs[sec - 1][0] in (b'.bss', b'.data') and not aux:
            by[sec].append((v, nm))
        i += 1 + aux
    for sec, syms in by.items():
        _, size, raw, rel = secs[sec - 1]
        syms.sort()
        ends = [v for v, _ in syms[1:]] + [size]
        for (v, nm), e in zip(syms, ends):
            out[plain(nm)] = (e - v, raw[v:e] if raw else None, [r - v for r in rel if v <= r < e])
    return out


def main():
    exe = hw.Exe()
    known = {}
    for f in hw.sources():
        for kind, a, name in hw.annotations(f):
            if kind == 'GLOBAL':
                known.setdefault(a, (os.path.basename(f), name.split('::')[-1]))
    objs = {os.path.basename(p): variables(p) for p in glob.glob(os.path.join(DIR, '*.obj'))}
    if not objs:
        sys.exit('no objects: run tools/build.py first')
    addrs, bad, unknown, same = sorted(known), 0, [], 0
    for i, a in enumerate(addrs):
        f, name = known[a]
        v = objs.get(f.replace('.', '_') + '.obj', {}).get(name)
        if not v:
            unknown.append(name)
            continue
        size, raw, ptrs = v
        gap = (addrs[i + 1] if i + 1 < len(addrs) else a + size) - a
        if size > gap + 8 or size > gap and size % 8 and size > 8:
            print('%08x %s (%s): %d bytes, but %s follows after %d' % (a, name, f, size, known[addrs[i + 1]][1], gap))
            bad += 1
        k = min(size, gap)
        mine = bytearray(raw[:k] if raw else bytes(k))
        try:
            orig = bytearray(exe.read(a, k))
        except Exception:
            orig = bytearray(k)
        orig += bytes(k - len(orig))
        for p in ptrs:
            for b in range(p, min(p + 4, k)):
                mine[b] = orig[b] = 0
        if mine != orig:
            p = next(j for j in range(k) if mine[j] != orig[j])
            print('%08x %s (%s): byte %d of %d is %02x, original %02x' % (a, name, f, p, k, mine[p], orig[p]))
            bad += 1
        else:
            same += 1
    print('%d variables equal, %d findings, %d without a known size: %s' % (same, bad, len(unknown), ' '.join(sorted(set(unknown))[:12])))
    return bad > 0


if __name__ == '__main__':
    sys.exit(main())
