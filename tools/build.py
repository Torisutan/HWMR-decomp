#!/usr/bin/env python3
"""Compile and assemble all of src/ and link build/HotWheels.exe, with the tools and libraries of VC6 SP3 and the DirectX 7 SDK.

That it links says nothing about matching: tools/match.py and tools/match_asm.py do."""
import concurrent.futures as cf, glob, os, re, shutil, subprocess, sys
import hw, match_asm

OUT = os.path.join(hw.ROOT, 'build')
# libc.lib of SP3 has build 8168, like the C runtime in the original's Rich header
LIB = [os.path.join(hw.ROOT, 'tools', 'dx7sdk', 'lib'), os.path.join(hw.ROOT, 'tools', 'msvc600_sp3', 'VC98', 'Lib')]
LIBS = ['kernel32.lib', 'user32.lib', 'gdi32.lib', 'winmm.lib', 'advapi32.lib', 'ole32.lib',
        'ddraw.lib', 'dinput.lib', 'dsound.lib', 'dxguid.lib']


def one(src):
    try:
        o = match_asm.assemble(src) if src.endswith('.asm') else hw.compile_src(src, 'sp3')[0]
    except SystemExit as e:
        return src, None, str(e)
    to = os.path.join(OUT, os.path.basename(src).replace('.', '_') + '.obj')
    shutil.move(o, to)
    os.rmdir(os.path.dirname(o))
    return src, to, ''


def main():
    os.makedirs(OUT, exist_ok=True)
    src = [f for e in ('c', 'cpp', 'asm') for f in glob.glob(os.path.join(hw.ROOT, 'src', '*.' + e))]
    with cf.ThreadPoolExecutor(6) as ex:
        res = list(ex.map(one, src))
    bad = [e for _, o, e in res if not o]
    if bad:
        sys.exit('\n'.join(bad))
    # the order of the code in the original: by the first address in each file
    first = lambda f: min([int(a, 16) for a in re.findall(r'FUNCTION: HOTWHEELS (0x[0-9a-f]+)', open(f, encoding='latin1').read())] or [1 << 32])
    objs = [o for _, o in sorted((first(f), o) for f, o, _ in res)]
    b = os.path.join(hw.COMPILERS['sp3'], 'Bin')
    env = dict(os.environ, LIB=';'.join(LIB), PATH=b + ';' + os.path.join(hw.VC, 'msvc600_sp6-master', 'Common', 'MSDev98', 'Bin') + ';' + os.environ['PATH'])
    r = subprocess.run([os.path.join(b, 'LINK.EXE'), '/nologo', '/subsystem:windows', '/machine:ix86', '/incremental:no',
                        '/map:HotWheels.map', '/out:HotWheels.exe', *map(os.path.basename, objs), *LIBS], env=env, capture_output=True, text=True, cwd=OUT)
    print(r.stdout + r.stderr, end='')
    if r.returncode:
        sys.exit(r.returncode)
    print('%s: %d bytes from %d files' % (os.path.join(OUT, 'HotWheels.exe'), os.path.getsize(os.path.join(OUT, 'HotWheels.exe')), len(src)))


if __name__ == '__main__':
    main()
