"""bootprof.py <state> <problems>: where the time goes in the boot ROM, the OS and RAM, with callers (10 ms samples, answers and steps together)"""
import bisect,collections,os,re,subprocess,sys; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu'))
from cemu import Emu,KB,map_symbol
from concurrent.futures import ThreadPoolExecutor
st,fn=sys.argv[1:3]; mf=f'{KB}/emu/states/{st}.map'
L=[l.strip() for l in open(fn) if l.strip() and l[0]!='#']
S=sorted((int(p[2],16),p[0]) for p in (l.split() for l in open(mf)) if len(p)>=3 and p[1]=='=' and re.fullmatch('[0-9A-Fa-f]{1,6}',p[2]) and not re.search('_len$',p[0]))
A=[a for a,_ in S]; sy=lambda n:map_symbol(n,mapfile=mf); HK,TK,PO=sy('__ZN4giac14control_c_hookE'),sy('__Z15focus_busy_tickv'),sy('_getkey_polls')
nm=lambda a:S[bisect.bisect_right(A,a)-1][1]
e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(500); b=e.peek(0x100,0x500); e.close()
BT=sorted((int.from_bytes(b[i+1:i+4],'little'),0x100+i) for i in range(0,0x500,4) if b[i]==0xC3); BA=[a for a,_ in BT]
def bootname(p): i=bisect.bisect_right(BA,p)-1; return f'boot {BT[i][1]:03X} ({nm(BT[i][1])}) at {BT[i][0]:04X}' if i>=0 else f'boot {p:04X}' # (the routine behind its entry in the jump table)
def go(x):
    e=Emu(image=f'{KB}/emu/states/{st}.ce'); off=None; R=[]
    try:
        e.run(800); e.wait_idle(timeout=5000); e.paste(x)
        for g in (0,1):
            e.key('enter'); c=e.peek(PO,3); t=0
            while t<40000 and e.peek(PO,3)==c:
                e.run(20); t+=20; r=e.cmd('regs'); pc=int(re.search(r'pc=([0-9A-F]+)',r)[1],16); sp=int(re.search(r'sp=([0-9A-F]+)',r)[1],16)
                if off is None:
                    h=int.from_bytes(e.peek(HK,3),'little'); off=h-TK if h else None
                cl=''
                if pc<0xC0000 or pc>=0xD00000:
                    s=e.peek(sp,36)
                    for i in range(0,36,3):
                        a=int.from_bytes(s[i:i+3],'little')
                        if 0x100000<=a<0x400000: cl=nm(a-(off or 0)); break
                R.append((pc,cl,off))
            e.run(300)
    except Exception as x: print(x,file=sys.stderr)
    finally: e.close()
    return R
with ThreadPoolExecutor(12) as p: R=[r for x in p.map(go,L) for r in x if r[2] is not None]
N=len(R); kind=lambda p:'boot' if p<0x20000 else 'OS' if p<0x100000 else 'RAM' if p>=0xD00000 else 'app'
print(N,{k:round(100*v/N,1) for k,v in collections.Counter(kind(p) for p,_,_ in R).items()})
B=collections.Counter(); C=collections.defaultdict(collections.Counter)
for p,c,o in R:
    k=kind(p)
    if k=='app': continue
    n=nm(p) if k=='RAM' else bootname(p) if k=='boot' else f'OS {p&~0xFF:06X}'
    B[n]+=1; C[n][c]+=1
for n,v in B.most_common(45):
    d=subprocess.run(['c++filt'],input='\n'.join(c[1:] if c.startswith('__Z') else c for c,_ in C[n].most_common(5)),capture_output=True,text=True).stdout.split('\n')
    print(f'{100*v/N:5.2f}% {n[:44]:44}',' | '.join(f'{w*100//v}% {x[:34]}' for (c,w),x in zip(C[n].most_common(5),d)))
