# emu.py [-s] [-n SEEDS] [NAME|ADDRESS ...]: run the original and our version of a function in an emulator with the same random memory and
# arguments, and compare what they leave in memory (not the stack). Without names: all functions that are not identical.
# Registers, stack slots and the order of instructions do not count, so a difference is a real mistake, with two exceptions: 'chance' (the
# original's own result depends on uninitialised stack memory; counted apart), and about 1 input in 100 where the emulator takes a wrong
# branch after a write to a new page. Look at the values first. No difference proves little when the coverage is small.
# -s: put stand-ins with a random result in place of the functions that are called; reaches more code. The order of the calls is compared,
# their arguments are not. COM calls remove as many arguments as were pushed before them. SETUP holds inputs for single functions. WATCH shows arguments. Needs unicorn: run with .venv/Scripts/python.exe.
import sys,re,os,struct,random,shutil,concurrent.futures as cf
sys.path[:0]=['tools','tools/explore']
import hw,match
from unicorn import *
from unicorn.x86_const import *
import capstone
OURS,LIT,RET,STACK,ARENA=0x900000,0xa00000,0x700000,0x7f000000,0x20000000
EXE=hw.Exe()
IMAGE=bytearray(0x80000)
for vs,va,rs,rp in EXE.secs: IMAGE[va:va+min(rs,0x80000-va)]=EXE.d[rp:rp+min(rs,0x80000-va)]
IAT={n:a for a,n in EXE.imports.items()}
ENTRY={int(l.split(',')[0],16) for l in open('config/functions.csv') if re.match(r'(0x)?[0-9a-fA-F]{6,8},',l)}|{va for f in hw.sources() for k,va,_ in hw.annotations(f) if k=='FUNCTION'}
POP={}          # bytes of arguments that an import removes, from the libraries' names
WATCH={}        # address of a function -> list that gets its arguments (those on the stack followed)
CS=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)

def link(src,todo):
    """(va, name, our bytes, literals, unresolved) of the functions of a file"""
    table=match.known_symbols(); o,_=hw.compile_src(os.path.abspath(src),'sp3'); obj=hw.Obj(o); shutil.rmtree(os.path.dirname(o)); out=[]
    for kind,va,name in hw.annotations(src):
        if kind!='FUNCTION' or va not in todo: continue
        idx=[i for i,s in obj.syms.items() if s[2]>0 and name==(s[0] if name.startswith('?') else hw.base_name(s[0]))]
        if len(idx)!=1: continue
        data,rel,s,e=obj.extent(idx[0]); b=bytearray(data[s:e]); lit=bytearray(); bad=[]
        for off,si,typ in rel:
            if not s<=off<e: continue
            n,val,sec,_=obj.syms[si]; plain=hw.known_name(n,table)
            if n.startswith('__imp_'):
                m=re.search(r'@(\d+)$',n); POP[re.sub(r'^_|@\d+$','',n[6:])]=int(m[1]) if m else 0
                to=IAT.get(re.sub(r'^_|@\d+$','',n[6:]),0)
            elif plain in table: to=table[plain]
            elif n=='__except_list': to=0
            elif sec>0 and (n.startswith('$L') or n==obj.syms[idx[0]][0]): to=OURS+val-s
            elif sec>0:
                d,_,ls,le=obj.extent(si); d=bytes(d[ls:le])
                if n.startswith(('$SG','??_C@')): d=d.split(b'\0')[0]+b'\0'
                at=bytes(IMAGE).find(d,0x5d000) if len(d)>=2 else -1
                if at>=0: to=0x400000+at
                else: to=LIT+len(lit); lit+=d.ljust((len(d)+15)&~15,b'\0')
            else: to=0; bad.append(n)
            add=struct.unpack_from('<i',b,off-s)[0]
            if typ==0x14: add-=OURS+off-s+4
            struct.pack_into('<I',b,off-s,(to+add)&0xffffffff)
        out.append((va,name,bytes(b),bytes(lit),bad))
    return out

def pops(a):
    for i in CS.disasm(bytes(IMAGE[a-0x400000:a-0x400000+0x3000]),a):
        if i.mnemonic=='ret': return int(i.op_str,16) if i.op_str else 0
    return 0

def compops(code,base,ret):
    # bytes pushed for the indirect call that returns to ret: pushes since the last call or jump
    n=0
    for i in CS.disasm(code,base):
        if i.address+i.size==ret: return 4*n
        if i.mnemonic=='push': n+=1
        elif i.mnemonic=='call' or i.mnemonic[0]=='j': n=0
    return 0

def tga(u,r,sp):
    ptr,q=ARENA+0x20000,ARENA+0x40000
    w,h=r.randrange(1,40),r.randrange(1,40)
    u.mem_write(sp+4,struct.pack('<5I',r.choice((0,ptr,ptr)),q,0,r.randrange(8),r.randrange(8)))
    n=r.choice((256,16)); u.mem_write(q,struct.pack('<BBBHBBBHHHHBB',r.randrange(4),1,r.choice((1,1,1,1,2)),0,n&255,n>>8,24,0,0,w,h,8,r.choice((0,0x20,0xff,1))))
    u.mem_write(ptr,bytes(0x100)); u.mem_write(q+18,r.randbytes(4096))
REAL={0x44f260,0x447a30,0x447b40,0x4483f0}|{a for a in ENTRY if 0x42be10<=a<0x42c030}      # run even with -s: inlined by one of the two versions
SETUP={0x404a80:(tga,0),0x42ab60:(None,60000000),0x446110:(None,1500000),0x449d20:(None,4000000)}       # address: (function that sets the input, limit of instructions)

def words(r,n,p):
    a,b,c=p; o=[]
    for _ in range(n):
        x=r.random()
        if x<a: v=ARENA+r.randrange(0,0x40000)*4
        elif x<b: v=0
        elif x<c: v=r.randrange(1,6)
        elif x<c+(1-c)*.5: v=(r.randrange(-3000,3000)&0xffff)|(r.randrange(-3000,3000)&0xffff)<<16
        else: v=r.randrange(-70000,70000)&0xffffffff
        o.append(v)
    return struct.pack('<%dI'%n,*o)

def run(start,code,lit,seed,stub=False,pop={},limit=150000,fill=0,me=0):
    r=random.Random(seed); p=r.choice([(.5,.65,.8),(.3,.5,.8),(.7,.8,.95),(.4,.8,.95),(.2,.3,.4)])
    u=Uc(UC_ARCH_X86,UC_MODE_32); img=bytearray(IMAGE); img[0x67c00:]=words(r,(0x80000-0x67c00)//4,p)
    u.mem_map(0x400000,0x80000); imp={}
    for i,(n,a) in enumerate(sorted(IAT.items())): imp[0x600000+16*i]=n; img[a-0x400000:a-0x400000+4]=struct.pack('<I',0x600000+16*i)
    u.mem_write(0x400000,bytes(img)); u.mem_map(0x600000,0x1000); calls=[]; go=[0,None]
    size=len(code); u.mem_map(OURS,0x10000); u.mem_write(OURS,code); u.mem_map(LIT,0x10000); u.mem_write(LIT,lit)
    u.mem_map(STACK,0x100000); u.mem_write(STACK,struct.pack('<I',fill)*0x40000); sp=STACK+0xf0000; args=words(random.Random(seed^0x5555),12,(.6,.7,.95))
    u.mem_write(sp,struct.pack('<I',RET)+args)
    for reg,v in ((UC_X86_REG_ESP,sp),(UC_X86_REG_ECX,ARENA+0x1000),(UC_X86_REG_EAX,0),(UC_X86_REG_EDX,0),(UC_X86_REG_EBX,0),(UC_X86_REG_ESI,0),(UC_X86_REG_EDI,0),(UC_X86_REG_EBP,0),(UC_X86_REG_FPCW,0x27f)): u.reg_write(reg,v)
    prep,big=SETUP.get(me or start,(None,0))
    if prep: r.seed(seed); u.mem_map(ARENA,0x100000); u.mem_write(ARENA,words(r,0x40000,p)); prep(u,r,sp)
    wrote=set(); hit=set(); end=['limit']; first={}
    def page(a):
        base=a&~0xfff
        u.mem_map(base,0x1000); u.mem_write(base,words(random.Random(seed*1000003^base),1024,p)); first[base]=1
    def unmapped(_,acc,a,size,val,__):
        if len(first)>400: end[0]='pages'; return False
        try:
            page(a)
            if (a+size-1)&~0xfff!=a&~0xfff and ((a+size-1)&~0xfff) not in first: page(a+size-1)
        except UcError: pass
        return True
    def com(a):
        rt=struct.unpack('<I',u.mem_read(u.reg_read(UC_X86_REG_ESP),4))[0]
        if stub and OURS<=rt<OURS+size0: go[:]=[a,compops(code,OURS,rt)]; return True
        if stub and 0x401000<=rt<0x452010:
            f=max(x for x in ENTRY if x<rt); go[:]=[a,compops(bytes(IMAGE[f-0x400000:rt-0x400000+1]),f,rt)]; return True
        return False
    size0=len(code)
    def fetch(_,acc,a,size,val,__):
        if a!=RET and com(a): u.emu_stop(); return False
        end[0]='return' if a==RET else 'call'; return False
    def write(_,acc,a,size,val,__):
        if not STACK<=a<STACK+0x100000: wrote.update(range(a,a+size))
    def block(_,a,size,__):
        hit.add((a,size))
        if a in WATCH:
            w=struct.unpack('<9i',u.mem_read(u.reg_read(UC_X86_REG_ESP),36))[1:]
            WATCH[a].append([struct.unpack('<4i',u.mem_read(v&0xffffffff,16)) if STACK<=v&0xffffffff<STACK+0xffff0 else v for v in w])
        if stub and (a in imp and imp[a] in pop or a in ENTRY and a not in(start,me) and a not in REAL and a<0x452010): go[0]=a; u.emu_stop(); return
        if a in imp: end[0]='import '+imp[a]; u.emu_stop(); return
        if a==0x427c30: end[0]='SystemError'; u.emu_stop()
        elif 0x45d000<=a<0x480000 or ARENA<=a<ARENA+0x1000000 or a&~0xfff in first:
            if not com(a): end[0]='call'
            u.emu_stop()
    u.hook_add(UC_HOOK_MEM_READ_UNMAPPED|UC_HOOK_MEM_WRITE_UNMAPPED,unmapped); u.hook_add(UC_HOOK_MEM_FETCH_UNMAPPED,fetch)
    u.hook_add(UC_HOOK_MEM_WRITE,write); u.hook_add(UC_HOOK_BLOCK,block)
    def loop():
        at=start
        while 1:
            go[:]=[0,None]
            try: u.emu_start(at,RET,timeout=8000000 if big else 700000 if stub else 3000000,count=big or (30000 if stub else limit))
            except UcError:
                if not go[0]: raise
            a=go[0]
            if not a: return
            calls.append('com' if go[1] is not None else imp.get(a,'%08x'%a))
            if len(calls)>60: end[0]='limit'; return
            sp=u.reg_read(UC_X86_REG_ESP); at=struct.unpack('<I',u.mem_read(sp,4))[0]
            u.reg_write(UC_X86_REG_ESP,sp+4+(go[1] if go[1] is not None else pop[imp[a]] if a in imp else pops(a)))
            v=struct.unpack('<I',words(random.Random(seed*31+len(calls)),1,(.5,.7,.95)))[0]
            if start==0x42ab60 or me==0x42ab60: v=0x30000000+len(calls)*0x100000; u.mem_map(v,0x100000)        # empty memory from the heap
            for g in (UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_EDX): u.reg_write(g,v)
    try: loop()
    except UcError as e:
        if end[0]=='limit': end[0]='fault %d'%e.errno
    if u.reg_read(UC_X86_REG_EIP)==RET: end[0]='return'
    def get(a):
        try: return u.mem_read(a,1)[0]
        except UcError: return None
    return end[0],wrote,get,hit,u.reg_read(UC_X86_REG_EAX),calls

def test(job):
    va,name,code,lit,bad,seeds,stub,pop=job; size=len(code); cov=set(); res={}; diffs=[]; same=0; ax=0
    for sd in seeds:
        try: A=run(va,b'',lit,sd,stub,pop); B=run(OURS,code,lit,sd,stub,pop,me=va)
        except UcError: res['setup']=res.get('setup',0)+1; continue
        cov|={x for x in A[3] if va<=x[0]<va+size}
        k=A[0] if A[0]==B[0] else '%s/%s'%(A[0],B[0]); res[k]=res.get(k,0)+1
        if A[0][:5] in('limit','pages','fault') or B[0][:5] in('limit','pages','fault'): continue      # stopped at different places
        d=sorted(a for a in A[1]|B[1] if A[2](a)!=B[2](a))
        if A[5]!=B[5]: d.append(0); k+=' calls %s / %s'%next(((x,y) for x,y in zip(A[5]+['-'],B[5]+['-']) if x!=y),('',''))
        if d or A[0]!=B[0]:                       # does the original's own result depend on what lies on the stack?
            C=run(va,b'',lit,sd,stub,pop,fill=0x00012345)
            if C[0]!=A[0] or any(A[2](x)!=C[2](x) for x in A[1]|C[1]): res['chance']=res.get('chance',0)+1; continue
        if d or A[0]!=B[0]: diffs.append((sd,k,len(A[1]),len(d),['%08x'%a for a in d if not d or a-1 not in d][:4]))
        else: same+=1; ax+=A[4]==B[4]
    done=set()
    for a,n in cov: done|=set(range(a,min(a+n,va+size)))
    return va,name,size,len(done)/size,same,ax,res,diffs,bad

def main():
    a=sys.argv[1:]; n=60
    stub='-s' in a; a=[x for x in a if x!='-s']
    if a[:1]==['-n']: n=int(a[1]); a=a[2:]
    todo={}
    for f in hw.sources():
        for k,va,name in hw.annotations(f):
            if k=='FUNCTION' and (name in a or '0x%08x'%va in a or name.split('::')[-1] in a): todo.setdefault(f,set()).add(va)
    if not a:
        with cf.ThreadPoolExecutor(8) as ex:
            t=match.known_symbols()
            fs=[f for f in hw.sources() if f.endswith(('.c','.cpp'))]
            for f,(r,_,_) in zip(fs,ex.map(lambda f:match.run(f,'sp3',t),fs)):
                b={va for va,x in r.items() if x[0]=='FUNCTION' and x[3]}
                if b: todo[f]=b
    with cf.ThreadPoolExecutor(8) as ex: jobs=[j for q in ex.map(lambda x:link(*x),todo.items()) for j in q]
    parts=[(*j,range(i,i+10),stub,POP) for j in jobs for i in range(1,n+1,10)]; R={}
    with cf.ProcessPoolExecutor(7) as ex:
        for va,name,size,c,same,ax,res,diffs,bad in ex.map(test,parts):
            q=R.setdefault(va,[name,size,0,0,0,{},[],bad]); q[2]=max(q[2],c); q[3]+=same; q[4]+=ax; q[6]+=diffs
            for k,v in res.items(): q[5][k]=q[5].get(k,0)+v
    for va,(name,size,c,same,ax,res,diffs,bad) in sorted(R.items(),key=lambda x:(-len(x[1][6]),x[0])):
        print('%08x %-32s cover %3d%% same %3d (eax %3d) DIFFERENT %3d  %s %s'%(va,name[:32],c*100,same,ax,len(diffs),res,'unresolved %s'%bad if bad else ''))
        for d in diffs[:2]: print('      seed %d end %s, %d bytes written, %d differ at %s'%(d[0],d[1],d[2],d[3],' '.join(d[4])))
if __name__=='__main__': main()
