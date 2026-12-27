"""hotfn.py <state> <problems> [top=60]: self time by function and by giac file, answers and steps pages apart, sampled every 10 ms (files: from the PC build's objects)"""
import bisect,collections,glob,os,re,subprocess,sys; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu'))
from cemu import Emu,KB,map_symbol
from concurrent.futures import ThreadPoolExecutor
st,fn=sys.argv[1:3]; TOP=int(sys.argv[3]) if len(sys.argv)>3 else 60; mf=f'{KB}/emu/states/{st}.map'
L=[l.strip() for l in open(fn) if l.strip() and l[0]!='#']; S=sorted((int(p[2],16),p[0]) for p in (l.split() for l in open(mf)) if len(p)>=3 and p[1]=='=' and int(p[2],16)<0xD00000 and not re.search('_len$|^___',p[0]) and p[0]!='__app_version')
A=[a for a,_ in S]; sy=lambda n:map_symbol(n,mapfile=mf); hi=sy('app.signature') or A[-1]; HK,TK,PO=sy('__ZN4giac14control_c_hookE'),sy('__Z15focus_busy_tickv'),sy('_getkey_polls')
def go(x):
    e=Emu(image=f'{KB}/emu/states/{st}.ce'); off=None; C=[collections.Counter(),collections.Counter()]
    try:
        e.run(800); e.wait_idle(timeout=5000); e.paste(x)
        for g in (0,1):
            e.key('enter'); c=e.peek(PO,3); t=0; P=[]
            while t<60000 and e.peek(PO,3)==c:
                e.run(10); t+=10; P.append(int(re.search(r'pc=([0-9A-F]+)',e.cmd('regs'))[1],16))
                if off is None:
                    h=int.from_bytes(e.peek(HK,3),'little'); off=h-TK if h else None
            for p in P:
                a=p-(off or 0); C[g][S[bisect.bisect_right(A,a)-1][1] if off is not None and A[0]<=a<hi else 'RAM' if p>=0xD00000 else 'OS']+=1
            e.run(300)
    except Exception as x: print(x,file=sys.stderr)
    finally: e.close()
    return C
with ThreadPoolExecutor(10) as p: R=list(p.map(go,L))
F={}
for o in glob.glob(f'{KB}/host/**/*.o',recursive=True):
    for l in subprocess.run(['nm','--defined-only',o],capture_output=True,text=True).stdout.split('\n'):
        q=l.split()
        if len(q)==3 and q[1] in 'tTwW': F.setdefault('_'+q[2],os.path.basename(o)) if q[1]!='W' else F.setdefault('_'+q[2],'(template)')
for g,n in ((0,'answers'),(1,'steps')):
    c=collections.Counter(); f=collections.Counter()
    for r in R: c.update(r[g])
    for k,v in c.items(): f[F.get(k,'?')]+=v
    N=sum(c.values()); print(f'== {n} {N/100:.0f} s; by file:',', '.join(f'{k} {100*v/N:.1f}%' for k,v in f.most_common(25)))
    d=subprocess.run(['c++filt'],input='\n'.join(k[1:] if k.startswith('__Z') else k for k,_ in c.most_common(TOP)),capture_output=True,text=True).stdout.split('\n')
    for (k,v),m in zip(c.most_common(TOP),d): print(f'{100*v/N:5.1f}% {m[:90]:90} {F.get(k,"?")}')
