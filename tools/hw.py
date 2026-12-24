"""Shared pieces: exe image, COFF object reader, compiler driver, source annotations."""
import csv, os, re, struct, subprocess, sys, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.join(ROOT, 'orig', 'HotWheels.exe')
SHA1 = 'fde8ccf6299e73d524ae7ab0d7c05536d2a703ad'
# Game code; everything from GAME_END on is the statically linked VC6 RTM C runtime.
GAME_START, GAME_END = 0x401000, 0x452010
VC = os.environ.get('HW_VC6', os.path.join(ROOT, 'tools'))
# The original was built with VC6 SP3 (8447). These two builds bracket it.
COMPILERS = {'rtm': os.path.join(VC, 'msvc600-master', 'VC98'),
             'sp5': os.path.join(VC, 'msvc600_sp5-master', 'VC98')}
# With SP3 itself present, it alone decides.
for _r in ('tools/msvc6.3',):
    for _d, _, _f in os.walk(os.path.join(ROOT, _r)):
        if os.path.basename(_d).lower() == 'bin' and {'cl.exe', 'c2.dll'} <= {f.lower() for f in _f}:
            _b = open(os.path.join(_d, next(f for f in _f if f.lower() == 'c2.dll')), 'rb').read()
            if '12.00.8447'.encode('utf-16le') in _b or '12, 0, 8447'.encode('utf-16le') in _b:
                COMPILERS = {'sp3': os.path.dirname(_d)}
            else:
                print('ignored %s: c2.dll is not build 8447' % _d, file=sys.stderr)
# The game calls DirectInputCreate with version 0x0700, the default of the DirectX 7 SDK.
DX7 = os.path.join(ROOT, 'tools', 'dx7sdk', 'include')
MSDEV = os.path.join(VC, 'msvc600_sp6-master', 'Common', 'MSDev98', 'Bin')
FLAGS = ['/nologo', '/c', '/W3', '/Ox', '/Ob2', '/ML']
# Only files where the exe itself has exception frames (`mov fs:[0], esp`) in functions that `new` a class. The addresses are the evidence.
EXTRA_FLAGS = {'d3d.cpp': ['/GX'],       # 0x00444d0e, 0x0044552e
               'ddraw.cpp': ['/GX'],     # 0x00446f4e
               'menulist.cpp': ['/GX'],  # 0x004267ce
               'records.cpp': ['/GX'],   # 0x0044424e, 0x0044433e
               'screenshot.cpp': ['/GX'],    # 0x0044bb7e
               'shards.cpp': ['/GX'],    # 0x0044c17e
               'trails.cpp': ['/GX']}    # 0x0044d9ee


def win(path):
    """A path as the Microsoft tools want it. Under Wine a leading / would be taken for an option."""
    return path if os.name == 'nt' else 'Z:' + os.path.abspath(path).replace('/', '\\')


def tool(exe, args, cwd=ROOT, path=(), **env):
    """Run a Microsoft tool: directly on Windows, elsewhere through Wine (own prefix, HW_WINEPREFIX overrides it).
    path: folders for its DLLs; env: more variables, a list of folders is joined with ';'."""
    env = {k: ';'.join(map(win, v)) if isinstance(v, list) else v for k, v in env.items()}
    if os.name == 'nt':
        cmd, env = [exe, *args], dict(os.environ, PATH=';'.join([*path, os.environ['PATH']]), **env)
    else:
        prefix = os.environ.get('HW_WINEPREFIX', os.path.expanduser('~/.cache/hotwheels-wine'))
        os.makedirs(prefix, exist_ok=True)
        cmd, env = ['wine', exe, *args], dict(os.environ, WINEPREFIX=prefix, WINEDEBUG='-all', WINEDLLOVERRIDES='mscoree,mshtml=',
                                             WINEPATH=';'.join(map(win, path)), **env)
    # into a file, not a pipe: Wine's services inherit a pipe and hold it open long after the tool has ended
    with tempfile.TemporaryFile('w+', errors='replace') as f:
        r = subprocess.run(cmd, env=env, stdin=subprocess.DEVNULL, stdout=f, stderr=subprocess.STDOUT, cwd=cwd)
        f.seek(0)
        r.stdout, r.stderr = f.read(), ''
    return r


class Exe:
    def __init__(self):
        self.d = d = open(EXE, 'rb').read()
        pe = struct.unpack_from('<I', d, 0x3c)[0]
        n, opt = struct.unpack_from('<H', d, pe + 6)[0], struct.unpack_from('<H', d, pe + 20)[0]
        self.base = struct.unpack_from('<I', d, pe + 52)[0]
        self.secs = [struct.unpack_from('<IIII', d, pe + 24 + opt + 40 * i + 8) for i in range(n)]
        self.imports = {}
        p = self._off(struct.unpack_from('<I', d, pe + 24 + 104)[0])
        while True:
            names, _, _, dll, iat = struct.unpack_from('<5I', d, p)
            if not dll:
                break
            q, i = self._off(names or iat), 0
            while True:
                v = struct.unpack_from('<I', d, q + 4 * i)[0]
                if not v:
                    break
                if not v >> 31:
                    o = self._off(v) + 2
                    self.imports[self.base + iat + 4 * i] = d[o:d.index(b'\0', o)].decode()
                i += 1
            p += 20

    def _off(self, rva):
        for vs, va, rs, rp in self.secs:
            if va <= rva < va + max(vs, rs):
                return rp + rva - va if rva - va < rs else None
        return None

    def read(self, va, n):
        """Bytes at va; memory past a section's file data reads as zero (.bss)."""
        o = self._off(va - self.base)
        if o is None:
            return b'\0' * n
        end = min(rp + rs for vs, a, rs, rp in self.secs if rp <= o < rp + rs)
        return self.d[o:min(o + n, end)].ljust(n, b'\0')


class Obj:
    def __init__(self, path):
        o = open(path, 'rb').read()
        _, ns, _, sp, nsy = struct.unpack_from('<HHIII', o)
        strs = sp + 18 * nsy
        self.sections, self.syms = [], {}
        for k in range(ns):
            h = 20 + 40 * k
            size, ptr, rel, _, nrel = struct.unpack_from('<IIIIH', o, h + 16)
            data = o[ptr:ptr + size] if ptr else b'\0' * size
            self.sections.append((o[h:h + 8].rstrip(b'\0').decode(), data,
                                  [struct.unpack_from('<IIH', o, rel + 10 * r) for r in range(nrel)]))
        i = 0
        while i < nsy:
            e = sp + 18 * i
            val, sec, _, cls, aux = struct.unpack_from('<IhHBB', o, e + 8)
            if o[e:e + 4] != b'\0\0\0\0':
                name = o[e:e + 8].rstrip(b'\0').decode('latin1')
            else:
                s = strs + struct.unpack_from('<I', o, e + 4)[0]
                name = o[s:o.index(b'\0', s)].decode('latin1')
            self.syms[i] = (name, val, sec, cls)
            i += 1 + aux

    def extent(self, idx):
        """(data, relocs, start, end) of a defined symbol; end = next symbol in the section."""
        name, val, sec, _ = self.syms[idx]
        sname, data, rel = self.sections[sec - 1]
        after = [v for n, v, s, c in self.syms.values()
                 if s == sec and v > val and c in (2, 3) and not n.startswith('$L')]
        return data, rel, val, min(after, default=len(data))


def compile_src(src, cc):
    """Compile one source file; returns the .obj path. Exits with the compiler output on error."""
    vc = COMPILERS[cc]
    out = os.path.join(tempfile.mkdtemp(prefix='hw_'), 'o.obj')
    inc = os.path.join(vc, 'Include')
    r = tool(os.path.join(vc, 'Bin', 'CL.EXE'), [*FLAGS, *EXTRA_FLAGS.get(os.path.basename(src), []), '/I' + win(os.path.join(ROOT, 'include')),
             '/Fo' + win(out), win(src)], path=[os.path.join(vc, 'Bin'), MSDEV],
             INCLUDE=[DX7, inc] if os.path.isdir(DX7) else [inc, os.path.join(VC, 'dx8', 'include')])
    if r.returncode:
        sys.exit('%s (%s): compile failed\n%s%s' % (src, cc, r.stdout, r.stderr))
    warn = [l for l in r.stdout.splitlines() if 'warning' in l]
    return out, warn


NOTE = re.compile(r'^\s*// (FUNCTION|GLOBAL): HOTWHEELS 0x([0-9a-fA-F]{8})(?:\s+(\?\S+))?\s*$')


def annotations(path):
    """[(kind, va, name)] - the annotated declaration is the next line. An overloaded function needs its decorated name
    after the address, which is then its name here: `// FUNCTION: HOTWHEELS 0x004448a0 ??0TextureFormat@@...`."""
    lines, out, func = open(path, encoding='latin1').read().splitlines(), [], ''
    for i, l in enumerate(lines):
        if not (m := NOTE.match(l)):
            continue
        decl = lines[i + 1] if i + 1 < len(lines) else ''
        if m[1] == 'GLOBAL':
            n = re.search(r'\(\s*(?:\w+\s+)*\*\s*(\w+)\s*(?:\[|\))|(\w+)\s*(?:\[[^=]*)?(?:=.*|;.*|\(".*"\);)$', decl)
            name = n and (n[1] or n[2])
        else:
            n = re.search(r'([\w:~]+)\s*\(', decl)
            name = n and (m[3] or n[1])
        if not name:
            sys.exit('%s:%d: no declaration after annotation' % (path, i + 1))
        if m[1] == 'FUNCTION':
            func = name
        elif l[0].isspace():                              # indented: a static local of the current function
            name = func + '::' + name
        out.append((m[1], int(m[2], 16), name))
    return out


def sources(sub=('src',)):
    return [os.path.join(d, f) for s in sub for d, _, fs in os.walk(os.path.join(ROOT, s))
            for f in sorted(fs) if f.endswith(('.c', '.cpp', '.h'))]


def config_symbols():
    """Symbols that have no source here: the C runtime, and game functions not written yet."""
    out = {}
    for f, col in (('library.csv', 'symbol'), ('symbols.csv', 'name')):
        for r in csv.DictReader(open(os.path.join(ROOT, 'config', f))):
            out[base_name(r[col]) if f == 'library.csv' else r[col]] = int(r['address'], 16)
            if f == 'library.csv' and r[col].startswith('?'):     # overloads differ only in the decorated name
                out[r[col]] = int(r['address'], 16)
    return out


def known_name(sym, table):
    """The key of sym in table: overloads in the library are told apart by their decorated names."""
    return sym if sym.startswith('?') and sym in table else base_name(sym)


def base_name(sym):
    """C/C++ decorated symbol -> source spelling (Class::Name for members)."""
    if m := re.match(r'_?\?(\w+)@\?[^?]+\?\?(\w+)@', sym):    # function-local static
        return m[2] + '::' + m[1]
    if m := re.match(r'\?\?0(\w+)@@', sym):                   # constructor
        return m[1] + '::' + m[1]
    if m := re.match(r'\?\?1(\w+)@@', sym):                   # destructor
        return m[1] + '::~' + m[1]
    if sym.startswith('?'):
        parts = sym[1:].split('@@')[0].split('@')
        return '::'.join(reversed(parts))
    return sym[1:].split('@')[0] if sym.startswith('_') else sym
