"""hotlist.py <state> <problems> [problems...] > ../flowce/tools/dev/hot.txt: the 460 functions where the time goes, for tools/dev/share.py (made from problems.txt and steps-hot.txt, each file weighing the same, and the graphs of GR, which weigh as much as a file). W=1: every function with its weight, for hotsize.py"""
import bisect,collections,glob,os,re,subprocess,sys; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu'))
from cemu import Emu,KB,map_symbol
from concurrent.futures import ThreadPoolExecutor
st=sys.argv[1];  mf=f'{KB}/emu/states/{st}.map'
S=sorted((int(p[2],16),p[0]) for p in (l.split() for l in open(mf)) if len(p)>=3 and p[1]=='=' and int(p[2],16)<0xD00000 and not re.search('_len$|^___',p[0]) and p[0]!='__app_version')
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
GR=['x^3-3x','tan(x)','(x^2-1)/(x-2)','x*sin(x)+cos(2x)','x*exp(-x)','x^3+y^3=6x*y','sin(x*y)=1/2','plotparam([cos(3t),sin(2t)],t,0,2*pi)','plotfield(x-y,[x,y])']
def graph(f): # drawn, moved and zoomed
    e=Emu(image=f'{KB}/emu/states/{st}.ce'); C=collections.Counter()
    try:
        e.run(900); e.wait_idle(timeout=5000); e.paste('diff(x^9*sin(x),x)'); e.cmd('key enter 30'); off=None
        for _ in range(600):
            e.run(5); h=int.from_bytes(e.peek(HK,3),'little')
            if h: off=h-TK; break
        e.wait_idle(timeout=9000); e.cmd('key clear 30'); e.run(500); e.paste(f); e.run(300); e.cmd('key graph 30'); e.run(1500)
        for k in ('enter','right','up','add'):
            e.cmd(f'key {k} 30'); c=None; q=0; P=[]
            while q<60 and len(P)<800: # (600 ms of the same screen: drawn)
                e.run(10); P.append(int(re.search(r'pc=([0-9A-F]+)',e.cmd('regs'))[1],16)); h=e.hash(); q=q+1 if h==c else 0; c=h
            for p in P[:len(P)-q]:
                a=p-off; C[S[bisect.bisect_right(A,a)-1][1] if A[0]<=a<hi else 'RAM' if p>=0xD00000 else 'OS']+=1
    except Exception as x: print(f,x,file=sys.stderr)
    finally: e.close()
    return C
T=collections.Counter()
for fn in sys.argv[2:]:
    L=[l.strip() for l in open(fn) if l.strip() and l[0]!='#']; c=collections.Counter()
    with ThreadPoolExecutor(10) as p:
        for r in p.map(go,L): c.update(r[0]); c.update(r[1])
    for k in ('RAM','OS','ti.tmr3CountUp'): c.pop(k,None)
    for k,v in c.items(): T[k]+=v/sum(c.values())
c=collections.Counter()
with ThreadPoolExecutor(9) as p:
    for r in p.map(graph,GR): c.update(r)
for k in ('RAM','OS','ti.tmr3CountUp'): c.pop(k,None)
for k,v in c.items(): T[k]+=v/sum(c.values())
print('graphs:',sum(c.values()),'samples;',', '.join(k for k,_ in c.most_common(12)),file=sys.stderr)
for k in list(T): # (made by the link step: other code under the same name in the next build)
    if re.match('_*(share|tail|OUTLINED_FUNCTION)_',k): del T[k]
if os.environ.get('W'): print('\n'.join(f'{v:.7f} {k}' for k,v in T.most_common())); sys.exit() # (for hotsize.py)
print('\n'.join(dict.fromkeys(re.sub(r'(\.\d+|\.llvm\.\d+)+$','',k) for k,_ in T.most_common(460))))
