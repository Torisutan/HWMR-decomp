#!/usr/bin/env python3
"""Compile sources with VC6 and compare every annotated function with the original, byte for byte.

  python tools/match.py                 all of src/
  python tools/match.py src/libgpu.c    one file
  python tools/match.py -d src/x.c      also print a disassembly diff of functions that differ

A function is OK only if every byte is equal AND every relocation resolves to the address the
original uses. A relocation to a symbol without an annotation is a failure, not a pass.
"""
import argparse, collections, concurrent.futures as cf, difflib, hashlib, os, re, shutil, struct, subprocess, sys
import hw


def known_symbols():
    """name -> address, from every annotation in src/ and include/."""
    t, bad = hw.config_symbols(), []
    for p in hw.sources(('src', 'include')):
        for kind, va, name in hw.annotations(p):
            if t.setdefault(name, va) != va:
                bad.append('%s: %08x and %08x' % (name, t[name], va))
    if bad:
        sys.exit('conflicting annotations:\n  ' + '\n  '.join(bad))
    return t


def generated(obj, si):
    """Made by the compiler, so no source line can carry an annotation: exception handlers, their tables, `??_G`, `??_D`,
    virtual tables (`??_7`: every entry must be the function that is annotated with that address)."""
    name, _, sec, _ = obj.syms[si]
    return sec > 0 and (name.startswith(('??_G', '??_D', '??_7')) or obj.sections[sec - 1][0] in ('.text$x', '.xdata$x'))


def check_generated(exe, obj, si, va, table, seen):
    """Problems when the generated symbol si is compared with the exe at va, with everything generated that it refers to."""
    if si in seen:
        return [] if seen[si] == va else ['%s is at %08x and %08x' % (obj.syms[si][0], seen[si], va)]
    seen[si] = va
    name, start, sec, _ = obj.syms[si]
    _, data, relocs = obj.sections[sec - 1]
    end = min((v for n, v, s, c in obj.syms.values() if s == sec and v > start and not name.startswith('??_G')), default=len(data))
    ours, theirs, why = bytearray(data[start:end]), bytearray(exe.read(va, end - start)), []
    for off, sj, typ in relocs:
        if not start <= off < end:
            continue
        o = off - start
        target = struct.unpack_from('<I', theirs, o)[0] - struct.unpack_from('<i', ours, o)[0]
        if typ == 0x14:
            target += va + o + 4
        target &= 0xffffffff
        ours[o:o + 4] = theirs[o:o + 4] = b'\0\0\0\0'
        plain = hw.known_name(obj.syms[sj][0], table)
        if generated(obj, sj):
            why += check_generated(exe, obj, sj, target, table, seen)
        elif plain not in table:
            why.append('%s: %s has no annotation (original uses %08x)' % (name, plain, target))
        elif table[plain] != target:
            why.append('%s: %s is %08x, original uses %08x' % (name, plain, table[plain], target))
    if ours != theirs:
        why.append('%s differs from the original at %08x' % (name, va))
    return why


def check(exe, obj, idx, va, table, literals):
    """List of problems for the function/data symbol idx placed at va; empty = identical."""
    data, relocs, start, end = obj.extent(idx)
    ours, theirs, why = bytearray(data[start:end]), bytearray(exe.read(va, end - start)), []
    if len(ours) == 0:
        return ['empty']
    text = obj.sections[obj.syms[idx][2] - 1][0].startswith('.text')
    known, literals = literals, dict(literals)
    for off, si, typ in relocs:
        if not start <= off < end:
            continue
        o = off - start
        addend, got = struct.unpack_from('<i', ours, o)[0], struct.unpack_from('<I', theirs, o)[0]
        if typ == 0x14:                                   # REL32
            got = (got + va + o + 4) & 0xffffffff
        target = (got - addend) & 0xffffffff
        name, val, sec, cls = obj.syms[si]
        ours[o:o + 4] = theirs[o:o + 4] = b'\0\0\0\0'
        plain = hw.known_name(name, table)
        if name.startswith('__imp_'):
            want = re.sub(r'^_|@\d+$', '', name[6:])
            if exe.imports.get(target) != want:
                why.append('+%x: import %s, original uses %s' % (off, want, exe.imports.get(target)))
        elif plain in table:
            if table[plain] != target:
                why.append('+%x: %s is %08x, original uses %08x' % (off, plain, table[plain], target))
        elif name == '__except_list':                     # absolute: fs:[0]
            if target:
                why.append('+%x: exception list at %08x' % (off, target))
        elif generated(obj, si):
            why += ['+%x: %s' % (off, w) for w in check_generated(exe, obj, si, target, table, {})]
        elif sec > 0 and name == obj.syms[idx][0] or name.startswith('$L'):
            if va + val - start != target:                # jump table / self reference
                why.append('+%x: internal label mismatch' % off)
        elif sec > 0 and (name.startswith(('$SG', '$T', '??_C@', '__real@'))):
            if literals.setdefault(si, target) != target:  # one literal here, two in the original
                why.append('+%x: literal is shared here but not in the original' % off)
            d, _, s, e = obj.extent(si)                   # literal: compare its contents
            d = d[s:e].split(b'\0')[0] + b'\0' if name.startswith(('$SG', '??_C@')) else d[s:e]
            if exe.read(target, len(d)) != d:
                why.append('+%x: literal %r differs from original %r' % (off, d, exe.read(target, len(d))))
        elif re.match(r'_\?\$S\d+@\?', name):              # VC6's flag "this static has got its start value"; it has no name in the source
            if literals.setdefault(si, target) != target:
                why.append('+%x: %s is at %08x and %08x' % (off, name, literals[si], target))
            if target in table.values():
                why.append('+%x: %s would be at %08x, which has another name' % (off, name, target))
            if any(exe.read(target, 1)):
                why.append('+%x: %s at %08x does not start as 0' % (off, name, target))
        else:
            why.append('+%x: %s has no annotation (original uses %08x)' % (off, plain, target))
    if ours != theirs:
        n = sum(a != b for a, b in zip(ours, theirs))
        why.insert(0, '%d of %d bytes differ' % (n, len(ours)))
    else:                                                 # code that differs is shifted: its addresses say nothing about literals
        known.update(literals)
    if ours == theirs and text:
        pad = exe.read(va + len(ours), -(va + len(ours)) % 16)
        if pad.strip(b'\x90'):
            why.append('original continues after our end (+%x)' % len(ours))
    return why


def listing(blob, va):
    try:
        import capstone
    except ImportError:
        return ['(install capstone for a listing)', blob.hex(' ')]
    out = []
    for i in capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32).disasm(blob, va):
        ops = i.op_str if i.mnemonic[0] != 'j' or '[' in i.op_str else ''      # branch targets only add noise
        ops = re.sub(r'0x45[d-e][0-9a-f]{3}', 'const', ops)
        out.append(('%-8s %s' % (i.mnemonic, ops)).rstrip())
    return out


def run(path, cc, table):
    exe, (o, warn) = hw.Exe(), hw.compile_src(path, cc)
    obj, res, diffs, literals = hw.Obj(o), {}, {}, {}
    shutil.rmtree(os.path.dirname(o))
    for kind, va, name in hw.annotations(path):
        idx = [i for i, s in obj.syms.items() if s[2] > 0 and name == (s[0] if name.startswith('?') else hw.base_name(s[0]))]
        if len(idx) != 1:
            res[va] = (kind, name, 0, ['not found in object'] if kind == 'FUNCTION' else [])
            continue                                      # uninitialised globals are COMMON: nothing to compare
        d, _, s, e = obj.extent(idx[0])
        res[va] = (kind, name, e - s, check(exe, obj, idx[0], va, table, literals))
        if res[va][3] and kind == 'FUNCTION':
            ours = bytearray(d[s:e])
            for off, si, typ in obj.extent(idx[0])[1]:    # link our bytes so both listings show real addresses
                if s <= off < e:
                    sym = obj.syms[si]
                    to = table.get(hw.base_name(sym[0]), va + sym[1] - s if sym[0].startswith('$L') else 0x45d000)
                    add = struct.unpack_from('<i', ours, off - s)[0]
                    if typ == 0x14:
                        add -= va + off - s + 4
                    struct.pack_into('<I', ours, off - s, (to + add) & 0xffffffff)
            diffs[va] = (listing(exe.read(va, e - s), va), listing(bytes(ours), va))
    return res, warn, diffs


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('files', nargs='*')
    ap.add_argument('-d', '--diff', action='store_true')
    ap.add_argument('-r', '--regs', action='store_true', help='with -d: ignore which register is used')
    a = ap.parse_args()
    if hashlib.sha1(open(hw.EXE, 'rb').read()).hexdigest() != hw.SHA1:
        sys.exit('orig/HotWheels.exe is not the expected file')
    files = [os.path.abspath(f) for f in a.files] or [f for f in hw.sources() if not f.endswith('.h')]
    table = known_symbols()
    with cf.ThreadPoolExecutor(min(8, os.cpu_count() or 6)) as ex:
        jobs = {(f, c): ex.submit(run, f, c, table) for f in files for c in hw.COMPILERS}
    ok = total = size = 0
    for f in files:
        r = {c: jobs[f, c].result() for c in hw.COMPILERS}
        first = r[next(iter(r))]
        print(os.path.relpath(f, hw.ROOT))
        for w in first[1]:
            print('   ', w)
        for va, (kind, name, n, _) in first[0].items():
            why = {c: r[c][0][va][3] for c in r}
            good = [c for c in why if not why[c]]
            if kind == 'FUNCTION':
                total += 1
                ok += len(good) == len(why)
                size += n if len(good) == len(why) else 0
            if len(good) == len(why) and kind == 'GLOBAL':
                continue
            print('  %08x %-28s %5d  %s' % (va, name, n, 'OK' if len(good) == len(why) else 'ONLY ' + good[0] if good else 'DIFF'))
            for c in why:
                for w in why[c][:6]:
                    print('           %s: %s' % (c, w))
            if a.diff and va in first[2]:
                pair = first[2][va]
                if a.regs:
                    pair = [[re.sub(r'\be?(?:[abcd]x|[sd]i|bp)\b', 'R', l) for l in x] for x in pair]
                print('\n'.join('      ' + l for l in difflib.unified_diff(*pair, 'original', 'ours', lineterm='', n=3)))
    print('%d of %d functions identical (%s), %d bytes' % (ok, total, ' and '.join(hw.COMPILERS), size))
    return ok != total


if __name__ == '__main__':
    sys.exit(main())
