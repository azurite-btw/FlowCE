"""graphbench.py <state> [out]: per function, ms until the screen is settled for each graph action (median of 3, a 1 s clock stretch thrown out), and frames/s with a key held"""
import sys,os,statistics as T; sys.path.insert(0,os.path.expanduser('~/Projects/flowce-bench')); import graphtest_core as G
from concurrent.futures import ThreadPoolExecutor
from cemu import Emu,KB,map_symbol
st=sys.argv[1]
F={'x^2-3':'x^2-3','cubic':'x^3-3x','sin':'sin(x)','tan':'tan(x)','rat':'(x^2-1)/(x-2)','sqrt':'sqrt(25-x^2)','exp':'x*exp(-x)','ln':'ln(x)','mix':'x*sin(x)+cos(2x)','two':'[sin(x),x^2/4]','impl':'x^3+y^3=6x*y','circ':'x^2+y^2=25','par':'plotparam([cos(3t),sin(2t)],t,0,2*pi)','pol':'plotpolar(1+cos(t),t,0,2*pi)','field':'plotfield(x-y,[x,y])'}
if os.environ.get('FN'): F={k:F[k] for k in os.environ['FN'].split(',')}
clk=lambda e:int.from_bytes(e.peek(0xF20000,4),'little')
FP=None
def settle(e,most=60000,o=None):
    h=e.hash(); q=t=last=0; S=None
    while t<most and q<2500:
        c=clk(e); e.run(10); d=((clk(e)-c)&0xffffffff)/32.768; t+=10; g=e.hash()
        if d>100 and S is None: S=t
        
        if o is not None: p=e.peek(FP,1)[0]; o[p]=o.get(p,0)+10
        if g!=h: h=g; q=0; last=t
        else: q+=10
    return None if S is not None and S<=last+20 else last
def go(a):
    n,tr=a; R={}
    e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(800+137*tr); e.wait_idle(timeout=5000); fr=map_symbol('_graph_frames',mapfile=e.mapfile); e.paste(F[n])
    def act(name,k,keep=True):
        e.cmd(f'key {k} 30'); s=settle(e); 
        if keep: R[name]=None if s is None else s+30
    
    if 'plot' not in F[n]: e.cmd('key graph 30'); settle(e)
    R['scr']=0; act('open','enter')
    act('pan right','right'); act('pan up','up'); act('zoom in','+'); act('zoom out','-')
    for k in ('right','up','+'):
        a0=int.from_bytes(e.peek(fr,3),'little'); c=clk(e); e.cmd('keydown '+k); e.run(2000); e.cmd('keyup '+k); d=((clk(e)-c)&0xffffffff)/32768; R['fps '+k]=round((int.from_bytes(e.peek(fr,3),'little')-a0)/d,1); settle(e)
    act('trace','y='); act('trace right','right')
    e.cmd(f'screenshot {KB}/tmp/kl/gb-{n}.bmp'); e.close(); return n,R
with ThreadPoolExecutor(10) as p: A=list(p.map(go,[(n,t) for n in F for t in range(int(os.environ.get('TR','5')))]))
K=[k for k in A[0][1] if k!='scr']; tot={k:0 for k in K}; out=open(sys.argv[2],'w') if len(sys.argv)>2 else None
print('%-7s'%'', *['%11s'%k for k in K])
for n in F:
    v=[]
    for k in K:
        x=[r[k] for m,r in A if m==n and r.get(k) is not None]; v.append(T.median(x) if x else -1); tot[k]+=v[-1]
    print('%-7s'%n,*['%11g'%x for x in v])
    if out: print(n,*v,sep='\t',file=out)
print('%-7s'%'sum',*['%11g'%round(tot[k],1) for k in K])
