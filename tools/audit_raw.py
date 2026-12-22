#!/usr/bin/env python3
"""Fail on code no 2000 developer would have written just to steer bytes.

ASM     inline assembly, _emit, naked functions
ADDR    a hard-coded image address in code (comments are fine)
OFFSET  a literal byte offset on a cast pointer: (char *)p + 0x58, (int)p + 4, ((int *)p)[3]
OPT     #pragma optimize / function / auto_inline, register, volatile
"""
import os, re, sys
import hw

CAST = r'\(\s*(?:const\s+)?(?:unsigned\s+|signed\s+)?(?:char|short|int|long|float|double|u_char|u_short|u_long|BYTE|WORD|DWORD)'
OPERAND = r'\s*\(?\s*[&*]*\w+(?:(?:->|\.)\w+|\[[^\]]*\])*\s*\)?'
LIT = r'(?:0x[0-9a-fA-F]+|\d+)\b'
RULES = {
    'ASM': re.compile(r'\b_{0,2}(?:asm|emit)\b|\bnaked\b'),
    'ADDR': re.compile(r'\b0x0{0,2}4[0-7][0-9a-fA-F]{4}\b'),
    'OFFSET': re.compile(CAST + r'\s*\*+\s*\)' + OPERAND + r'\s*(?:[+-]\s*' + LIT + r'|\[\s*' + LIT + r')'
                         r'|\(\s*(?:unsigned\s+)?(?:int|long|DWORD|u_long)\s*\)\s*&?\w+\s*[+-]\s*' + LIT),
    'OPT': re.compile(r'#\s*pragma\s+(?:optimize|function|auto_inline|intrinsic)|\bregister\b|\bvolatile\b'),
}

# Functions whose original source contains inline asm. Keep this list as short as it is.
APPROVED_ASM = {
    0x00423280: 'memAllocClear, the developers\' own pushf/rep stos/popf block',
}


def scan(text):
    owner = 0
    owners = []
    for line in text.split('\n'):                         # annotation in force on each line
        if m := hw.NOTE.match(line):
            owner = int(m[2], 16)
        owners.append(owner)
        if line.startswith('}'):
            owner = 0
    text = re.sub(r'/\*.*?\*/', lambda m: '\n' * m[0].count('\n'), text, flags=re.S)
    for i, line in enumerate(text.split('\n'), 1):
        line = re.sub(r'//.*', '', line)
        for kind, rx in RULES.items():
            if rx.search(line) and not (kind == 'ASM' and owners[i - 1] in APPROVED_ASM):
                yield i, kind, line.strip()


if __name__ == '__main__':
    for bad in ('*(int *)((char *)p + 0x58)', '((int *)p)[3] = 0', 'x = (int)p + 4', '__asm cld', 'f(0x00476ac0)'):
        assert list(scan(bad)), bad
    asm = '// FUNCTION: HOTWHEELS 0x%08x\nvoid f(void)\n{\n    __asm cld\n}\n'
    assert not list(scan(asm % 0x423280)) and list(scan(asm % 0x4230d0))
    assert list(scan(asm % 0x423280 + 'void g(void)\n{\n    __asm cld\n}\n'))
    n = 0
    for p in hw.sources(('src', 'include')):
        for i, kind, line in scan(open(p, encoding='latin1').read()):
            print('%s:%d: %s: %s' % (os.path.relpath(p, hw.ROOT), i, kind, line))
            n += 1
    print('%d raw constructs' % n)
    sys.exit(n > 0)
