"""steptest.py <a> <b>: steps view: each key's screen on both builds must match; ms per key; 8 fast downs must end where 8 slow ones do.
ONLY=poly,quad: those problems.
One pixel (3 bytes) may differ: F5 draws the page whole, older builds scrolled a part of it in."""
import os,sys; import graphtest_core as G
from concurrent.futures import ThreadPoolExecutor
from cemu import Emu,KB
from refcache import cached
D=f'{KB}/tmp/kl/'
Q={'poly':'f2 1 x_var ^ 2 enter enter','xsin':'f2 1 x_var * sin x_var ) enter enter','quad':'f2 1 x_var ^ 2 right * sin x_var ) enter enter','frac':'f2 1 1 / x_var ^ 2 right + 1 enter enter'}
if os.environ.get('ONLY'): Q={q:Q[q] for q in os.environ['ONLY'].split(',')}
MOVE='down '*14+'up '*14
def op(st,q):
    e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(800+int(os.environ.get('SHIFT','0'))); e.wait_idle(timeout=5000)
    for k in Q[q].split(): e.cmd(f'key {G.N.get(k,k)} 30'); G.settle(e,6000)
    e.run(5000) # (build 22: the first screen shows before the rest is laid out)
    e.cmd('key graph 30'); G.settle(e,6000) # (build 23: F5, the long page; nothing in older builds)
    return e
def go(a):
    st,q=a; e=op(st,q); H=[];T=[]; n=f'{D}st-{q}-{st}.bmp'; e.cmd('screenshot '+n)
    for i,k in enumerate(MOVE.split()):
        e.cmd(f'key {k} 30'); T.append(G.settle(e,5000)[1]+30); f=f'{D}t{q}{st}.bmp'; e.cmd('screenshot '+f); H.append(open(f,'rb').read())
    e.close(); F=[]
    for gap in (60,120,250):
        e=op(st,q)
        for i in range(8): e.cmd('key down 40'); e.run(gap)
        G.settle(e); f=f'{D}t{q}{st}.bmp'; e.cmd('screenshot '+f); d=open(f,'rb').read(); F.append((gap,H.index(d)+1 if d in H else None)); e.close()
    return st,q,H,T,F
with ThreadPoolExecutor(8) as p: R={(s,q):(H,T,F) for s,q,H,T,F in p.map(lambda a:cached(a[0],a[1],lambda:go(a)),[(s,q) for q in Q for s in sys.argv[1:3]])}
for q in Q:
    a,b=R[sys.argv[1],q],R[sys.argv[2],q]; print(q,'screens that differ:',[(i,sum(x!=y for x,y in zip(u,v))//3) for i,(u,v) in enumerate(zip(a[0],b[0])) if sum(x!=y for x,y in zip(u,v))>3],'distinct',len(set(b[0])))
    for s,r in zip(sys.argv[1:],(a,b)): print('  ',s,'ms',r[1],'sum',sum(r[1]),'| 8 fast downs end at (gap, slow press no.)',r[2])
